#include "fx/Dist.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    constexpr double rate = 48000.0;
    constexpr double twoPi = 6.283185307179586;

    // Un sinus dans l'effet, reglages lus tous les 16 echantillons ; rend le canal gauche.
    std::vector<float> run (int type, float drive, double hz, float level, int frames, float mix = 1.0f, float bias = 0.0f)
    {
        fx::Dist dist;
        dist.prepare (rate);
        std::vector<float> out;
        for (int n = 0; n < frames; ++n)
        {
            if (n % 16 == 0)
                dist.update (drive, type, mix, bias);
            float l = level * (float) std::sin (twoPi * hz * n / rate), r = l;
            dist.process (l, r);
            out.push_back (l);
        }
        return out;
    }

    // Niveau efficace de la fin du rendu, en dB par rapport a un sinus de niveau `level`.
    double gainDb (const std::vector<float>& x, float level)
    {
        double sum = 0.0;
        const std::size_t from = x.size() / 2;
        for (std::size_t i = from; i < x.size(); ++i)
            sum += (double) x[i] * x[i];
        return 10.0 * std::log10 (sum / (double) (x.size() - from) / (0.5 * level * level) + 1.0e-20);
    }

    // Sinus de 5 kHz : energie sous 20 kHz hors des harmoniques de 5 kHz, en dB par rapport a
    // la fondamentale. 4 800 echantillons : des raies tous les 10 Hz, 5 kHz tombe juste.
    double aliasingDb (const std::vector<float>& y)
    {
        constexpr int n = 4800;
        const std::size_t from = y.size() - n;
        double other = 0.0, fundamental = 0.0;
        for (int bin = 1; bin < 2000; ++bin)
        {
            double s = 0.0, c = 0.0;
            for (int i = 0; i < n; ++i)
            {
                s += y[from + (std::size_t) i] * std::sin (twoPi * bin * i / n);
                c += y[from + (std::size_t) i] * std::cos (twoPi * bin * i / n);
            }
            const double power = 2.0 * (s * s + c * c) / ((double) n * n);
            if (bin == 500)
                fundamental = power;
            else if (bin % 500 != 0)
                other += power;
        }
        return 10.0 * std::log10 (std::max (other, 1.0e-20) / fundamental);
    }
}

TEST_CASE ("dist : drive a zero, le signal sort intact", "[fx][dist]")
{
    fx::Dist dist;
    dist.prepare (rate);
    dist.update (0.0f, fx::dist::hard, 1.0f, 0.5f);
    REQUIRE_FALSE (dist.on());
    for (int n = 0; n < 200; ++n)
    {
        const float x = 0.01f * (float) n - 0.7f;
        float l = x, r = -x;
        dist.process (l, r);
        REQUIRE (l == x);
        REQUIRE (r == -x);
    }
}

TEST_CASE ("dist : le retard de l'effet vaut latency(), la bande passante est plate", "[fx][dist]")
{
    REQUIRE (fx::Dist::latency() == 35);
    // HARD a drive infime et sous le plein niveau : une forme lineaire, il ne reste que les filtres.
    for (const double hz : { 100.0, 1000.0, 10000.0, 20000.0 })
    {
        const auto y = run (fx::dist::hard, 1.0e-6f, hz, 0.25f, 9600);
        double error = 0.0, power = 0.0;
        for (int n = 4800; n < 9600; ++n)
        {
            const double x = 0.25 * std::sin (twoPi * hz * (n - fx::Dist::latency()) / rate);
            error += (y[(std::size_t) n] - x) * (y[(std::size_t) n] - x);
            power += x * x;
        }
        INFO (hz);
        REQUIRE (10.0 * std::log10 (error / power) < (hz < 500.0 ? -18.0 : -35.0)); // a 100 Hz : la phase du coupe-bas a 10 Hz
        REQUIRE (std::abs (gainDb (y, 0.25f)) < 0.1);
    }
}

TEST_CASE ("dist : le niveau est tenu sur toute la course du drive, pour chaque type", "[fx][dist]")
{
    for (int type = 0; type < fx::dist::types; ++type)
        for (const float drive : { 0.1f, 0.25f, 0.5f, 0.75f, 1.0f })
        {
            const auto y = run (type, drive, 1000.0, fx::dist::reference, 19200);
            INFO ("type " << type << ", drive " << drive);
            REQUIRE (std::all_of (y.begin(), y.end(), [] (float v) { return std::isfinite (v) && std::abs (v) < 4.0f; }));
            // STOMP creuse le medium autour de 800 Hz : le sinus de 1 kHz y perd jusqu'a 5 dB,
            // un son reel 1 dB (mesure de la slice 7.F.2).
            REQUIRE (std::abs (gainDb (y, fx::dist::reference)) < (type == fx::dist::stomp ? 5.5 : 2.5));
        }
}

TEST_CASE ("dist : chaque type deforme, et pas comme son voisin", "[fx][dist]")
{
    std::vector<std::vector<float>> renders;
    for (int type = 0; type < fx::dist::types; ++type)
        renders.push_back (run (type, 0.6f, 220.0, 0.25f, 9600));
    const auto dry = run (fx::dist::hard, 1.0e-6f, 220.0, 0.25f, 9600);
    auto distance = [] (const std::vector<float>& a, const std::vector<float>& b)
    {
        double sum = 0.0;
        for (std::size_t i = 4800; i < a.size(); ++i)
            sum += ((double) a[i] - b[i]) * ((double) a[i] - b[i]);
        return std::sqrt (sum / 4800.0);
    };
    for (std::size_t a = 0; a < renders.size(); ++a)
    {
        INFO ("type " << a);
        REQUIRE (distance (renders[a], dry) > 0.01);
        for (std::size_t b = a + 1; b < renders.size(); ++b)
        {
            INFO ("contre " << b);
            REQUIRE (distance (renders[a], renders[b]) > 0.003);
        }
    }
}

TEST_CASE ("dist : repliement audible mesure sur un sinus de 5 kHz", "[fx][dist]")
{
    // Seuils poses sur la mesure du 2026-12-24 (SPEC.md de miss-tables, slices 7.F.1 et 7.F.2),
    // avec 5 dB de marge. Les replis sont mesures au niveau ou une note entre (0,25) : course de
    // +12 a +30 dB, SIN FOLD a fond -69 dB, LIN FOLD (a angles) -19 dB a 0,75.
    REQUIRE (aliasingDb (run (fx::dist::sinFold, 1.0f, 5000.0, 0.25f, 19200)) < -63.0);
    REQUIRE (aliasingDb (run (fx::dist::linFold, 0.75f, 5000.0, 0.25f, 19200)) < -14.0);
    REQUIRE (aliasingDb (run (fx::dist::hard, 0.5f, 5000.0, 0.25f, 19200)) < -50.0);
    REQUIRE (aliasingDb (run (fx::dist::soft, 0.5f, 5000.0, 1.0f, 19200)) < -60.0);
}

TEST_CASE ("dist : le melange dose le son traite contre le son direct retarde", "[fx][dist]")
{
    // Melange a 0 : le son direct, retarde du retard de l'effet.
    const auto dry = run (fx::dist::sinFold, 0.8f, 1000.0, 0.25f, 9600, 0.0f);
    for (int n = 4800; n < 9600; ++n)
        REQUIRE (std::abs (dry[(std::size_t) n] - 0.25 * std::sin (twoPi * 1000.0 * (n - fx::Dist::latency()) / rate)) < 1.0e-5);
    // Forme lineaire a moitie melangee : pas de peigne, le niveau ne bouge pas.
    for (const double hz : { 1000.0, 8000.0, 16000.0 })
        REQUIRE (std::abs (gainDb (run (fx::dist::hard, 1.0e-6f, hz, 0.25f, 9600, 0.5f), 0.25f)) < 0.1);
}

TEST_CASE ("dist : le biais ajoute des harmoniques pairs, sans continu en sortie", "[fx][dist]")
{
    auto second = [] (float bias)
    {
        const auto y = run (fx::dist::soft, 0.5f, 1000.0, 0.25f, 19200, 1.0f, bias);
        double s = 0.0, c = 0.0, mean = 0.0;
        for (int n = 9600; n < 19200; ++n)
        {
            s += y[(std::size_t) n] * std::sin (twoPi * 2000.0 * n / rate);
            c += y[(std::size_t) n] * std::cos (twoPi * 2000.0 * n / rate);
            mean += y[(std::size_t) n];
        }
        return std::pair<double, double> { 2.0 * std::sqrt (s * s + c * c) / 9600.0, std::abs (mean / 9600.0) };
    };
    const auto flat = second (0.0f), biased = second (0.5f);
    REQUIRE (flat.first < 1.0e-3);
    REQUIRE (biased.first > 0.02);
    REQUIRE (biased.second < 2.0e-3);
}

TEST_CASE ("dist : l'entree en circuit se fait en fondu, sans saut", "[fx][dist]")
{
    fx::Dist dist;
    dist.prepare (rate);
    float previous = 0.0f, jump = 0.0f;
    for (int n = 0; n < 4800; ++n)
    {
        if (n % 16 == 0)
            dist.update (n < 2400 ? 0.0f : 0.02f, fx::dist::soft, 1.0f, 0.0f);
        float l = 0.25f * (float) std::sin (twoPi * 100.0 * n / rate), r = l;
        dist.process (l, r);
        if (n > 0)
            jump = std::max (jump, std::abs (l - previous));
        previous = l;
    }
    // Pente du sinus seul : 0,25 x 2 pi x 100 / 48 000 = 0,0033 par echantillon.
    REQUIRE (jump < 0.006f);
}

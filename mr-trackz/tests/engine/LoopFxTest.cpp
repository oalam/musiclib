#include "engine/LoopFx.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

using mrtrackz::LoopFx;
using mrtrackz::ParamValues;
namespace param = mrtrackz::param;

namespace
{
    constexpr double rate = 48000.0;
    constexpr double twoPi = 6.283185307179586;

    /** Gain en dB d'une sinusoide d'amplitude 0,5 a travers les effets, regime etabli. */
    double gainDb (const ParamValues& values, double hz, double amplitude = 0.5)
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setTargets (values);
        double in = 0.0, out = 0.0;
        for (int i = 0; i < 48000; ++i)
        {
            const auto x = (float) (amplitude * std::sin (twoPi * hz * i / rate));
            float l = x, r = x;
            fx.process (l, r);
            REQUIRE (l == r);
            if (i >= 24000) // lissage et transitoire passes
            {
                in += (double) x * x;
                out += (double) l * l;
            }
        }
        return 10.0 * std::log10 (out / in);
    }

    ParamValues only (int index, float value)
    {
        ParamValues v {};
        v[(std::size_t) index] = value;
        return v;
    }
}

TEST_CASE ("tous les parametres au neutre : la boucle sort intacte", "[fx]")
{
    LoopFx fx;
    fx.prepare (rate);
    for (int i = 0; i < 4800; ++i)
    {
        const auto x = (float) std::sin (0.0123 * i);
        float l = x, r = -x;
        fx.process (l, r);
        REQUIRE (l == x);
        REQUIRE (r == -x);
    }
}

TEST_CASE ("FILT a gauche ferme l'aigu, a droite coupe le grave", "[fx]")
{
    REQUIRE (gainDb (only (param::filt, -1.0f), 5000.0) < -24.0);
    REQUIRE (std::abs (gainDb (only (param::filt, -1.0f), 50.0)) < 3.0);
    REQUIRE (gainDb (only (param::filt, 1.0f), 50.0) < -24.0);
    REQUIRE (std::abs (gainDb (only (param::filt, 1.0f), 15000.0)) < 3.0);
    // au debut de la course, le filtre est presque transparent
    REQUIRE (std::abs (gainDb (only (param::filt, -0.02f), 1000.0)) < 0.5);
    REQUIRE (std::abs (gainDb (only (param::filt, 0.02f), 1000.0)) < 0.5);
}

TEST_CASE ("KILL a fond retire le grave et garde le reste", "[fx]")
{
    REQUIRE (gainDb (only (param::kill, 1.0f), 60.0) < -30.0);
    REQUIRE (std::abs (gainDb (only (param::kill, 1.0f), 1000.0)) < 1.0);
    REQUIRE (std::abs (gainDb (only (param::kill, 0.02f), 60.0)) < 1.0);
}

TEST_CASE ("LOFI ne depasse pas le niveau d'entree, et reste proche au debut de la course", "[fx]")
{
    REQUIRE (gainDb (only (param::lofi, 1.0f), 200.0) <= 0.0);
    REQUIRE (gainDb (only (param::lofi, 1.0f), 200.0) > -6.0);
    REQUIRE (gainDb (only (param::lofi, 0.5f), 200.0) <= 1.0);
    REQUIRE (gainDb (only (param::lofi, 0.5f), 200.0) > -3.0);
    REQUIRE (std::abs (gainDb (only (param::lofi, 0.02f), 200.0)) < 0.5);
    // un signal faible remonte sous la saturation : + 3 dB au moins a mi-course
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setTargets (only (param::lofi, 0.5f));
        double in = 0.0, out = 0.0;
        for (int i = 0; i < 48000; ++i)
        {
            const auto x = (float) (0.02 * std::sin (twoPi * 200.0 * i / rate));
            float l = x, r = x;
            fx.process (l, r);
            if (i >= 24000) { in += (double) x * x; out += (double) l * l; }
        }
        REQUIRE (10.0 * std::log10 (out / in) > 3.0);
    }
    // a fond, la frequence tombe a 4 kHz et l'aigu est filtre : un 10 kHz sort tres attenue
    // (pas eteint : un peu de repliement est garde pour le mordant)
    REQUIRE (gainDb (only (param::lofi, 1.0f), 10000.0) < -12.0);
    // et l'effet mord tot : a 20 % de la course un signal faible a deja pris 3 dB
    REQUIRE (gainDb (only (param::lofi, 0.2f), 200.0, 0.02) > 3.0);
}

TEST_CASE ("tourner un parametre ne fait pas de saut : la valeur est lissee", "[fx]")
{
    for (int index : { param::filt, param::kill })
    {
        LoopFx fx;
        fx.prepare (rate);
        float last = 0.0f, jump = 0.0f;
        for (int i = 0; i < 48000; ++i)
        {
            if (i == 12000) fx.setTargets (only (index, 1.0f));
            if (i == 24000) fx.setTargets (only (index, 0.0f)); // retour au neutre
            if (i == 36000) fx.setTargets (only (index, index == param::filt ? -1.0f : 0.5f));
            const auto x = (float) (0.5 * std::sin (twoPi * 440.0 * i / rate));
            float l = x, r = x;
            fx.process (l, r);
            jump = std::max (jump, std::abs (l - last));
            last = l;
        }
        REQUIRE (jump < 0.06f); // la sinusoide seule : 0,029
    }
}

//==============================================================================
// Slice 3.B : DLY, FRZ, REV.

namespace
{
    constexpr double tick = 750.0;      // 160 BPM
    constexpr int echo = 18 * 750;      // 3/16 de mesure : 13 500 echantillons

    /** Effets prets, envois poses, puis une impulsion a l'instant 0 ; rend la sortie gauche et droite. */
    struct Tail
    {
        LoopFx fx;
        std::vector<float> left, right;

        explicit Tail (const ParamValues& values)
        {
            fx.prepare (rate);
            fx.setSamplesPerTick (tick);
            fx.setTargets (values);
            run (9600, 0.0f); // lissage des envois
            left.clear();
            right.clear();
        }

        void run (int samples, float first)
        {
            for (int i = 0; i < samples; ++i)
            {
                float l = i == 0 ? first : 0.0f, r = l;
                fx.process (l, r);
                left.push_back (l);
                right.push_back (r);
            }
        }

        float peak (int from, int to) const
        {
            float p = 0.0f;
            for (int i = from; i < to; ++i)
                p = std::max (p, std::abs (left[(std::size_t) i]));
            return p;
        }

        double energyDb (int from, int to) const
        {
            double e = 0.0;
            for (int i = from; i < to; ++i)
                e += (double) left[(std::size_t) i] * left[(std::size_t) i];
            return 10.0 * std::log10 (e / (to - from) + 1.0e-30);
        }
    };
}

TEST_CASE ("DLY : echos cales sur la clock, a 3/16 de mesure, feedback 50 %", "[fx][delay]")
{
    Tail t (only (param::dly, 1.0f));
    t.run (3 * echo + 100, 1.0f);
    REQUIRE (t.left[0] == 1.0f); // la boucle elle-meme passe intacte
    REQUIRE (t.peak (1, echo - 50) < 1.0e-4f);
    REQUIRE (t.peak (echo - 50, echo + 50) > 0.5f);          // premier echo
    REQUIRE (t.peak (echo + 200, 2 * echo - 50) < 0.05f);
    const float second = t.peak (2 * echo - 50, 2 * echo + 200); // adouci par la couleur du retour
    REQUIRE (second > 0.05f);
    REQUIRE (second < 0.5f);
}

TEST_CASE ("menu FX : le temps du delay passe a la croche, l'echo avance", "[fx][delay][menu]")
{
    Tail t (only (param::dly, 1.0f));
    t.fx.setDelayTicks (12);
    t.run (48000, 0.0f); // le temps glisse vers sa nouvelle valeur
    t.left.clear();
    t.run (2 * echo, 1.0f);
    constexpr int eighth = 12 * 750; // 9 000 echantillons
    REQUIRE (t.peak (1, eighth - 50) < 1.0e-3f);
    REQUIRE (t.peak (eighth - 50, eighth + 50) > 0.5f);
}

TEST_CASE ("menu FX : feedback a 0 %, un seul echo ; a 100 %, les echos tiennent sans s'emballer", "[fx][delay][menu]")
{
    Tail none (only (param::dly, 1.0f));
    none.fx.setDelayFeedback (0.0f);
    none.run (3 * echo, 1.0f);
    REQUIRE (none.peak (echo - 50, echo + 50) > 0.5f);
    REQUIRE (none.peak (2 * echo - 200, 2 * echo + 200) < 1.0e-4f);

    // Feedback a 100 % sous une entree continue a pleine echelle : le retour reste borne.
    LoopFx fx;
    fx.prepare (rate);
    fx.setSamplesPerTick (tick);
    fx.setDelayFeedback (1.0f);
    fx.setTargets (only (param::dly, 1.0f));
    float peak = 0.0f;
    for (int i = 0; i < 40 * echo; ++i) // periode de 135 echantillons : chaque tour retombe en phase
    {
        float l = (float) std::sin (twoPi * i / 135.0), r = l;
        fx.process (l, r);
        peak = std::max (peak, std::abs (l));
    }
    // Avant le limiteur, la somme montait entre 2 et 4,5 (boucle 1 + retour borne a 1 + 2).
    REQUIRE (peak > 0.99f);
    REQUIRE (peak <= LoopFx::limiterCeiling);
}

//==============================================================================
// Limiteur en bout de chaine (constat du 2026-12-09 : DLY et REV ecretaient).

namespace
{
    /** Sinusoide a pleine echelle, de periode 135 echantillons (chaque echo du
        delay retombe en phase), a travers les effets. */
    struct FullScale
    {
        float peak = 0.0f;
        int flat = 0; // cretes aplaties (suites d'au moins 3 echantillons au plafond) dans la derniere seconde
        std::vector<float> out;

        explicit FullScale (const ParamValues& values, int samples = 10 * echo)
        {
            LoopFx fx;
            fx.prepare (rate);
            fx.setSamplesPerTick (tick);
            fx.setTargets (values);
            int run = 0;
            for (int i = 0; i < samples; ++i)
            {
                float l = (float) std::sin (twoPi * i / 135.0), r = l;
                fx.process (l, r);
                peak = std::max (peak, std::abs (l));
                run = std::abs (l) >= LoopFx::limiterCeiling ? run + 1 : 0;
                if (run == 3 && i >= samples - 48000)
                    ++flat;
                out.push_back (l);
            }
        }
    };
}

TEST_CASE ("limiteur : DLY, FRZ ou REV sur une boucle a pleine echelle ne passent pas le plein niveau", "[fx][limiter]")
{
    for (const int index : { param::dly, param::frz, param::rev })
    {
        const FullScale f (only (index, 1.0f));
        REQUIRE (f.peak <= LoopFx::limiterCeiling);
        REQUIRE (f.peak > 0.9f); // la boucle n'est pas baissee pour autant
        REQUIRE (f.flat == 0);   // regime etabli : le gain est baisse, plus aucune crete n'est aplatie
    }
}

TEST_CASE ("limiteur : DLY et REV ensemble, le signal reste une sinusoide", "[fx][limiter]")
{
    ParamValues both {};
    both[(std::size_t) param::dly] = 1.0f;
    both[(std::size_t) param::rev] = 1.0f;
    const FullScale f (both);
    REQUIRE (f.peak <= LoopFx::limiterCeiling);

    // Regime etabli : la derniere periode garde sa forme, a un gain pres (pas d'ecretage).
    const auto n = f.out.size();
    float top = 0.0f;
    for (std::size_t i = n - 135; i < n; ++i)
        top = std::max (top, std::abs (f.out[i]));
    double error = 0.0, energy = 0.0;
    for (std::size_t i = n - 135; i < n; ++i)
    {
        // meilleure sinusoide de meme periode : projection sur sin et cos
        energy += (double) f.out[i] * f.out[i];
    }
    double a = 0.0, b = 0.0;
    for (std::size_t i = n - 135; i < n; ++i)
    {
        a += f.out[i] * std::sin (twoPi * (double) i / 135.0);
        b += f.out[i] * std::cos (twoPi * (double) i / 135.0);
    }
    a *= 2.0 / 135.0;
    b *= 2.0 / 135.0;
    for (std::size_t i = n - 135; i < n; ++i)
    {
        const double fit = a * std::sin (twoPi * (double) i / 135.0) + b * std::cos (twoPi * (double) i / 135.0);
        error += (f.out[i] - fit) * (f.out[i] - fit);
    }
    REQUIRE (top > 0.9f);
    REQUIRE (error / energy < 0.01); // moins de 1 % de l'energie hors de la fondamentale
}

TEST_CASE ("limiteur : sous le plein niveau, un effet en circuit ne change pas le gain", "[fx][limiter]")
{
    // DLY a fond sur une impulsion a 0,5 : echo a plein niveau du retour, rien de limite.
    Tail t (only (param::dly, 1.0f));
    t.run (echo + 100, 0.5f);
    REQUIRE (t.left[0] == 0.5f);
    REQUIRE (t.peak (echo - 50, echo + 50) > 0.25f);
}

TEST_CASE ("limiteur : effets revenus au neutre, le gain remonte et la boucle sort intacte", "[fx][limiter]")
{
    LoopFx fx;
    fx.prepare (rate);
    fx.setSamplesPerTick (tick);
    fx.setTargets (only (param::dly, 1.0f));
    for (int i = 0; i < 4 * echo; ++i)
    {
        float l = (float) std::sin (twoPi * i / 135.0), r = l;
        fx.process (l, r);
    }
    fx.setTargets ({});
    bool intact = false;
    const int recovery = (int) (LoopFx::limiterRecovery * rate); // au pire : le gain remonte de 0 a 1
    for (int i = 4 * echo; i < 4 * echo + recovery + 48000; ++i)
    {
        const auto x = (float) std::sin (twoPi * i / 135.0);
        float l = x, r = x;
        fx.process (l, r);
        intact = l == x;
    }
    REQUIRE (intact);
}

TEST_CASE ("menu FX : la resonance creuse une bosse a la coupure du filtre", "[fx][menu]")
{
    auto bump = [] (double resonance)
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setResonance (resonance);
        fx.setTargets (only (param::filt, -0.5f)); // passe-bas a mi-course : 20 000 x (80 / 20 000)^0,5 = 1 265 Hz
        double in = 0.0, out = 0.0;
        for (int i = 0; i < 48000; ++i)
        {
            const auto x = (float) (0.25 * std::sin (twoPi * 1265.0 * i / rate));
            float l = x, r = x;
            fx.process (l, r);
            if (i >= 24000)
            {
                in += (double) x * x;
                out += (double) l * l;
            }
        }
        return 10.0 * std::log10 (out / in);
    };
    REQUIRE (bump (0.0) < -2.0);  // Q 0,707 : - 3 dB a la coupure
    REQUIRE (bump (0.0) > -4.0);
    REQUIRE (bump (1.0) > 8.0);   // Q 2,83 : + 9 dB
    REQUIRE (bump (1.0) < 10.0);
    REQUIRE (bump (0.2) > bump (0.0));
}

TEST_CASE ("DLY suit le tempo : a 142 BPM l'echo recule", "[fx][delay]")
{
    Tail t (only (param::dly, 1.0f));
    t.fx.setSamplesPerTick (845.07);
    t.run (48000, 0.0f); // le temps glisse vers sa nouvelle valeur
    t.left.clear();
    t.run (20000, 1.0f);
    const int expected = (int) std::lround (18 * 845.07);
    REQUIRE (t.peak (1, expected - 100) < 0.01f);
    REQUIRE (t.peak (expected - 100, expected + 100) > 0.4f);
}

TEST_CASE ("FRZ seul, DLY a zero : la boucle seche s'efface, le fragment gele tourne sans s'eteindre", "[fx][delay]")
{
    Tail t (ParamValues {});
    auto loop = [] (int i) { return (float) (0.5 * std::sin (twoPi * 220.0 * i / rate)); };
    for (int i = 0; i < 2 * echo; ++i) // la boucle joue, rien au neutre : elle sort intacte
    {
        float l = loop (i), r = l;
        t.fx.process (l, r);
        REQUIRE (l == loop (i));
    }

    t.fx.setTargets (only (param::frz, 1.0f));
    t.run (9600, 0.0f); // le gel se pose
    t.left.clear();
    t.run (20 * echo, 0.8f); // une impulsion de plus : ni seche, ni dans le delay
    REQUIRE (std::abs (t.left[0]) < 0.6f);
    const double early = t.energyDb (echo, 2 * echo);
    const double late = t.energyDb (18 * echo, 19 * echo);
    REQUIRE (early > -20.0); // le fragment gele sort au niveau de la boucle (sinusoide a 0,5 : - 9 dB)
    REQUIRE (std::abs (late - early) < 1.0);
}

TEST_CASE ("FRZ a mi-course : boucle et fragment gele se croisent a puissance constante", "[fx][delay]")
{
    LoopFx fx;
    fx.prepare (rate);
    fx.setSamplesPerTick (tick);
    fx.setTargets (only (param::frz, 0.5f));
    double in = 0.0, out = 0.0;
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> noise (-0.5f, 0.5f);
    for (int i = 0; i < 6 * 48000; ++i)
    {
        const float x = noise (rng);
        float l = x, r = x;
        fx.process (l, r);
        if (i >= 3 * 48000) { in += (double) x * x; out += (double) l * l; }
    }
    REQUIRE (std::abs (10.0 * std::log10 (out / in)) < 2.5);
}

TEST_CASE ("REV : queue d'environ 3 s, differente a gauche et a droite", "[fx][reverb]")
{
    Tail t (only (param::rev, 1.0f));
    t.run (4 * 48000, 1.0f);
    const double early = t.energyDb (4800, 14400);     // de 0,1 a 0,3 s
    const double late = t.energyDb (148800, 158400);   // de 3,1 a 3,3 s
    REQUIRE (early > -60.0);
    REQUIRE (early - late > 45.0);
    REQUIRE (early - late < 80.0);
    double diff = 0.0;
    for (std::size_t i = 4800; i < 14400; ++i)
        diff += std::abs (t.left[i] - t.right[i]);
    REQUIRE (diff > 0.01);
}

TEST_CASE ("envois revenus a zero : une fois la queue eteinte, la boucle sort a nouveau intacte", "[fx][delay][reverb]")
{
    ParamValues v {};
    v[param::dly] = 1.0f;
    v[param::rev] = 1.0f;
    Tail t (v);
    t.run (4800, 1.0f);
    t.fx.setTargets (ParamValues {});
    t.run (12 * 48000, 0.0f);
    for (int i = 0; i < 4800; ++i)
    {
        const auto x = (float) std::sin (0.0123 * i);
        float l = x, r = -x;
        t.fx.process (l, r);
        REQUIRE (l == x);
        REQUIRE (r == -x);
    }
}

TEST_CASE ("boucle relachee : les queues sont videes", "[fx][delay][reverb]")
{
    ParamValues v {};
    v[param::dly] = 1.0f;
    v[param::rev] = 1.0f;
    Tail t (v);
    t.run (2000, 1.0f);
    t.fx.clearTails();
    t.left.clear();
    t.run (3 * echo, 0.0f);
    REQUIRE (t.peak (0, 3 * echo) == 0.0f);
}

// ---- Ordre des inserts (SPEC.md, « Slice 10 », 10.A)

namespace
{
    /** Sortie des effets sur un bruit, LOFI, FILT et KILL en circuit, pour un ordre donne (ou celui par defaut). */
    std::vector<float> ordered (const mrtrackz::param::Order* order)
    {
        LoopFx fx;
        fx.prepare (rate);
        if (order != nullptr)
            fx.setOrder (*order);
        ParamValues values {};
        values[param::lofi] = 0.8f;
        values[param::filt] = -0.6f;
        values[param::kill] = 0.7f;
        fx.setTargets (values);
        std::mt19937 random (7);
        std::uniform_real_distribution<float> noise (-0.8f, 0.8f);
        std::vector<float> out;
        for (int i = 0; i < 9600; ++i)
        {
            float l = noise (random), r = noise (random);
            fx.process (l, r);
            out.push_back (l);
            out.push_back (r);
        }
        return out;
    }
}

TEST_CASE ("ordre des inserts : LOFI, FILT, KILL donne la sortie d'avant la slice 10, echantillon par echantillon", "[fx][gabarit]")
{
    const mrtrackz::param::Order legacy { param::lofi, param::filt, param::kill };
    REQUIRE (mrtrackz::param::legacyOrder == legacy);
    REQUIRE (ordered (&legacy) == ordered (nullptr));
}

TEST_CASE ("ordre des inserts : le filtre apres le lo-fi en retire le mordant, avant il le laisse", "[fx][gabarit]")
{
    auto energy = [] (const std::vector<float>& x)
    {
        double sum = 0.0;
        for (std::size_t i = x.size() / 2; i < x.size(); ++i) // lissage passe
            sum += (double) x[i] * x[i];
        return sum;
    };
    const mrtrackz::param::Order lofiFirst { param::lofi, param::filt, param::kill };
    const mrtrackz::param::Order filterFirst { param::filt, param::kill, param::lofi };
    const auto a = ordered (&lofiFirst), b = ordered (&filterFirst);
    REQUIRE (a != b);
    // Passe-bas puis saturation et ecretage : les harmoniques reviennent apres le filtre, la sortie est plus forte.
    REQUIRE (energy (b) > 1.5 * energy (a));
}

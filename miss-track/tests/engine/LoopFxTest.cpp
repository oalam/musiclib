#include "engine/LoopFx.h"
#include "engine/Menu.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <random>
#include <string_view>
#include <utility>
#include <vector>

using misstrack::LoopFx;
using misstrack::ParamValues;
namespace param = misstrack::param;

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
    std::vector<float> ordered (const misstrack::param::Order* order)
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
    const misstrack::param::Order legacy { param::lofi, param::filt, param::kill, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor };
    REQUIRE (misstrack::param::legacyOrder == legacy);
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
    const misstrack::param::Order lofiFirst { param::lofi, param::filt, param::kill, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor };
    const misstrack::param::Order filterFirst { param::filt, param::kill, param::lofi, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor };
    const auto a = ordered (&lofiFirst), b = ordered (&filterFirst);
    REQUIRE (a != b);
    // Passe-bas puis saturation et ecretage : les harmoniques reviennent apres le filtre, la sortie est plus forte.
    REQUIRE (energy (b) > 1.5 * energy (a));
}

// ---- Lot 1 : GATE, DUCK, DROP, COMB, coupe-bas (SPEC.md, « Slice 10 », 10.D)

namespace
{
    constexpr double tickSamples = 500.0; // 120 BPM a 48 kHz : une croche = 6000 echantillons

    /** Valeurs au neutre : tout a zero, les seconds parametres a leur valeur hors gabarit. */
    ParamValues neutralValues()
    {
        ParamValues values {};
        for (int i = 0; i < param::count; ++i)
            values[(std::size_t) i] = param::value (i, param::neutral (i));
        return values;
    }

    /** Effets cales sur une clock a 120 BPM qui part de la position 0. */
    void prepareTimed (LoopFx& fx, const ParamValues& values)
    {
        fx.prepare (rate);
        fx.setSamplesPerTick (tickSamples);
        fx.setTick (0.0);
        fx.setTargets (values);
    }

    /** Sortie pour une entree constante de 0,5, lue a la position `tick` de la clock. */
    float levelAt (LoopFx& fx, int& sample, double tick)
    {
        float l = 0.5f, r = 0.5f;
        for (const int until = (int) std::lround (tick * tickSamples); sample <= until; ++sample)
        {
            l = r = 0.5f;
            fx.process (l, r);
        }
        return l;
    }

    /** Trous de DROP sur une mesure : vrai la ou le milieu de la double croche est coupe. */
    std::vector<bool> holes (LoopFx& fx, int& sample, int bar)
    {
        std::vector<bool> out;
        for (int slot = 0; slot < LoopFx::dropSlots; ++slot)
            out.push_back (levelAt (fx, sample, 96.0 * bar + 6.0 * slot + 3.0) < 0.25f);
        return out;
    }

    /** Puissance d'un signal a la frequence `hz` (Goertzel). */
    double powerAt (const std::vector<float>& x, double hz)
    {
        const double w = twoPi * hz / rate, c = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0;
        for (const float v : x)
        {
            const double s = v + c * s1 - s2;
            s2 = s1;
            s1 = s;
        }
        return s1 * s1 + s2 * s2 - c * s1 * s2;
    }
}

TEST_CASE ("lot 1 au neutre : la boucle sort intacte, echantillon par echantillon", "[fx][lot1]")
{
    LoopFx fx;
    prepareTimed (fx, neutralValues());
    std::mt19937 random (3);
    std::uniform_real_distribution<float> noise (-0.9f, 0.9f);
    for (int i = 0; i < 48000; ++i)
    {
        const float x = noise (random), y = noise (random);
        float l = x, r = y;
        fx.process (l, r, 0.9f); // un direct fort ne change rien tant que DUCK est a zero
        REQUIRE (l == x);
        REQUIRE (r == y);
    }
}

TEST_CASE ("GATE : ouvert sur le premier quart de la division, ferme ensuite a la profondeur reglee", "[fx][lot1]")
{
    for (int division = 0; division < param::gateDivisions; ++division)
    {
        auto values = neutralValues();
        values[param::gate] = 1.0f;
        values[param::gate2] = ((float) division + 0.5f) / (float) param::gateDivisions;
        LoopFx fx;
        prepareTimed (fx, values);
        const double ticks = param::gateTicks[(std::size_t) division];
        int sample = 0;
        const double start = 8.0 * ticks; // un multiple de la division, lissage passe
        REQUIRE (levelAt (fx, sample, start + 0.2 * ticks) > 0.49f);
        REQUIRE (levelAt (fx, sample, start + 0.45 * ticks) < 0.01f); // ferme des le deuxieme quart
        REQUIRE (levelAt (fx, sample, start + 0.9 * ticks) < 0.01f);
        REQUIRE (levelAt (fx, sample, start + 1.2 * ticks) > 0.49f);
    }

    auto values = neutralValues(); // GATE2 hors gabarit : 3/16 de mesure, 18 tics
    values[param::gate] = 0.5f;
    LoopFx fx;
    prepareTimed (fx, values);
    int sample = 0;
    REQUIRE (std::abs (levelAt (fx, sample, 90.0 + 11.0) - 0.25f) < 0.005f); // a mi-course : la partie fermee a mi-niveau
    REQUIRE (levelAt (fx, sample, 90.0 + 21.0) > 0.49f);                     // 3 tics dans la division suivante : ouvert
}

TEST_CASE ("GAIN : de - 12 a + 12 dB avant le limiteur, 0 dB au centre", "[fx]")
{
    auto level = [] (float gain, float in)
    {
        auto values = neutralValues();
        values[param::gain] = gain;
        LoopFx fx;
        prepareTimed (fx, values);
        float l = in, r = in;
        for (int i = 0; i < (int) rate; ++i) // 1 s : lissage passe
        {
            l = r = in;
            fx.process (l, r);
        }
        return l;
    };
    REQUIRE (level (0.0f, 0.1f) == 0.1f);                                 // au centre : la boucle sort intacte
    REQUIRE (std::abs (level (1.0f, 0.1f) - 0.1f * 3.981f) < 0.001f);     // + 12 dB : 10 puissance (12 / 20) = 3,981
    REQUIRE (std::abs (level (-1.0f, 0.1f) - 0.1f / 3.981f) < 0.0005f);   // - 12 dB
    REQUIRE (level (1.0f, 0.5f) <= 1.0f);                                 // 0,5 x 3,981 = 1,99 : le limiteur tient le plein niveau
    REQUIRE (level (1.0f, 0.5f) > 0.99f);
}

TEST_CASE ("GATE et DROP : hors circuit sans tempo", "[fx][lot1]")
{
    auto values = neutralValues();
    values[param::gate] = 1.0f;
    values[param::drop] = 1.0f;
    LoopFx fx;
    fx.prepare (rate);
    fx.setTargets (values);
    for (int i = 0; i < 24000; ++i)
    {
        float l = 0.5f, r = 0.5f;
        fx.process (l, r);
        REQUIRE (l == 0.5f);
    }
}

TEST_CASE ("DROP : le motif se repete de mesure en mesure, change a un nouveau tirage, et monter garde les trous", "[fx][lot1]")
{
    auto values = neutralValues();
    values[param::drop] = 0.5f;
    LoopFx fx;
    prepareTimed (fx, values);
    int sample = 0;
    const auto first = holes (fx, sample, 1);
    REQUIRE (holes (fx, sample, 2) == first);

    // Part de trous : 0,5 * 90 % = 45 %, mesuree sur 64 tirages de 16 doubles croches (1024).
    int cut = 0, changed = 0;
    auto before = first;
    for (int bar = 3; bar < 67; ++bar)
    {
        fx.reseedDrop();
        const auto now = holes (fx, sample, bar);
        cut += (int) std::count (now.begin(), now.end(), true);
        changed += now != before;
        before = now;
    }
    REQUIRE (changed >= 60);
    REQUIRE (std::abs (cut / 1024.0 - 0.45) < 0.06);

    // Meme tirage (celui du lancement), deux densites : les trous de la plus faible restent.
    values[param::drop] = 0.3f;
    LoopFx low, high;
    prepareTimed (low, values);
    values[param::drop] = 0.8f;
    prepareTimed (high, values);
    int a = 0, b = 0;
    const auto few = holes (low, a, 1), many = holes (high, b, 1);
    for (std::size_t i = 0; i < few.size(); ++i)
        REQUIRE ((! few[i] || many[i]));
    REQUIRE (std::count (many.begin(), many.end(), true) > std::count (few.begin(), few.end(), true));
}

TEST_CASE ("DUCK : la boucle s'efface sous le grave du direct et remonte dans le temps regle", "[fx][lot1]")
{
    auto values = neutralValues(); // DUCK2 hors gabarit : 150 ms
    values[param::duck] = 1.0f;
    auto run = [&values] (double hz, int at) // direct : une sinusoide de 0,5 pendant 0,5 s, puis le silence
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setTargets (values);
        float l = 0.5f, r = 0.5f;
        for (int i = 0; i <= at; ++i)
        {
            l = r = 0.5f;
            fx.process (l, r, i < 24000 ? (float) (0.5 * std::sin (twoPi * hz * i / rate)) : 0.0f);
        }
        return l;
    };
    REQUIRE (run (60.0, 23000) < 0.06f);           // sous le kick : - 24 dB, soit 0,5 * 0,063 = 0,032
    REQUIRE (run (60.0, 24000 + 960) < 0.2f);      // 20 ms apres : encore efface
    REQUIRE (run (60.0, 24000 + 7200 + 480) > 0.4f); // 150 ms apres (+ 10 ms de filtre) : revenu
    REQUIRE (run (2000.0, 23000) > 0.47f);         // un direct sans grave ne touche pas la boucle
}

TEST_CASE ("COMB : la resonance tombe sur la note reglee", "[fx][lot1]")
{
    for (const int note : { 0, 5, 22, 36 }) // do 2, fa 2, la# 3, do 5
    {
        auto values = neutralValues();
        values[param::comb] = 1.0f;
        values[param::comb2] = ((float) note + 0.5f) / (float) param::combNotes;
        LoopFx fx;
        fx.prepare (rate);
        fx.setTargets (values);
        std::mt19937 random (11);
        std::uniform_real_distribution<float> noise (-0.3f, 0.3f);
        const double hz = param::combLowHz * std::pow (2.0, note / 12.0);
        double on = 0.0, below = 0.0, above = 0.0;
        for (int segment = 0; segment < 24; ++segment) // moyenne sur 24 fenetres de 0,5 s
        {
            std::vector<float> out;
            for (int i = 0; i < 24000; ++i)
            {
                float l = noise (random), r = l;
                fx.process (l, r);
                out.push_back (l);
            }
            if (segment == 0) // lissage et montee de la resonance
                continue;
            on += powerAt (out, hz);
            below += powerAt (out, hz * std::pow (2.0, -1.0 / 12.0));
            above += powerAt (out, hz * std::pow (2.0, 1.0 / 12.0));
        }
        INFO ("note " << note);
        REQUIRE (on > 10.0 * below); // un demi-ton a cote : au moins 10 dB dessous
        REQUIRE (on > 10.0 * above);
    }
}

TEST_CASE ("coupe-bas a l'entree du delay et de la reverb : OFF ne change rien, 400 Hz retire le grave des queues", "[fx][lot1]")
{
    auto tails = [] (double cut, bool set)
    {
        auto values = neutralValues();
        values[param::dly] = 1.0f;
        values[param::rev] = 1.0f;
        LoopFx fx;
        prepareTimed (fx, values);
        if (set)
            fx.setTailLowCut (cut);
        std::vector<float> out;
        for (int i = 0; i < 48000; ++i) // 60 Hz pendant 0,25 s, puis les queues seules
        {
            float l = i < 12000 ? (float) (0.4 * std::sin (twoPi * 60.0 * i / rate)) : 0.0f, r = l;
            fx.process (l, r);
            out.push_back (l);
        }
        return out;
    };
    const auto plain = tails (0.0, false);
    REQUIRE (tails (0.0, true) == plain);
    auto energy = [] (const std::vector<float>& x)
    {
        double sum = 0.0;
        for (std::size_t i = 24000; i < x.size(); ++i)
            sum += (double) x[i] * x[i];
        return sum;
    };
    REQUIRE (energy (plain) > 0.0);
    REQUIRE (energy (tails (400.0, true)) < 0.01 * energy (plain)); // (60 / 400)^4 = 0,0005 en puissance
}

// ---- NOISE (SPEC.md, « NOISE, FLNG, CHOR », 10.J)

namespace
{
    constexpr double noiseSamplesPerTick = 750.0; // 160 BPM : 72 000 echantillons par mesure, 96 tics

    struct NoiseTake
    {
        std::vector<float> left, right;
        double rms() const
        {
            double sum = 0.0;
            for (const float x : left)
                sum += (double) x * x;
            return std::sqrt (sum / (double) left.size());
        }
        float peak() const
        {
            float p = 0.0f;
            for (std::size_t i = 0; i < left.size(); ++i)
                p = std::max ({ p, std::abs (left[i]), std::abs (right[i]) });
            return p;
        }
        /** Niveau en dB, par rapport a l'ensemble, de ce qui passe un passe-haut a 12 dB par octave regle sur `hz`. */
        double aboveDb (double hz) const
        {
            misstrack::Svf high;
            high.set (hz, 0.707, rate);
            double sum = 0.0, all = 0.0;
            for (const float x : left)
            {
                const double y = high.highPass (x);
                sum += y * y;
                all += (double) x * x;
            }
            return 10.0 * std::log10 (sum / all);
        }
    };

    ParamValues noiseValues (float level, int type)
    {
        ParamValues v {};
        v[param::noise] = level;
        v[param::noise2] = ((float) type + 0.5f) / (float) param::noiseTypes;
        return v;
    }

    /** Souffle seul (boucle muette), une demi-seconde, lissage passe. */
    NoiseTake noiseTake (LoopFx& fx, const ParamValues& values, int samples = 24000)
    {
        fx.setTargets (values);
        NoiseTake take;
        for (int i = 0; i < 4800 + samples; ++i)
        {
            float l = 0.0f, r = 0.0f;
            fx.process (l, r);
            if (i >= 4800)
            {
                take.left.push_back (l);
                take.right.push_back (r);
            }
        }
        return take;
    }

    /** Niveau attendu, en dB, d'un bruit blanc de crete 1 (puissance 1/3) derriere un passe-bas de
        Butterworth a 2 poles : bande equivalente de 1,11 fois la coupure, sur 24 kHz. */
    double lowPassedDb (double cutoffHz) { return 10.0 * std::log10 (1.11 * cutoffHz / 24000.0 / 3.0); }
    double db (double x) { return 20.0 * std::log10 (x); }
}

TEST_CASE ("NOISE a 0 : la boucle sort intacte, quel que soit le type", "[fx][noise]")
{
    for (int type = 0; type < param::noiseTypes; ++type)
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setSamplesPerTick (noiseSamplesPerTick);
        fx.setTargets (noiseValues (0.0f, type));
        for (int i = 0; i < 4800; ++i)
        {
            const auto x = (float) std::sin (0.0123 * i);
            float l = x, r = -x;
            fx.process (l, r);
            REQUIRE (l == x);
            REQUIRE (r == -x);
        }
    }
}

TEST_CASE ("NOISE, WHT et PNK : le niveau suit NOISE, - 6 dBFS en crete a fond, deux bruits sans lien, le rose plus sombre", "[fx][noise]")
{
    LoopFx white, pink;
    white.prepare (rate);
    pink.prepare (rate);
    const auto w = noiseTake (white, noiseValues (1.0f, param::noiseWhite), 480000);
    const auto p = noiseTake (pink, noiseValues (1.0f, param::noisePink), 480000);
    REQUIRE (w.peak() <= 0.5f);
    REQUIRE (w.peak() > 0.49f);
    REQUIRE (p.peak() <= 0.5f);
    REQUIRE (p.peak() > 0.35f);
    REQUIRE (db (w.rms()) == Catch::Approx (db (0.5 / std::sqrt (3.0))).margin (0.2)); // bruit uniforme : crete / racine de 3

    double cross = 0.0;
    for (std::size_t i = 0; i < w.left.size(); ++i)
        cross += (double) w.left[i] * w.right[i];
    REQUIRE (std::abs (cross / (double) w.left.size()) < 0.01 * w.rms() * w.rms()); // gauche et droite sans lien

    REQUIRE (w.aboveDb (6000.0) > -2.0);                      // blanc : les trois quarts de la puissance au-dessus de 6 kHz
    REQUIRE (p.aboveDb (6000.0) < w.aboveDb (6000.0) - 6.0);  // rose : l'aigu en retrait

    LoopFx half;
    half.prepare (rate);
    REQUIRE (noiseTake (half, noiseValues (0.5f, param::noiseWhite)).peak() == Catch::Approx (0.25f).margin (0.01));
}

TEST_CASE ("NOISE : le tirage repart de sa graine au depart de la butee A", "[fx][noise]")
{
    LoopFx fx;
    fx.prepare (rate);
    const auto values = noiseValues (1.0f, param::noisePink);
    noiseTake (fx, values); // valeurs posees
    fx.restartNoise();
    const auto first = noiseTake (fx, values, 2000);
    const auto later = noiseTake (fx, values, 2000);
    fx.restartNoise();
    const auto again = noiseTake (fx, values, 2000);
    REQUIRE (first.left == again.left);
    REQUIRE (first.right == again.right);
    REQUIRE (first.left != later.left);
}

TEST_CASE ("NOISE, UP : la valeur de NOISE ouvre le passe-bas de 200 Hz a 12 kHz et monte le niveau de - 18 dB a 0 dB", "[fx][noise]")
{
    LoopFx fx;
    fx.prepare (rate);
    fx.setNoiseQ (misstrack::menu::noiseQ[1]); // LO : pas de bosse, le niveau se calcule
    for (const double x : { 0.1, 0.5 })
    {
        INFO ("NOISE a " << x);
        const double hz = 200.0 * std::pow (60.0, x); // parts egales d'octave : 12 000 / 200 = 60
        const auto take = noiseTake (fx, noiseValues ((float) x, param::noiseUp));
        REQUIRE (db (take.rms()) == Catch::Approx (db (0.5) - 18.0 * (1.0 - x) + lowPassedDb (hz)).margin (1.5));
        REQUIRE (take.aboveDb (hz / 3.0) > -3.0);  // la coupure n'est pas plus bas
        REQUIRE (take.aboveDb (4.0 * hz) < -12.0); // ni plus haut
    }
    const auto end = noiseTake (fx, noiseValues (1.0f, param::noiseUp));
    REQUIRE (db (end.rms()) > db (0.5 / std::sqrt (3.0)) - 3.5); // le bruit blanc au niveau regle, moins ce que retire le passe-bas a 12 kHz (3 dB)
    REQUIRE (db (end.rms()) < db (0.5 / std::sqrt (3.0)) + 0.5);
    REQUIRE (end.aboveDb (6000.0) > -6.0);

    // Debut de course : le souffle entre sans saut (5 % de la course pour atteindre - 18 dB).
    const auto entry = noiseTake (fx, noiseValues (0.01f, param::noiseUp));
    REQUIRE (db (entry.rms()) < db (noiseTake (fx, noiseValues (0.05f, param::noiseUp)).rms()) - 10.0);
}

TEST_CASE ("NOISE : sans tempo le souffle joue ; NOISE LVL le dose ; NOISE RES sur HI creuse une bosse", "[fx][noise]")
{
    auto level = [] (int type, float x, double q, float amount = 1.0f)
    {
        LoopFx fx;
        fx.prepare (rate); // pas de clock
        fx.setNoiseQ (q);
        fx.setNoiseLevel (amount);
        return db (noiseTake (fx, noiseValues (x, type)).rms());
    };
    const double low = misstrack::menu::noiseQ[1], high = misstrack::menu::noiseQ[0];
    for (int type = 0; type < param::noiseTypes; ++type)
    {
        INFO (param::noiseNames[(std::size_t) type]);
        REQUIRE (level (type, 0.5f, high) > -80.0);
        REQUIRE (level (type, 0.5f, high, 0.5f) == Catch::Approx (level (type, 0.5f, high) - 6.0).margin (0.3)); // NOISE LVL a 50 % : 6 dB de moins
        if (type == param::noiseDown) // DOWN : le passe-bas se ferme pendant que le niveau monte, la force reste a peu pres la meme
            REQUIRE (level (type, 1.0f, high) == Catch::Approx (level (type, 0.2f, high)).margin (6.0));
        else
            REQUIRE (level (type, 1.0f, high) > level (type, 0.2f, high) + 6.0); // monter NOISE renforce le souffle
    }
    REQUIRE (level (param::noiseUp, 0.5f, high) > level (param::noiseUp, 0.5f, low) + 5.0);
}

TEST_CASE ("NOISE, les autres formes : DOWN part de l'aigu, HP s'etoffe vers le grave, BP est une bande qui monte", "[fx][noise]")
{
    auto take = [] (int type, float x)
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setNoiseQ (type == param::noiseBand ? misstrack::menu::noiseQ[0] : misstrack::menu::noiseQ[1]);
        return noiseTake (fx, noiseValues (x, type));
    };
    // DOWN : passe-bas de 12 kHz vers 200 Hz. A 0,5 : 1 549 Hz, comme UP ; a 0,9 : 301 Hz.
    REQUIRE (take (param::noiseDown, 0.1f).aboveDb (2000.0) > -3.0);
    REQUIRE (take (param::noiseDown, 0.9f).aboveDb (4.0 * 301.0) < -12.0);
    // HP : passe-haut de 12 kHz vers 200 Hz. Au debut il ne reste que l'aigu, a fond presque tout.
    REQUIRE (take (param::noiseHigh, 0.1f).aboveDb (6000.0) > -1.5);
    REQUIRE (db (take (param::noiseHigh, 1.0f).rms()) == Catch::Approx (db (0.5 / std::sqrt (3.0))).margin (0.5));
    // BP : bande etroite de 200 Hz a 8 kHz ; a 0,5 : racine de (200 x 8 000) = 1 265 Hz.
    const auto band = take (param::noiseBand, 0.5f);
    REQUIRE (band.aboveDb (1265.0 / 3.0) > -3.0);
    REQUIRE (band.aboveDb (8.0 * 1265.0) < -10.0);
}

TEST_CASE ("NOISE, CRSH et DUST : des paliers de plus en plus courts, des claquements de plus en plus serres", "[fx][noise]")
{
    auto take = [] (int type, float x)
    {
        LoopFx fx;
        fx.prepare (rate);
        return noiseTake (fx, noiseValues (x, type));
    };
    auto changes = [] (const NoiseTake& t) // part des echantillons differents du precedent
    {
        int n = 0;
        for (std::size_t i = 1; i < t.left.size(); ++i)
            n += t.left[i] != t.left[i - 1];
        return (double) n / (double) t.left.size();
    };
    auto sounding = [] (const NoiseTake& t) // part des echantillons non nuls
    {
        return (double) std::count_if (t.left.begin(), t.left.end(), [] (float x) { return x != 0.0f; }) / (double) t.left.size();
    };
    // CRSH a 0,2 : 200 x 240^0,2 = 599 paliers par seconde, soit 1,2 % des echantillons ; a fond : tous.
    REQUIRE (changes (take (param::noiseCrush, 0.2f)) == Catch::Approx (599.0 / rate).epsilon (0.15));
    REQUIRE (changes (take (param::noiseCrush, 1.0f)) > 0.99);
    // DUST a 0,3 : 0,0005 x 2 000^0,3 = 0,49 % des echantillons ; a fond : tous.
    REQUIRE (sounding (take (param::noiseDust, 0.3f)) == Catch::Approx (0.0049).epsilon (0.3));
    REQUIRE (sounding (take (param::noiseDust, 1.0f)) > 0.99);
    REQUIRE (take (param::noiseDust, 0.3f).peak() > 0.4f); // clairseme, mais chaque claquement a plein niveau
}

TEST_CASE ("NOISE est un insert : FILT place apres filtre le souffle, place avant non", "[fx][noise][gabarit]")
{
    auto take = [] (const misstrack::param::Order* order, float filt)
    {
        LoopFx fx;
        fx.prepare (rate);
        if (order != nullptr)
            fx.setOrder (*order);
        auto values = noiseValues (1.0f, param::noiseWhite);
        values[param::filt] = filt;
        return noiseTake (fx, values);
    };
    const misstrack::param::Order noiseFirst { param::noise, param::filt, param::lofi, param::kill, param::gate, param::duck, param::drop, param::comb, param::flng, param::chor };
    const misstrack::param::Order filterFirst { param::filt, param::noise, param::lofi, param::kill, param::gate, param::duck, param::drop, param::comb, param::flng, param::chor };
    const auto alone = take (nullptr, 0.0f);
    const auto before = take (&filterFirst, -1.0f); // passe-bas a 80 Hz avant le souffle : il n'y touche pas
    const auto after = take (&noiseFirst, -1.0f);   // apres : il n'en reste que le grave
    REQUIRE (before.left == alone.left);
    REQUIRE (before.right == alone.right);
    REQUIRE (db (after.rms()) < db (alone.rms()) - 20.0);
}

TEST_CASE ("NOISE TIME : pousse d'un coup, le souffle monte sur la duree reglee puis tient ; il redescend aussitot", "[fx][noise]")
{
    LoopFx fx;
    fx.prepare (rate);
    fx.setSamplesPerTick (noiseSamplesPerTick);
    fx.setNoiseTicks (4 * 96); // toute la course en 4 mesures : 288 000 echantillons
    fx.setTargets (noiseValues (1.0f, param::noiseWhite)); // WHT : le niveau suit la position
    auto run = [&fx] (int samples)
    {
        float peak = 0.0f;
        for (int i = 0; i < samples; ++i)
        {
            float l = 0.0f, r = 0.0f;
            fx.process (l, r);
            if (i >= samples - 2400)
                peak = std::max (peak, std::abs (l));
        }
        return peak;
    };
    REQUIRE (run (7200) < 0.02f);                                   // un dixieme de mesure : 2,5 % de la course
    REQUIRE (fx.noisePosition() == Catch::Approx (0.025f).margin (0.002));
    REQUIRE (run (144000 - 7200) == Catch::Approx (0.25f).margin (0.01)); // 2 mesures : la moitie
    REQUIRE (run (144000) == Catch::Approx (0.5f).margin (0.01));         // 4 mesures : en haut
    REQUIRE (run (288000) == Catch::Approx (0.5f).margin (0.01));         // et il tient, sans reboucler
    REQUIRE (fx.noisePosition() == 1.0f);

    fx.setTargets (noiseValues (0.2f, param::noiseWhite)); // redescente : aussitot (le lissage des valeurs seul)
    REQUIRE (run (14400) == Catch::Approx (0.1f).margin (0.01));

    fx.setTargets (noiseValues (0.6f, param::noiseWhite)); // remontee de 0,4 : 1,6 mesure, soit 115 200 echantillons
    REQUIRE (run (57600) == Catch::Approx (0.2f).margin (0.01));
    REQUIRE (run (57600 + 4800) == Catch::Approx (0.3f).margin (0.01));

    fx.restartNoise(); // depart de la butee A : la montee repart du bas
    REQUIRE (fx.noisePosition() == 0.0f);

    LoopFx off; // OFF : il suit sa valeur
    off.prepare (rate);
    off.setSamplesPerTick (noiseSamplesPerTick);
    REQUIRE (noiseTake (off, noiseValues (1.0f, param::noiseWhite), 2400).peak() > 0.45f);
}

// ---- FLNG (SPEC.md, « NOISE, FLNG, CHOR », 10.K)

namespace
{
    constexpr double flngSamplesPerTick = 750.0; // 160 BPM
    constexpr double flngOrigin = 960.0;         // origine des rampes : la barre 10

    ParamValues flngValues (float amount, int rate)
    {
        ParamValues v {};
        v[param::flng] = amount;
        v[param::flng2] = ((float) rate + 0.5f) / (float) param::flngRates;
        return v;
    }

    /** Retard joue, en echantillons, `ticks` tics apres l'origine : rang de l'echo d'un coup sec
        (reinjection a 0, le coup sec sort a 0,5 au rang 0 et son echo a 0,5 au rang du retard). */
    int flngEcho (int rate, double ticks)
    {
        LoopFx fx;
        fx.prepare (::rate);
        fx.setSamplesPerTick (flngSamplesPerTick);
        fx.setFlangerFeedback (0.0f);
        fx.setMotionOrigin (flngOrigin);
        fx.setTargets (flngValues (1.0f, rate));
        for (int i = 0; i < 4800; ++i) // lissage passe
        {
            float l = 0.0f, r = 0.0f;
            fx.process (l, r);
        }
        fx.setTick (flngOrigin + ticks - 200.0 / flngSamplesPerTick);
        for (int i = 0; i < 200; ++i) // le retard rejoint sa cible
        {
            float l = 0.0f, r = 0.0f;
            fx.process (l, r);
        }
        int best = 0;
        float peak = 0.0f;
        for (int i = 0; i < 400; ++i)
        {
            float l = i == 0 ? 1.0f : 0.0f, r = l;
            fx.process (l, r);
            if (i == 0)
                REQUIRE (l == Catch::Approx (0.5f).margin (0.001));
            else if (std::abs (l) > peak)
            {
                peak = std::abs (l);
                best = i;
            }
        }
        REQUIRE (peak > 0.25f); // l'echo, reparti sur deux echantillons au plus
        return best;
    }

    /** Rang attendu de cet echo : le retard glisse pendant que le coup sec attend dans la ligne. */
    int flngExpected (int rate, double ticks)
    {
        const int period = param::flngTicks[(std::size_t) rate];
        for (int n = 1; n < 400; ++n)
            if (0.001 * ::rate * param::flngDelayMs (param::flngSweep (ticks + n / flngSamplesPerTick, period)) <= n)
                return n;
        return 400;
    }
}

TEST_CASE ("FLNG a 0, ou sans tempo : la boucle sort intacte, quelle que soit la duree du balayage", "[fx][flng]")
{
    for (int rate = 0; rate < param::flngRates; ++rate)
        for (const bool timed : { true, false })
        {
            LoopFx fx;
            fx.prepare (::rate);
            if (timed)
                fx.setSamplesPerTick (flngSamplesPerTick);
            fx.setTargets (flngValues (timed ? 0.0f : 1.0f, rate)); // sans tempo, meme a fond : hors circuit
            for (int i = 0; i < 9600; ++i)
            {
                const auto x = (float) (0.5 * std::sin (twoPi * 440.0 * i / ::rate));
                float l = x, r = -x;
                fx.process (l, r);
                REQUIRE (l == x);
                REQUIRE (r == -x);
            }
        }
}

TEST_CASE ("FLNG : le retard part de 6 ms a l'origine, passe a 0,3 ms a la moitie du balayage et revient a 6 ms", "[fx][flng]")
{
    REQUIRE (param::flngDelayMs (0.0) == Catch::Approx (6.0));
    REQUIRE (param::flngDelayMs (1.0) == Catch::Approx (0.3));
    REQUIRE (param::flngSweep (0.0, 384) == 0.0);
    REQUIRE (param::flngSweep (192.0, 384) == 1.0);
    REQUIRE (param::flngSweep (96.0, 384) == Catch::Approx (0.5));
    REQUIRE (param::flngSweep (288.0, 384) == Catch::Approx (0.5)); // triangle : meme retard a l'aller et au retour

    // 8 mesures : le retard ne bouge presque pas pendant la mesure. 6 ms = 288 echantillons, 0,3 ms = 14,4.
    REQUIRE (std::abs (flngEcho (0, 0.0) - 288) <= 2);
    REQUIRE (std::abs (flngEcho (0, 384.0) - 14) <= 1);
    REQUIRE (std::abs (flngEcho (0, 767.9) - 288) <= 2);

    for (int rate = 0; rate < param::flngRates; ++rate) // les 6 durees : debut, quart, moitie, fin
    {
        const double period = param::flngTicks[(std::size_t) rate];
        for (const double part : { 0.0, 0.25, 0.5, 0.999 })
        {
            INFO (param::flngNames[(std::size_t) rate] << ", a " << part << " du balayage");
            REQUIRE (std::abs (flngEcho (rate, part * period) - flngExpected (rate, part * period)) <= 3);
        }
        REQUIRE (flngEcho (rate, 0.5 * period) <= 16);
        REQUIRE (flngEcho (rate, 0.0) > 240);
    }
}

TEST_CASE ("FLNG : meme retard a gauche et a droite, la somme mono est le flanger de la somme", "[fx][flng]")
{
    LoopFx stereo, mono;
    for (LoopFx* fx : { &stereo, &mono })
    {
        fx->prepare (rate);
        fx->setSamplesPerTick (flngSamplesPerTick);
        fx->setTargets (flngValues (1.0f, 3)); // 1 mesure
    }
    std::minstd_rand random (11);
    std::uniform_real_distribution<float> noise (-0.2f, 0.2f); // sous le plein niveau : le limiteur ne travaille pas
    double sumIn = 0.0, sumOut = 0.0;
    for (int i = 0; i < 144000; ++i) // deux balayages
    {
        float l = noise (random), r = noise (random);
        float m = 0.5f * (l + r), m2 = m;
        sumIn += (double) m * m;
        stereo.process (l, r);
        mono.process (m, m2);
        REQUIRE (m == m2);
        REQUIRE (0.5f * (l + r) == Catch::Approx (m).margin (1.0e-5));
        if (i >= 4800)
            sumOut += (double) m * m;
    }
    // Pas d'annulation hors des creux du peigne : sur un bruit blanc la somme mono perd ce que perd
    // chaque canal seul (- 3,8 dB a fond, cf. le test de FLNG FBK), rien de plus.
    REQUIRE (10.0 * std::log10 (sumOut / sumIn) > -4.5);
}

TEST_CASE ("FLNG FBK : la reinjection creuse le peigne, le grave ne monte pas", "[fx][flng]")
{
    auto take = [] (float feedback)
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setSamplesPerTick (flngSamplesPerTick);
        fx.setFlangerFeedback (feedback);
        fx.setTargets (flngValues (1.0f, 3));
        std::minstd_rand random (5);
        std::uniform_real_distribution<float> noise (-0.1f, 0.1f);
        double in = 0.0, out = 0.0;
        float peak = 0.0f;
        for (int i = 0; i < 144000; ++i)
        {
            float l = noise (random), r = l;
            const float x = l;
            fx.process (l, r);
            if (i >= 4800)
            {
                in += (double) x * x;
                out += (double) l * l;
                peak = std::max (peak, std::abs (l));
            }
        }
        return std::pair { 10.0 * std::log10 (out / in), peak };
    };
    const auto none = take (0.0f), usual = take (0.6f), most = take (0.9f);
    // Sans reinjection : 0,5 sec + 0,5 retarde, sans lien sur un bruit blanc. La lecture entre deux
    // echantillons adoucit l'aigu du signal retarde (2 / 3 de sa puissance en moyenne) :
    // 10 log (0,25 + 0,25 x 2 / 3) = - 3,8 dB.
    REQUIRE (none.first == Catch::Approx (-3.8).margin (0.5));
    REQUIRE (usual.first > none.first);
    REQUIRE (usual.first < 0.0);
    REQUIRE (most.first > usual.first);
    REQUIRE (most.first < 3.0);
    REQUIRE (most.second > usual.second);                       // des cretes plus hautes sur les dents du peigne
    REQUIRE (usual.second > none.second);

    // Le grave : la reinjection ne reprend que ce qui passe 150 Hz. A 50 Hz et FLNG FBK a 90 %, le
    // niveau ne passe jamais celui de l'entree de plus de 1 dB sur tout un balayage.
    LoopFx fx;
    fx.prepare (rate);
    fx.setSamplesPerTick (flngSamplesPerTick);
    fx.setFlangerFeedback (0.9f);
    fx.setTargets (flngValues (1.0f, 3));
    float peak = 0.0f;
    for (int i = 0; i < 144000; ++i)
    {
        float l = (float) (0.1 * std::sin (twoPi * 50.0 * i / rate)), r = l;
        fx.process (l, r);
        if (i >= 4800)
            peak = std::max (peak, std::abs (l));
    }
    REQUIRE (peak < 0.1f * 1.122f);
}

// ---- CHOR (SPEC.md, « NOISE, FLNG, CHOR », 10.L)

namespace
{
    ParamValues chorValues (float amount, float speed)
    {
        ParamValues v {};
        v[param::chor] = amount;
        v[param::chor2] = speed;
        return v;
    }

    /** Rang et hauteur de la plus forte valeur de `x` entre `from` et `to`. */
    std::pair<int, float> strongest (const std::vector<float>& x, int from, int to)
    {
        int best = from;
        for (int i = from; i < to; ++i)
            if (std::abs (x[(std::size_t) i]) > std::abs (x[(std::size_t) best]))
                best = i;
        return { best, std::abs (x[(std::size_t) best]) };
    }
}

TEST_CASE ("CHOR a 0 : la boucle sort intacte, quelle que soit la vitesse", "[fx][chor]")
{
    for (const float speed : { 0.0f, 0.458f, 1.0f })
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setTargets (chorValues (0.0f, speed));
        for (int i = 0; i < 9600; ++i)
        {
            const auto x = (float) (0.5 * std::sin (twoPi * 440.0 * i / rate));
            float l = x, r = -x;
            fx.process (l, r);
            REQUIRE (l == x);
            REQUIRE (r == -x);
        }
    }
}

TEST_CASE ("CHOR : le grave reste sec sous 150 Hz, l'aigu est brasse", "[fx][chor]")
{
    // Niveau le plus bas et le plus haut de la sortie, en dB par rapport a l'entree, par tranches d'une
    // periode du signal, sur 4 s a 0,6 Hz (plus de deux tours de la modulation), CHOR a fond.
    auto swing = [] (double hz)
    {
        LoopFx fx;
        fx.prepare (rate);
        fx.setTargets (chorValues (1.0f, 0.458f));
        const int window = (int) std::lround (rate / hz);
        double low = 100.0, high = -100.0;
        float peak = 0.0f;
        for (int i = 0; i < 4 * 48000 + 9600; ++i)
        {
            float l = (float) (0.2 * std::sin (twoPi * hz * i / rate)), r = l;
            fx.process (l, r);
            if (i < 9600)
                continue;
            peak = std::max (peak, std::abs (l));
            if ((i - 9600) % window == window - 1)
            {
                const double level = 20.0 * std::log10 (peak / 0.2);
                low = std::min (low, level);
                high = std::max (high, level);
                peak = 0.0f;
            }
        }
        return std::pair { low, high };
    };
    for (const double hz : { 40.0, 60.0, 75.0 })
    {
        INFO (hz << " Hz");
        const auto [low, high] = swing (hz);
        REQUIRE (low > -1.0);
        REQUIRE (high < 1.0);
    }
    const auto [low, high] = swing (1000.0);
    REQUIRE (high - low > 3.0); // a 1 kHz les voix battent contre le son sec
}

TEST_CASE ("CHOR2 : la modulation tourne de 0,1 a 5 Hz, 0,6 Hz au neutre, sans clock", "[fx][chor]")
{
    REQUIRE (param::chorHz (0.0) == Catch::Approx (0.1));
    REQUIRE (param::chorHz (1.0) == Catch::Approx (5.0));
    REQUIRE (param::chorHz (param::neutral (param::chor2) / 1024.0) == Catch::Approx (0.6).margin (0.005));
    char shown[8];
    REQUIRE (param::valueText (param::chor2, param::neutral (param::chor2) / 1024.0f, shown, sizeof shown));
    REQUIRE (std::string_view (shown) == "0.6HZ");

    auto turns = [] (float speed, int samples)
    {
        LoopFx fx;
        fx.prepare (rate); // pas de tempo : le chorus joue quand meme
        fx.setTargets (chorValues (1.0f, speed));
        for (int i = 0; i < 4800; ++i) // lissage passe : la vitesse est posee
        {
            float l = 0.0f, r = 0.0f;
            fx.process (l, r);
        }
        const float before = fx.chorusPhase();
        for (int i = 0; i < samples; ++i)
        {
            float l = 0.0f, r = 0.0f;
            fx.process (l, r);
        }
        float moved = fx.chorusPhase() - before;
        return moved < 0.0f ? moved + 1.0f : moved;
    };
    REQUIRE (turns (0.0f, 48000) == Catch::Approx (0.1).margin (0.003));  // 0,1 Hz : un dixieme de tour par seconde
    REQUIRE (turns (1.0f, 4800) == Catch::Approx (0.5).margin (0.005));   // 5 Hz : un demi-tour en 100 ms
    REQUIRE (turns (0.458f, 48000) == Catch::Approx (0.6).margin (0.01)); // 50^0,458 = 6 : 0,6 Hz
}

TEST_CASE ("CHOR : deux voix autour de 12 ms, en quadrature, le canal droit un quart de tour plus loin", "[fx][chor]")
{
    // A 0,1 Hz, apres 0,2 s de lissage, la modulation a fait 0,02 tour : sin = 0,125, cos = 0,992.
    // Profondeur a fond : 4 ms = 192 echantillons, autour de 12 ms = 576.
    // Gauche : 576 + 192 x 0,125 = 600 et 576 + 192 x 0,992 = 766.
    // Droite : 766 et 576 - 24 = 552.
    LoopFx fx;
    fx.prepare (rate);
    fx.setTargets (chorValues (1.0f, 0.0f));
    for (int i = 0; i < 9600; ++i)
    {
        float l = 0.0f, r = 0.0f;
        fx.process (l, r);
    }
    std::vector<float> left, right;
    for (int i = 0; i < 1000; ++i)
    {
        float l = i == 0 ? 1.0f : 0.0f, r = l;
        fx.process (l, r);
        left.push_back (l);
        right.push_back (r);
    }
    const auto l1 = strongest (left, 500, 680), l2 = strongest (left, 680, 900);
    const auto r1 = strongest (right, 680, 900), r2 = strongest (right, 450, 680);
    REQUIRE (std::abs (l1.first - 600) <= 4);
    REQUIRE (std::abs (l2.first - 766) <= 4);
    REQUIRE (std::abs (r1.first - 766) <= 4);
    REQUIRE (std::abs (r2.first - 552) <= 4);
    for (const auto& voice : { l1, l2, r1, r2 }) // chaque voix : la moitie de la part des voix, 0,5 x 0,5 = 0,25, repartie sur deux echantillons au plus
        REQUIRE (voice.second > 0.12f);

    // A mi-course, la profondeur est moitie moindre : 576 + 96 x 0,992 = 671.
    LoopFx half;
    half.prepare (rate);
    half.setTargets (chorValues (0.5f, 0.0f));
    for (int i = 0; i < 9600; ++i)
    {
        float l = 0.0f, r = 0.0f;
        half.process (l, r);
    }
    left.clear();
    for (int i = 0; i < 1000; ++i)
    {
        float l = i == 0 ? 1.0f : 0.0f, r = l;
        half.process (l, r);
        left.push_back (l);
    }
    REQUIRE (std::abs (strongest (left, 630, 900).first - 671) <= 4);
}

// ---- RISE (SPEC.md, « Lot 3 », 10.F)
// Le decaleur relit le son par deux tetes distantes d'une demi-fenetre (20 ms). Les tests jouent des
// sinusoides dont la fenetre de 40 ms tient un nombre entier de periodes (multiples de 25 Hz) : les
// deux tetes y sont en phase, et la hauteur decalee se mesure sur une seule frequence.

namespace
{
    /** Une salve de sinusoide a `hz`, de `length` echantillons, dans le delay ; rend la sortie. */
    std::vector<float> burstThroughDelay (const ParamValues& values, double hz, int length, int samples)
    {
        Tail t (values);
        for (int i = 0; i < samples; ++i)
        {
            float l = i < length ? (float) (0.5 * std::sin (twoPi * hz * i / rate)) : 0.0f, r = l;
            t.fx.process (l, r);
            t.left.push_back (l);
        }
        return t.left;
    }

    /** Niveau, en dB, de la composante a `hz` entre deux instants. */
    double toneDb (const std::vector<float>& x, int from, int to, double hz)
    {
        double c = 0.0, s = 0.0;
        for (int i = from; i < to; ++i)
        {
            c += x[(std::size_t) i] * std::cos (twoPi * hz * i / rate);
            s += x[(std::size_t) i] * std::sin (twoPi * hz * i / rate);
        }
        const double n = 0.5 * (to - from);
        return 10.0 * std::log10 ((c * c + s * s) / (n * n) + 1.0e-30);
    }

    ParamValues delayWithRise (float rise)
    {
        ParamValues v {};
        v[param::dly] = 1.0f;
        v[param::rise] = rise;
        return v;
    }
}

TEST_CASE ("RISE : second de DLY, bipolaire, 12 demi-tons de chaque cote, valeur ecrite en demi-tons", "[fx][rise]")
{
    REQUIRE (param::principal (param::rise) == param::dly);
    REQUIRE (param::second[param::rise]);
    REQUIRE (param::bipolar[param::rise]);
    REQUIRE (param::stage[param::rise] == param::Stage::tail);
    REQUIRE (param::value (param::rise, param::neutral (param::rise)) == 0.0f);
    REQUIRE (param::riseSteps (1.0f) == 12);
    REQUIRE (param::riseSteps (-1.0f) == -12);
    REQUIRE (param::riseSteps (0.03f) == 0);
    char text[8];
    REQUIRE (param::valueText (param::rise, 7.0f / 12.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "+7");
    REQUIRE (param::valueText (param::rise, -1.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "-12");
    REQUIRE (param::valueText (param::rise, 0.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "0");
}

TEST_CASE ("RISE sans DLY ni FRZ : la boucle sort intacte", "[fx][rise]")
{
    Tail t (only (param::rise, 1.0f));
    for (int i = 0; i < 2 * echo; ++i)
    {
        const auto x = (float) (0.5 * std::sin (twoPi * 220.0 * i / rate));
        float l = x, r = x;
        t.fx.process (l, r);
        REQUIRE (l == x);
    }
}

TEST_CASE ("RISE a + 12 : le premier echo a la hauteur de la boucle, le deuxieme une octave au-dessus, sur son temps", "[fx][rise]")
{
    constexpr int length = 6000;
    const auto out = burstThroughDelay (delayWithRise (1.0f), 450.0, length, 3 * echo);
    // Premier echo : il sort de la ligne avant la reinjection, a 450 Hz.
    REQUIRE (toneDb (out, echo, echo + length, 450.0) > -8.0); // 0,5 : - 6 dB
    REQUIRE (toneDb (out, echo, echo + length, 900.0) < -40.0);
    // Deuxieme echo : un tour de reinjection, 900 Hz ; presque rien ne reste a 450 Hz.
    const double high = toneDb (out, 2 * echo, 2 * echo + length, 900.0);
    REQUIRE (high > -16.0); // feedback 50 % : - 12 dB, un peu adouci
    REQUIRE (toneDb (out, 2 * echo, 2 * echo + length, 450.0) < high - 20.0);
    // Il tombe sur son temps : la demi-fenetre du decaleur est rattrapee.
    REQUIRE (toneDb (out, 2 * echo - 4000, 2 * echo - 1500, 900.0) < high - 30.0);
    REQUIRE (toneDb (out, 2 * echo + length + 1500, 2 * echo + length + 4000, 900.0) < high - 30.0);
}

TEST_CASE ("RISE a - 12 : le deuxieme echo une octave en dessous ; au centre, il reste a la hauteur de la boucle", "[fx][rise]")
{
    constexpr int length = 6000;
    const auto low = burstThroughDelay (delayWithRise (-1.0f), 450.0, length, 3 * echo);
    const double down = toneDb (low, 2 * echo, 2 * echo + length, 225.0);
    REQUIRE (down > -16.0);
    REQUIRE (toneDb (low, 2 * echo, 2 * echo + length, 450.0) < down - 20.0);

    const auto flat = burstThroughDelay (delayWithRise (0.0f), 450.0, length, 3 * echo);
    const auto plain = burstThroughDelay (only (param::dly, 1.0f), 450.0, length, 3 * echo);
    REQUIRE (flat == plain); // au centre, hors circuit : le delay d'avant, echantillon par echantillon
}

TEST_CASE ("RISE a + 7 : une quinte par tour", "[fx][rise]")
{
    constexpr int length = 6000;
    const auto out = burstThroughDelay (delayWithRise (7.0f / 12.0f), 450.0, length, 3 * echo);
    const double fifth = 450.0 * std::pow (2.0, 7.0 / 12.0); // 674,2 Hz
    const double level = toneDb (out, 2 * echo, 2 * echo + length, fifth);
    REQUIRE (level > -16.0);
    REQUIRE (toneDb (out, 2 * echo, 2 * echo + length, 450.0) < level - 20.0);
}

TEST_CASE ("RISE sous FRZ : le fragment gele monte tour apres tour, sans s'emballer", "[fx][rise]")
{
    ParamValues v {};
    Tail t (v);
    for (int i = 0; i < 2 * echo; ++i) // la boucle joue : 250 Hz
    {
        float l = (float) (0.5 * std::sin (twoPi * 250.0 * i / rate)), r = l;
        t.fx.process (l, r);
    }
    v[param::frz] = 1.0f;
    v[param::rise] = 1.0f;
    t.fx.setTargets (v);
    t.left.clear();
    t.run (6 * echo, 0.0f);
    // Trois tours apres le gel : 250 Hz est monte de 3 octaves, a 2 000 Hz.
    REQUIRE (toneDb (t.left, 4 * echo, 5 * echo, 2000.0) > toneDb (t.left, 4 * echo, 5 * echo, 250.0) + 20.0);
    REQUIRE (t.peak (0, 6 * echo) <= 1.0f);
}

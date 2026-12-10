#include "engine/LoopFx.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <random>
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
    const misstrack::param::Order legacy { param::lofi, param::filt, param::kill, param::gate, param::duck, param::drop, param::comb };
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
    const misstrack::param::Order lofiFirst { param::lofi, param::filt, param::kill, param::gate, param::duck, param::drop, param::comb };
    const misstrack::param::Order filterFirst { param::filt, param::kill, param::lofi, param::gate, param::duck, param::drop, param::comb };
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

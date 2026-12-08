#include "engine/LoopFx.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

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

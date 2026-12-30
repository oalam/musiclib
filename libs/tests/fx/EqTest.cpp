#include "fx/Eq.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

namespace
{
    constexpr double rate = 48000.0;
    constexpr double twoPi = 6.283185307179586;

    // Niveau efficace d'un sinus apres l'effet, en dB par rapport a l'entree.
    double measured (const fx::Eq::Settings& s, double hz)
    {
        fx::Eq eq;
        eq.prepare (rate);
        double in = 0.0, out = 0.0;
        for (int n = 0; n < 48000; ++n)
        {
            if (n % 16 == 0)
                eq.update (s);
            const float x = 0.25f * (float) std::sin (twoPi * hz * n / rate);
            float l = x, r = x;
            eq.process (l, r);
            if (n >= 24000)
            {
                in += (double) x * x;
                out += (double) l * l;
            }
        }
        return 10.0 * std::log10 (out / in);
    }
}

TEST_CASE ("EQ : a 0 le signal sort intact", "[fx][eq]")
{
    fx::Eq eq;
    eq.prepare (rate);
    fx::Eq::Settings s;
    s.lowDb = 12.0f;
    s.gainDb = 6.0f;
    eq.update (s);
    CHECK_FALSE (eq.on());
    float l = 0.3f, r = -0.2f;
    eq.process (l, r);
    CHECK (l == 0.3f);
    CHECK (r == -0.2f);
}

TEST_CASE ("EQ : chaque bande agit a sa place, la case dose la courbe", "[fx][eq]")
{
    fx::Eq::Settings s;
    s.amount = 1.0f;
    s.lowDb = 9.0f;
    CHECK (std::abs (measured (s, 40.0) - 9.0) < 0.5);
    CHECK (std::abs (measured (s, 5000.0)) < 0.3);
    s.amount = 0.5f; // la moitie des dB
    CHECK (std::abs (measured (s, 40.0) - 4.5) < 0.4);

    fx::Eq::Settings mid;
    mid.amount = 1.0f;
    mid.midDb = -12.0f;
    mid.midQ = 2.0f;
    CHECK (std::abs (measured (mid, 1000.0) + 12.0) < 0.3);
    CHECK (std::abs (measured (mid, 100.0)) < 0.5);
    CHECK (std::abs (measured (mid, 10000.0)) < 0.5);

    fx::Eq::Settings high;
    high.amount = 1.0f;
    high.highDb = 6.0f;
    CHECK (std::abs (measured (high, 15000.0) - 6.0) < 0.5);
    CHECK (std::abs (measured (high, 200.0)) < 0.3);

    fx::Eq::Settings trim;
    trim.amount = 1.0f;
    trim.gainDb = -6.0f;
    CHECK (std::abs (measured (trim, 440.0) + 6.0) < 0.05);
}

TEST_CASE ("EQ : la courbe calculee est celle qui est jouee", "[fx][eq]")
{
    fx::Eq::Settings s;
    s.amount = 0.8f;
    s.lowDb = 6.0f;
    s.midDb = -5.0f;
    s.midHz = 700.0f;
    s.highDb = 8.0f;
    s.gainDb = -3.0f;
    for (const double hz : { 60.0, 300.0, 700.0, 2500.0, 9000.0 })
        CHECK (std::abs (measured (s, hz) - fx::Eq::responseDb (s, hz, rate)) < 0.1);
}

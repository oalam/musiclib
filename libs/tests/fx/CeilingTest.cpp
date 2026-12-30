#include "fx/Ceiling.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    constexpr double rate = 48000.0;
    constexpr double twoPi = 6.283185307179586;

    std::vector<float> through (const std::vector<float>& in, float ceiling)
    {
        fx::Ceiling limiter;
        limiter.prepare (rate);
        std::vector<float> out;
        for (const float x : in)
        {
            float l = x, r = x;
            limiter.process (l, r, ceiling);
            out.push_back (l);
        }
        return out;
    }
}

TEST_CASE ("Plafond : sous le plafond, le son sort tel quel, retarde", "[fx][ceiling]")
{
    std::vector<float> in;
    for (int n = 0; n < 9600; ++n)
        in.push_back (0.4f * (float) std::sin (twoPi * 997.0 * n / rate));
    const auto out = through (in, 0.5f);
    const auto late = (std::size_t) fx::Ceiling::latency();
    CHECK (late == 54);
    for (std::size_t n = late; n < out.size(); ++n)
        REQUIRE (out[n] == in[n - late]);
}

TEST_CASE ("Plafond : la crete vraie reste sous le plafond", "[fx][ceiling]")
{
    // Un sinus a fs / 4 cale a 45 degres : ses echantillons valent 0,707 de sa crete.
    // Les echantillons (0,566) passent le plafond de peu, la crete vraie (0,8) de 4 dB.
    std::vector<float> in;
    for (int n = 0; n < 24000; ++n)
        in.push_back (0.8f * (float) std::sin (twoPi * 0.25 * n + twoPi / 8.0));
    CHECK (std::abs (fx::Ceiling::truePeak (in.data(), (int) in.size()) - 0.8f) < 0.01f);
    const auto out = through (in, 0.5f);
    const float peak = fx::Ceiling::truePeak (out.data() + 4800, (int) out.size() - 4800);
    CHECK (peak < 0.5f * 1.02f);
    CHECK (peak > 0.5f * 0.9f);
}

TEST_CASE ("Plafond : une attaque brusque ne passe pas, le gain descend avant elle", "[fx][ceiling]")
{
    std::vector<float> in (4800, 0.0f);
    for (int n = 0; n < 9600; ++n)
        in.push_back (0.9f * (float) std::sin (twoPi * 220.0 * n / rate + 1.0));
    const auto out = through (in, 0.5f);
    CHECK (fx::Ceiling::truePeak (out.data(), (int) out.size()) < 0.5f * 1.02f);
    // Pas de saut : l'ecart entre deux echantillons de sortie reste celui d'un sinus plafonne.
    float jump = 0.0f;
    for (std::size_t n = 4800 + 60; n < out.size(); ++n)
        jump = std::max (jump, std::abs (out[n] - out[n - 1]));
    CHECK (jump < 0.5f * (float) (twoPi * 220.0 / rate) * 1.5f);
}

TEST_CASE ("Plafond : le gain ne fait que baisser, puis remonte lentement", "[fx][ceiling]")
{
    fx::Ceiling limiter;
    limiter.prepare (rate);
    for (int n = 0; n < 4800; ++n)
    {
        float l = 1.0f * (float) std::sin (twoPi * 220.0 * n / rate), r = l;
        limiter.process (l, r, 0.5f);
    }
    const float low = limiter.gain();
    CHECK (std::abs (low - 0.5f) < 0.02f);
    for (int n = 0; n < 48000; ++n) // une seconde de son faible
    {
        float l = 0.01f, r = 0.01f;
        limiter.process (l, r, 0.5f);
        REQUIRE (limiter.gain() <= 1.0f);
    }
    CHECK (std::abs (limiter.gain() - (low + 0.1f)) < 0.01f); // 1 / 10 s : + 0,1 en une seconde
}

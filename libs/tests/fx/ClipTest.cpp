#include "fx/Clip.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    constexpr double rate = 48000.0;
    constexpr double twoPi = 6.283185307179586;

    struct Set
    {
        float amount = 0.5f, knee = 0.0f;
        int shape = fx::clip::hard;
        float asym = 0.0f, mix = 1.0f, gain = 0.0f;
    };

    // Un sinus dans l'effet, reglages lus tous les 16 echantillons ; rend le canal gauche.
    std::vector<float> run (const Set& s, double hz, float level, int frames)
    {
        fx::Clip clip;
        clip.prepare (rate);
        std::vector<float> out;
        for (int n = 0; n < frames; ++n)
        {
            if (n % 16 == 0)
                clip.update (s.amount, s.knee, s.shape, s.asym, s.mix, s.gain);
            float l = level * (float) std::sin (twoPi * hz * n / rate), r = l;
            clip.process (l, r);
            out.push_back (l);
        }
        return out;
    }

    float highest (const std::vector<float>& x) { return *std::max_element (x.begin() + 2400, x.end()); }
    float lowest (const std::vector<float>& x) { return *std::min_element (x.begin() + 2400, x.end()); }
}

TEST_CASE ("CLIP : a 0 le signal sort intact", "[fx][clip]")
{
    const auto out = run ({ .amount = 0.0f }, 220.0, 0.8f, 4800);
    for (std::size_t n = 0; n < out.size(); ++n)
        REQUIRE (out[n] == 0.8f * (float) std::sin (twoPi * 220.0 * (double) n / rate));
}

TEST_CASE ("CLIP : le seuil suit la case, en parts egales de dB", "[fx][clip]")
{
    CHECK (fx::clip::threshold (0.0f) == 1.0f);
    CHECK (std::abs (20.0f * std::log10 (fx::clip::threshold (0.5f)) + 12.0f) < 0.01f);
    CHECK (std::abs (20.0f * std::log10 (fx::clip::threshold (1.0f)) + 24.0f) < 0.01f);
    // Sinus a -2 dBFS, seuil a -12 dBFS : la crete sort au seuil, a 1 dB pres (ondulation de la descente x4).
    const float threshold = fx::clip::threshold (0.5f);
    const auto out = run ({}, 110.0, 0.8f, 9600);
    CHECK (highest (out) > threshold * 0.95f);
    CHECK (highest (out) < threshold * 1.12f);
    CHECK (lowest (out) < -threshold * 0.95f);
}

TEST_CASE ("CLIP : sous le seuil, le son n'est que retarde", "[fx][clip]")
{
    const auto out = run ({ .amount = 0.25f }, 220.0, 0.1f, 9600); // seuil a -6 dBFS, sinus a -20
    const int late = fx::Clip::latency();
    for (std::size_t n = 4800; n < out.size(); ++n)
        REQUIRE (std::abs (out[n] - 0.1f * (float) std::sin (twoPi * 220.0 * (double) ((int) n - late) / rate)) < 2.0e-4f);
}

TEST_CASE ("CLIP : la courbe ne passe jamais le seuil, et le coude arrondit", "[fx][clip]")
{
    for (int shape = 0; shape < fx::clip::shapes; ++shape)
        for (const float knee : { 0.0f, 0.3f, 1.0f })
        {
            float before = 0.0f;
            for (float u = 0.0f; u < 6.0f; u += 0.01f)
            {
                const float y = fx::clip::curve (u, knee, shape);
                REQUIRE (y <= 1.0f);
                REQUIRE (y >= before - 1.0e-6f); // croissante
                REQUIRE (y <= u + 1.0e-6f);
                before = y;
            }
            CHECK (fx::clip::curve (0.5f * (1.0f - knee), knee, shape) == 0.5f * (1.0f - knee)); // sous le coude : intact
        }
    // Coude a 0 : les trois formes sont le meme ecretage dur.
    CHECK (fx::clip::curve (1.2f, 0.0f, fx::clip::tangent) == 1.0f);
    // Coude ouvert : HARD rejoint le seuil avant SOFT, TANH ne le touche pas.
    CHECK (fx::clip::curve (1.2f, 0.5f, fx::clip::hard) > fx::clip::curve (1.2f, 0.5f, fx::clip::soft));
    CHECK (fx::clip::curve (1.25f, 0.5f, fx::clip::hard) == 1.0f);
    CHECK (fx::clip::curve (1.25f, 0.5f, fx::clip::soft) < 1.0f);
    CHECK (fx::clip::curve (1.5f, 0.5f, fx::clip::tangent) < 1.0f);
}

TEST_CASE ("CLIP : ASYM abaisse un seul des deux seuils", "[fx][clip]")
{
    const float threshold = fx::clip::threshold (0.5f);
    const auto down = run ({ .asym = 1.0f }, 110.0, 0.8f, 9600);
    CHECK (highest (down) > threshold * 0.95f);
    CHECK (lowest (down) > -threshold * 0.3f); // 12 dB plus bas : 0,25 du seuil
    const auto up = run ({ .asym = -1.0f }, 110.0, 0.8f, 9600);
    CHECK (highest (up) < threshold * 0.3f);
    CHECK (lowest (up) < -threshold * 0.95f);
}

TEST_CASE ("CLIP : MIX a 0 rend le son direct retarde, GAIN remonte la sortie", "[fx][clip]")
{
    const auto dry = run ({ .mix = 0.0f }, 220.0, 0.8f, 9600);
    CHECK (highest (dry) > 0.79f);
    const auto plain = run ({}, 110.0, 0.8f, 9600);
    const auto louder = run ({ .gain = 0.5f }, 110.0, 0.8f, 9600); // + 12 dB
    CHECK (std::abs (highest (louder) / highest (plain) - 3.981f) < 0.05f);
}

#include "fx/Lfo.h"

#include <catch2/catch_test_macros.hpp>

// La forme du LFO de case, venue du moteur de miss-track (slice 7.E de
// miss-tables). Ses valeurs point par point sont tenues par ScenesTest de
// miss-track, qui la lit par param::lfoShape. Ici : ce que libs promet.

TEST_CASE ("fx : les periodes du LFO de case vont de 8 mesures a une double croche", "[fx][lfo]")
{
    REQUIRE (fx::lfo::ticks.front() == 8 * 96);
    REQUIRE (fx::lfo::ticks.back() == 6);
    for (std::size_t i = 1; i < fx::lfo::ticks.size(); ++i)
        REQUIRE (fx::lfo::ticks[i] * 2 == fx::lfo::ticks[i - 1]);
}

TEST_CASE ("fx : les quatre formes du LFO de case restent entre -1 et 1", "[fx][lfo]")
{
    for (int wave = 0; wave < fx::lfo::waves; ++wave)
        for (int period : fx::lfo::ticks)
            for (double tick = 0.0; tick < 2000.0; tick += 0.37)
            {
                const float v = fx::lfo::shape (wave, tick, period);
                REQUIRE (v >= -1.0f);
                REQUIRE (v <= 1.0f);
            }
}

TEST_CASE ("fx : TRI part du centre, SQR tient une demi-periode de chaque cote, RND tient sa periode", "[fx][lfo]")
{
    REQUIRE (fx::lfo::shape (fx::lfo::tri, 0.0, 96) == 0.0f);
    REQUIRE (fx::lfo::shape (fx::lfo::tri, 24.0, 96) == 1.0f);
    REQUIRE (fx::lfo::shape (fx::lfo::tri, 72.0, 96) == -1.0f);
    REQUIRE (fx::lfo::shape (fx::lfo::sqr, 10.0, 96) == 1.0f);
    REQUIRE (fx::lfo::shape (fx::lfo::sqr, 60.0, 96) == -1.0f);
    REQUIRE (fx::lfo::shape (fx::lfo::rnd, 96.0, 96) == fx::lfo::shape (fx::lfo::rnd, 96.0 + 95.0, 96));
    REQUIRE (fx::lfo::shape (fx::lfo::saw, 0.0, 96) == 1.0f);
    REQUIRE (fx::lfo::shape (fx::lfo::saw, 48.0, 96) == 0.0f);
}

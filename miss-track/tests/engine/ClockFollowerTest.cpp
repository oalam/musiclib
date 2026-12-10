#include "engine/ClockFollower.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using misstrack::ClockFollower;

namespace
{
    constexpr double rate = 48000.0;
    constexpr double tick160 = 750.0; // 48000 * 60 / (160 * 24)

    double feed (ClockFollower& clock, double from, int ticks, double period)
    {
        for (int i = 0; i < ticks; ++i)
            clock.tick (from + i * period);
        return from + ticks * period;
    }
}

TEST_CASE ("tempo lu sur les tics", "[clock]")
{
    ClockFollower clock;
    clock.prepare (rate);
    REQUIRE_FALSE (clock.hasTempo());
    REQUIRE (clock.bpm() == 0.0);

    clock.start();
    feed (clock, 1000.0, 48, tick160);
    REQUIRE (clock.hasTempo());
    REQUIRE (clock.samplesPerTick() == Approx (750.0).epsilon (1e-12));
    REQUIRE (clock.bpm() == Approx (160.0).epsilon (1e-12));
}

TEST_CASE ("barres de mesure comptees depuis le Start", "[clock]")
{
    ClockFollower clock;
    clock.prepare (rate);
    REQUIRE (clock.lastBar() == -1);

    clock.start();
    clock.tick (1000.0); // position 0 : premiere barre
    REQUIRE (clock.position() == 0);
    REQUIRE (clock.onBar());
    REQUIRE (clock.countedFromStart());

    feed (clock, 1000.0 + tick160, 200, tick160); // position 200
    REQUIRE (clock.position() == 200);
    REQUIRE (clock.lastBar() == 192);
    REQUIRE_FALSE (clock.onBar());
    REQUIRE (clock.timeOf (192) == Approx (1000.0 + 192 * tick160).margin (1e-6));
    REQUIRE (clock.timeOf (96) == Approx (1000.0 + 96 * tick160).margin (1e-6));
}

TEST_CASE ("la gigue des tics ne fausse pas le tempo affiche", "[clock]")
{
    ClockFollower clock;
    clock.prepare (rate);
    clock.start();
    unsigned seed = 12345;
    for (int i = 0; i < 384; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        const double jitter = ((double) (seed >> 8) / (double) (1u << 24) - 0.5) * 96.0; // +- 1 ms
        clock.tick (5000.0 + i * tick160 + jitter);
    }
    REQUIRE (clock.bpm() == Approx (160.0).margin (0.1));
    // 2 mesures : 144 000 echantillons, a moins d'une milliseconde pres
    REQUIRE (192 * clock.samplesPerTick() == Approx (144000.0).margin (48.0));
}

TEST_CASE ("changement de tempo suivi en moins d'une mesure", "[clock]")
{
    ClockFollower clock;
    clock.prepare (rate);
    clock.start();
    const double tick142 = rate * 60.0 / (142.0 * 24.0);
    const double t = feed (clock, 0.0, 384, tick160);
    feed (clock, t - tick160 + tick142, 96, tick142);
    REQUIRE (clock.bpm() == Approx (142.0).margin (0.1));
    REQUIRE (clock.position() == 384 + 96 - 1);
}

TEST_CASE ("Stop puis Continue gardent la position, Start la remet a zero", "[clock]")
{
    ClockFollower clock;
    clock.prepare (rate);
    clock.start();
    double t = feed (clock, 0.0, 100, tick160);
    clock.stop();
    REQUIRE_FALSE (clock.running());
    t = feed (clock, t, 10, tick160); // tics recus a l'arret : pas comptes
    REQUIRE (clock.position() == 99);

    clock.resume();
    t = feed (clock, t + 5000.0, 4, tick160);
    REQUIRE (clock.running());
    REQUIRE (clock.position() == 103);

    clock.start();
    feed (clock, t + 5000.0, 2, tick160);
    REQUIRE (clock.position() == 1);
}

TEST_CASE ("sans Start vu, les tics comptent quand meme", "[clock]")
{
    ClockFollower clock;
    clock.prepare (rate);
    feed (clock, 0.0, 10, tick160);
    REQUIRE (clock.running());
    REQUIRE (clock.position() == 9);
    REQUIRE_FALSE (clock.countedFromStart());
}

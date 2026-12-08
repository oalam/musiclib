#include "engine/SlicePlayer.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <cstdlib>

using mrtrackz::ClockFollower;
using mrtrackz::SlicePlayer;

namespace
{
    constexpr double rate = 48000.0;
    constexpr int length = 144000; // 2 mesures capturees a 160 BPM
    constexpr int slice = 4500;    // une double croche a 160 BPM

    /** Clock simulee a periode reglable et lecteur d'une boucle de 2 mesures
        dont l'echantillon 0 tombe a l'instant 0, sur le tic 96 : la clock tourne
        depuis une mesure, comme a toute capture. */
    struct Rig
    {
        ClockFollower clock;
        SlicePlayer player;
        std::int64_t now = 0;
        double nextTick = 0.0;
        double period = 750.0; // echantillons par tic
        std::array<SlicePlayer::Tap, 2> taps {};
        int count = 0;

        explicit Rig (double periodSamples) : period (periodSamples)
        {
            clock.prepare (rate);
            clock.start();
            nextTick = -96.0 * period;
            player.prepare (rate);
            feed();
            player.begin (length, 2, 0, 96, clock);
        }

        void feed()
        {
            while (nextTick <= (double) now)
            {
                clock.tick (nextTick);
                nextTick += period;
            }
        }

        void step()
        {
            feed();
            count = player.next (now, clock, taps);
            ++now;
        }

        void runTo (std::int64_t t)
        {
            while (now < t)
                step();
        }

        /** Instant du debut de la tranche `k`, arrondi comme dans le lecteur. */
        std::int64_t boundary (int k) const { return (std::int64_t) std::llround (6.0 * k * period); }
    };

    double periodAt (double bpm) { return rate * 60.0 / (24.0 * bpm); }
}

TEST_CASE ("tempo de la capture : une prise, gain 1, lecture continue sur 3 tours", "[slice]")
{
    Rig rig (750.0);
    for (std::int64_t i = 0; i < 3 * length; ++i)
    {
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (rig.taps[0].pos == (int) (i % length));
    }
}

TEST_CASE ("tempo plus rapide : chaque tranche sort a plein gain sur son tic, apres un fondu", "[slice]")
{
    Rig rig (periodAt (170.0));
    for (int k = 1; k <= 3 * 32; ++k) // 3 tours de boucle
    {
        rig.runTo (rig.boundary (k) - 40); // dans le fondu d'entree
        rig.step();
        REQUIRE (rig.count == 2);
        REQUIRE (std::abs (rig.taps[0].gain + rig.taps[1].gain - 1.0f) < 1.0e-3f);

        rig.runTo (rig.boundary (k));
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (std::abs (rig.taps[0].pos - (k % 32) * slice) <= 1);
    }
}

TEST_CASE ("tempo plus lent, fin a l'envers : la lecture rebrousse chemin dans le trou", "[slice]")
{
    Rig rig (periodAt (142.0));
    const std::int64_t end = rig.boundary (4) + slice;
    rig.runTo (end + 20);
    rig.step();
    const auto first = rig.taps[0];
    rig.runTo (end + 120);
    rig.step();
    REQUIRE (rig.count == 1);
    REQUIRE (rig.taps[0].pos == first.pos - 100);
    REQUIRE (rig.taps[0].pos < 5 * slice); // reste dans la tranche jouee
    REQUIRE (rig.taps[0].gain < first.gain);

    for (int k = 5; k <= 3 * 32; ++k) // et chaque tranche repart a plein gain sur son tic, 3 tours
    {
        rig.runTo (rig.boundary (k));
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (std::abs (rig.taps[0].pos - (k % 32) * slice) <= 1);
    }
}

TEST_CASE ("saut de 160 a 142 BPM : les tranches repartent sur leur tic en moins d'une mesure", "[slice]")
{
    Rig rig (750.0);
    rig.runTo (96 * 750); // une mesure a 160
    rig.period = periodAt (142.0);
    const double origin = rig.nextTick - 96 * rig.period; // instant qu'aurait le tic 0 a 142 BPM
    for (int k = 32; k <= 64; ++k) // la mesure qui suit celle du saut, et la suivante
    {
        const auto t = (std::int64_t) std::llround (origin + 6.0 * k * rig.period);
        rig.runTo (t + 100);
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (std::abs (rig.taps[0].pos - ((k % 32) * slice + 100)) <= 48); // a moins de 1 ms
    }
}

TEST_CASE ("clock arretee : les tranches continuent au dernier tempo, un Start repart du debut", "[slice]")
{
    Rig rig (periodAt (170.0));
    rig.runTo (rig.boundary (40) + 100);
    rig.clock.stop();
    rig.nextTick = 1.0e15; // plus de tics
    for (int k = 41; k <= 80; ++k)
    {
        rig.runTo (rig.boundary (k) + 50);
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (std::abs (rig.taps[0].pos - ((k % 32) * slice + 50)) <= 48);
    }

    rig.clock.start();
    rig.player.resync (rig.clock, true);
    rig.nextTick = (double) rig.now;
    rig.step();
    const std::int64_t started = rig.now;
    rig.runTo (started + 200);
    rig.step();
    REQUIRE (rig.count == 1);
    REQUIRE (std::abs (rig.taps[0].pos - 200) <= 48);
}

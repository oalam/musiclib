#include "engine/AudioClock.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <vector>

using Catch::Approx;
using misstrack::AudioClock;

namespace
{
    constexpr int block = 256;
    constexpr double pi = 3.14159265358979323846;

    /** Morceau simule : un kick a chaque temps, un charley entre deux temps, et
        un coup de bruit plus fort sur le premier temps de chaque mesure. Le
        premier temps de la premiere mesure tombe a `offset` echantillons. */
    struct Track
    {
        double rate = 48000.0;
        double bpm = 160.0;
        double offset = 0.0;
        bool accent = true;
        std::uint32_t seed = 12345;

        double beat() const { return rate * 60.0 / bpm; }

        float noise()
        {
            seed = seed * 1664525u + 1013904223u;
            return (float) ((seed >> 8) & 0xffff) / 32768.0f - 1.0f;
        }

        float sample (std::int64_t i)
        {
            const double t = ((double) i - offset) / beat(); // en temps
            if (t < 0.0)
                return 0.0f;
            const double inBeat = (t - std::floor (t)) * beat() / rate; // secondes depuis le kick
            float out = 0.8f * (float) (std::sin (2.0 * pi * 60.0 * inBeat) * std::exp (-inBeat / 0.06));
            const double half = t + 0.5;
            const double inHalf = (half - std::floor (half)) * beat() / rate;
            out += 0.15f * noise() * (float) std::exp (-inHalf / 0.01);
            if (accent && (std::int64_t) std::floor (t) % 4 == 0)
                out += 0.4f * noise() * (float) std::exp (-inBeat / 0.08);
            return out;
        }
    };

    struct Rig
    {
        AudioClock clock;
        std::int64_t n = 0;
        int starts = 0;
        std::vector<double> ticks; // depuis la derniere accroche

        explicit Rig (double rate = 48000.0) { clock.prepare (rate); }

        template <typename Source>
        void run (double seconds, double rate, Source&& source)
        {
            float buffer[block];
            for (auto left = (std::int64_t) (seconds * rate); left > 0; left -= block)
            {
                for (int i = 0; i < block; ++i)
                    buffer[i] = source (n + i);
                clock.process (buffer, buffer, block, n);
                n += block;
                if (clock.takeStart())
                {
                    ++starts;
                    ticks.clear();
                }
                double at = 0.0;
                while (clock.nextTick ((double) n, at))
                    ticks.push_back (at);
            }
        }
    };

    /** Ecart, en millisecondes, entre l'instant `time` et le temps le plus proche du morceau. */
    double offBeatMs (const Track& track, double time)
    {
        const double turns = (time - track.offset) / track.beat();
        return (turns - std::round (turns)) * track.beat() / track.rate * 1000.0;
    }
}

TEST_CASE ("clock audio : le tempo d'un morceau a 160 BPM est trouve en moins de 6 s", "[audioclock]")
{
    Track track;
    track.offset = 1234.0;
    Rig rig;
    rig.run (6.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.clock.locked());
    REQUIRE (rig.starts == 1);
    REQUIRE (rig.clock.bpm() == Approx (160.0).margin (0.1));

    rig.run (20.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.starts == 1); // la grille ne repart pas sur un morceau qui continue
    REQUIRE (rig.clock.bpm() == Approx (160.0).margin (0.05));
}

TEST_CASE ("clock audio : les tics tombent sur les kicks, 24 par temps", "[audioclock]")
{
    Track track;
    track.offset = 5000.0;
    Rig rig;
    rig.run (30.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.clock.locked());
    REQUIRE (rig.ticks.size() > 24 * 40);
    double worst = 0.0;
    for (std::size_t i = 0; i < rig.ticks.size(); i += 24)
        worst = std::max (worst, std::abs (offBeatMs (track, rig.ticks[i])));
    INFO ("pire ecart au kick : " << worst << " ms");
    REQUIRE (worst < 3.0);
    for (std::size_t i = 1; i < rig.ticks.size(); ++i)
        REQUIRE (rig.ticks[i] > rig.ticks[i - 1]);
}

TEST_CASE ("clock audio : le premier tic est le premier temps d'une mesure, date dans le passe", "[audioclock]")
{
    Track track;
    track.offset = 3 * track.beat(); // une mesure qui commence apres 3 temps de silence
    Rig rig;
    rig.run (8.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.clock.locked());
    REQUIRE (! rig.ticks.empty());
    const double beats = (rig.ticks.front() - track.offset) / track.beat();
    REQUIRE (std::abs (beats - std::round (beats)) * track.beat() / track.rate * 1000.0 < 3.0);
    REQUIRE ((std::int64_t) std::llround (beats) % 4 == 0); // le temps accentue
    REQUIRE (rig.ticks.front() < 4.0 * track.rate);         // dans le passe : de quoi capturer aussitot
}

TEST_CASE ("clock audio : ni le silence ni un bruit sans pulsation n'accrochent", "[audioclock]")
{
    Rig silent;
    silent.run (15.0, 48000.0, [] (std::int64_t) { return 0.0f; });
    REQUIRE (! silent.clock.locked());
    REQUIRE (silent.clock.bpm() == 0.0);

    Track source;
    Rig noisy;
    noisy.run (15.0, 48000.0, [&source] (std::int64_t) { return 0.3f * source.noise(); });
    REQUIRE (! noisy.clock.locked());
}

TEST_CASE ("clock audio : la grille continue seule dans un passage sans kick", "[audioclock]")
{
    Track track;
    Rig rig;
    rig.run (10.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.clock.locked());
    const auto before = rig.ticks.size();
    rig.run (12.0, track.rate, [] (std::int64_t) { return 0.0f; });
    REQUIRE (rig.clock.locked());
    REQUIRE (rig.starts == 1);
    REQUIRE (rig.ticks.size() - before == Approx (12.0 * 160.0 / 60.0 * 24.0).margin (2.0));
    REQUIRE (std::abs (offBeatMs (track, rig.ticks[rig.ticks.size() - 1 - (rig.ticks.size() - 1) % 24])) < 5.0);
}

TEST_CASE ("clock audio : un autre morceau, a un autre tempo, fait repartir la grille", "[audioclock]")
{
    Track first;
    Track second;
    second.bpm = 142.0;
    second.offset = 10.0 * first.rate + 777.0;
    Rig rig;
    rig.run (10.0, first.rate, [&first] (std::int64_t i) { return first.sample (i); });
    REQUIRE (rig.clock.bpm() == Approx (160.0).margin (0.1));
    rig.run (25.0, first.rate, [&second] (std::int64_t i) { return second.sample (i); });
    REQUIRE (rig.starts == 2);
    REQUIRE (rig.clock.bpm() == Approx (142.0).margin (0.1));
    REQUIRE (std::abs (offBeatMs (second, rig.ticks[rig.ticks.size() - 1 - (rig.ticks.size() - 1) % 24])) < 5.0);
}

TEST_CASE ("clock audio : 174 BPM en 44,1 kHz", "[audioclock]")
{
    Track track;
    track.rate = 44100.0;
    track.bpm = 174.0;
    Rig rig (track.rate);
    rig.run (12.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.clock.locked());
    REQUIRE (rig.clock.bpm() == Approx (174.0).margin (0.1));
}

TEST_CASE ("clock audio : reset oublie l'accroche", "[audioclock]")
{
    Track track;
    Rig rig;
    rig.run (8.0, track.rate, [&track] (std::int64_t i) { return track.sample (i); });
    REQUIRE (rig.clock.locked());
    REQUIRE (! rig.clock.idle());
    rig.clock.reset();
    REQUIRE (rig.clock.idle());
    REQUIRE (! rig.clock.locked());
    double at = 0.0;
    REQUIRE (! rig.clock.nextTick (1.0e12, at));
}

// miss-track-bench : cout du moteur, sans materiel audio ni JUCE.
// Fait tourner le moteur sur du bruit, a 48 kHz et 160 BPM, dans quatre
// situations, et mesure le temps de calcul de chaque bloc. Sert a juger si
// une machine (le Pi) tiendrait le moteur a la place d'une Daisy.
//
//   miss-track-bench [secondes par situation, 20 par defaut]
//
// Lecture : « charge » = temps de calcul / duree du bloc. Le bloc le plus
// lent compte plus que la moyenne : au-dela de 100 %, le son decroche.

#include "engine/Engine.h"
#include "engine/Messages.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
    using misstrack::Engine;
    namespace cc = misstrack::cc;
    namespace param = misstrack::param;

    constexpr double rate = 48000.0;
    constexpr double tick160 = 750.0; // echantillons par tic a 160 BPM

    struct Rig
    {
        Engine engine;
        std::int64_t n = 0;
        double nextTick = 0.0;
        double period = tick160;
        std::uint32_t seed = 12345;
        std::vector<double> micros; // temps de calcul de chaque bloc mesure

        Rig()
        {
            engine.prepare (rate);
            engine.clockStart();
        }

        float noise() noexcept
        {
            seed = seed * 1664525u + 1013904223u;
            return (float) (std::int32_t) seed * (0.25f / 2147483648.0f);
        }

        void run (double seconds, int block, bool measure)
        {
            std::vector<float> inL ((std::size_t) block), inR ((std::size_t) block);
            std::vector<float> outL ((std::size_t) block), outR ((std::size_t) block);
            for (auto left = (std::int64_t) (seconds * rate); left > 0; left -= block)
            {
                for (int i = 0; i < block; ++i)
                {
                    inL[(std::size_t) i] = noise();
                    inR[(std::size_t) i] = noise();
                }
                const auto t0 = std::chrono::steady_clock::now();
                while (nextTick <= (double) n) // comme l'hote : tics passes, puis le bloc
                {
                    engine.clockTick (nextTick);
                    nextTick += period;
                }
                engine.process (inL.data(), inR.data(), outL.data(), outR.data(), block);
                const auto t1 = std::chrono::steady_clock::now();
                if (measure)
                    micros.push_back (std::chrono::duration<double, std::micro> (t1 - t0).count());
                n += block;
            }
        }

        void turn (int controller, int steps)
        {
            while (steps != 0)
            {
                const int s = std::clamp (steps, -63, 63);
                engine.control (controller, cc::relativeCenter + s);
                steps -= s;
            }
        }

        void capture()
        {
            engine.control (cc::capture, 127);
            engine.control (cc::capture, 0);
        }
    };

    void report (const char* name, int block, bool loop, std::vector<double>& micros)
    {
        std::sort (micros.begin(), micros.end());
        const double blockMicros = block / rate * 1e6;
        double sum = 0.0;
        for (double m : micros)
            sum += m;
        const double mean = sum / (double) micros.size();
        const double p99 = micros[(std::size_t) ((double) micros.size() * 0.99)];
        const double worst = micros.back();
        std::printf ("%-32s %s  bloc %3d (%4.0f us) : moyenne %5.1f %%  p99 %5.1f %%  pire %6.1f %% (%.0f us)\n",
                     name, loop ? "boucle" : "direct", block, blockMicros, 100.0 * mean / blockMicros, 100.0 * p99 / blockMicros,
                     100.0 * worst / blockMicros, worst);
    }

    /** `stage` : 0 direct seul, 1 boucle en B, 2 boucle a mi-fondu et tous
        les effets, 3 idem avec la DT2 passee a 170 BPM (etirement). */
    void scenario (const char* name, int stage, int block, double seconds)
    {
        Rig rig;
        rig.run (6.5, block, false); // 4 mesures a 160 BPM = 6 s : de quoi capturer
        if (stage >= 1)
        {
            rig.capture();
            rig.turn (cc::master, stage == 1 ? Engine::faderSteps : Engine::faderSteps / 2);
        }
        if (stage >= 2)
        {
            for (int i = 0; i < param::count; ++i)
                rig.turn (cc::encoderFirst + i, i == param::spd ? 0 : 600); // SPD au centre : la boucle reste calee
        }
        if (stage >= 3)
            rig.period = tick160 * 160.0 / 170.0;
        rig.run (1.0, block, false); // regime etabli
        rig.run (seconds, block, true);
        report (name, block, rig.engine.status().loop, rig.micros);
    }
}

int main (int argc, char** argv)
{
    const double seconds = argc > 1 ? std::atof (argv[1]) : 20.0;
    if (seconds <= 0.0)
    {
        std::fprintf (stderr, "miss-track-bench : duree invalide\n");
        return 1;
    }
    std::printf ("miss-track-bench : 48 kHz, 160 BPM, %.0f s par situation, un seul coeur\n", seconds);
    for (int block : { 64, 128 })
    {
        scenario ("direct seul", 0, block, seconds);
        scenario ("boucle en B, sans effet", 1, block, seconds);
        scenario ("mi-fondu, tous les effets", 2, block, seconds);
        scenario ("mi-fondu, effets, DT2 a 170 BPM", 3, block, seconds);
    }
    return 0;
}

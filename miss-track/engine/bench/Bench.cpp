// miss-track-bench : cout du moteur, sans materiel audio ni JUCE.
// Fait tourner le moteur sur du bruit, a 48 kHz et 160 BPM, dans quatre
// situations, et mesure le temps de calcul de chaque bloc. Sert a juger si
// une machine (le Pi) tiendrait le moteur a la place d'une Daisy.
// Puis mesure chaque effet seul (SPEC.md, « Slice 10 », 10.C) : boucle en B,
// une scene qui ne porte que lui, verrouille a fond ; son cout est l'ecart
// avec la meme boucle sans effet.
//
//   miss-track-bench [secondes par situation, 20 par defaut]
//
// Lecture : « charge » = temps de calcul / duree du bloc. Le bloc le plus
// lent compte plus que la moyenne : au-dela de 100 %, le son decroche.

#include "engine/Engine.h"
#include "engine/Messages.h"
#include "engine/Project.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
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

        /** Scene 01 en A : le chargement d'un projet vide l'emplacement A (slice 13), le pire cas
            du fondu se mesure entre deux scenes. */
        void placeA() noexcept
        {
            engine.control (cc::buttonA, 127);
            engine.control (cc::master, cc::relativeCenter + 1);
            engine.control (cc::buttonA, 0);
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
            // Le pire cas du fondu : l'union de deux gabarits pleins, 16 parametres, tous les inserts
            // et la fin de chaine. SPD reste hors gabarit : la boucle reste calee.
            auto data = rig.engine.project();
            data.slots = { 0, 1 };
            data.bank[0].cases = { param::filt, param::kill, param::lofi, param::gate, param::duck, param::drop, param::comb, param::noise };
            data.bank[1].cases = { param::flng, param::chor, param::rtrg, param::scat, param::dly, param::frz, param::rev, param::gain };
            for (std::size_t side = 0; side < 2; ++side)
                for (const int c : data.bank[side].cases)
                {
                    data.bank[side].locked[(std::size_t) c] = true;
                    data.bank[side].raw[(std::size_t) c] = 800;
                }
            rig.engine.loadProject (data, 0);
            rig.placeA();
        }
        if (stage >= 3)
            rig.period = tick160 * 160.0 / 170.0;
        rig.run (1.0, block, false); // regime etabli
        rig.run (seconds, block, true);
        report (name, block, rig.engine.status().loop, rig.micros);
    }

    /** Temps moyen et pire temps d'un bloc de 64, en microsecondes, boucle en B, la scene en B ne
        portant que `index` verrouille a fond (ou rien : `param::none`). */
    std::pair<double, double> alone (int index, double seconds)
    {
        constexpr int block = 64;
        Rig rig;
        auto data = rig.engine.project();
        data.slots = { 0, 1 };
        for (auto& c : data.bank[1].cases)
            c = param::none;
        if (index != param::none)
        {
            data.bank[1].cases[0] = (std::int8_t) index;
            data.bank[1].locked[(std::size_t) index] = true;
            data.bank[1].raw[(std::size_t) index] = param::course;
        }
        rig.engine.loadProject (data, 0);
        rig.placeA();
        rig.run (6.5, block, false);
        rig.capture();
        rig.turn (cc::master, Engine::faderSteps);
        rig.run (1.0, block, false);
        rig.run (seconds, block, true);
        double sum = 0.0, worst = 0.0;
        for (const double m : rig.micros)
        {
            sum += m;
            worst = std::max (worst, m);
        }
        return { sum / (double) rig.micros.size(), worst };
    }

    void effects (double seconds)
    {
        constexpr double blockMicros = 64 / rate * 1e6;
        const auto base = alone (param::none, seconds);
        std::printf ("\nchaque effet seul, a fond, boucle en B, bloc 64 (%.0f us) ; sans effet : moyenne %.2f %%, pire %.1f %%\n",
                     blockMicros, 100.0 * base.first / blockMicros, 100.0 * base.second / blockMicros);
        for (int i = 0; i < param::count; ++i)
        {
            if (param::second[(std::size_t) i])
                continue; // un second regle son principal, il ne coute rien de plus
            const auto with = alone (i, seconds);
            std::printf ("  %-6s moyenne %5.2f %%  en plus %+6.2f %% (%+5.1f ns par echantillon)  pire bloc %5.1f %%\n",
                         param::names[(std::size_t) i], 100.0 * with.first / blockMicros,
                         100.0 * (with.first - base.first) / blockMicros, 1000.0 * (with.first - base.first) / 64.0,
                         100.0 * with.second / blockMicros);
        }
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
    effects (seconds);
    return 0;
}

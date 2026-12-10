#include "host/Mk2Hidapi.h"
#include "pi/AlsaClock.h"
#include "pi/JackHost.h"

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

// miss-track-pi : le moteur sur le Pi, sans fenetre (SPEC.md, « Slice 8 »).
// Audio par JACK, clock de la DT2 par le sequenceur ALSA, MK2 en HID. Les
// deux ecrans de la MK2 tiennent lieu de fenetre ; le terminal recoit une
// ligne d'etat toutes les 10 secondes.

namespace
{
    constexpr char dt2Hint[] = "Digitakt";
    constexpr int stepMs = 250;
    constexpr int statusEverySteps = 10 * 1000 / stepMs;

    volatile std::sig_atomic_t stopRequested = 0;

    void onSignal (int) { stopRequested = 1; }

    void usage()
    {
        std::puts ("usage: miss-track-pi [--in PREFIX] [--out PREFIX]\n"
                   "  --in   JACK ports of the DT2 main L / R, without the channel number\n"
                   "         (default: system:capture_)\n"
                   "  --out  JACK ports to play to, without the channel number\n"
                   "         (default: alsa_out:playback_)");
    }
}

int main (int argc, char** argv)
{
    misstrack::pi::JackHost::Options options;
    for (int i = 1; i < argc; ++i)
    {
        const bool hasValue = i + 1 < argc;
        if (std::strcmp (argv[i], "--in") == 0 && hasValue)
            options.inPrefix = argv[++i];
        else if (std::strcmp (argv[i], "--out") == 0 && hasValue)
            options.outPrefix = argv[++i];
        else
        {
            usage();
            return std::strcmp (argv[i], "--help") == 0 ? 0 : 2;
        }
    }

    std::signal (SIGINT, onSignal);
    std::signal (SIGTERM, onSignal);

    try
    {
        misstrack::pi::JackHost host (options);
        misstrack::pi::AlsaClock clock (host.clock(), dt2Hint);
        misstrack::host::Mk2Thread mk2 (host, misstrack::host::hidapiSource());

        std::printf ("miss-track-pi: %.0f Hz, block %d (%.1f ms)\n", host.sampleRate(), host.blockSize(),
                     1000.0 * host.blockSize() / host.sampleRate());
        std::fflush (stdout);

        for (int step = 1; stopRequested == 0 && host.alive(); ++step)
        {
            std::this_thread::sleep_for (std::chrono::milliseconds (stepMs));
            host.connectPorts(); // le pont de sortie peut arriver apres nous
            if (step % statusEverySteps != 0 && step != 4) // premiere ligne au bout d'une seconde
                continue;

            const auto status = host.status();
            std::printf ("%6.1f BPM  load %5.1f %%  xruns %d  in %s  out %s  clock %s  MK2 %s\n",
                         status.bpm, (double) host.load(), host.xruns(),
                         host.inputsConnected() ? "ok" : "--",
                         host.outputsConnected() ? "ok" : "--",
                         ! clock.connected() ? "--" : status.clockRunning ? "run" : "stop",
                         mk2.connected() ? "ok" : "--");
            std::fflush (stdout);
        }

        if (! host.alive())
        {
            std::fputs ("miss-track-pi: JACK server stopped\n", stderr);
            return 1;
        }
    }
    catch (const std::exception& e)
    {
        std::fprintf (stderr, "miss-track-pi: %s\n", e.what());
        return 1;
    }
    return 0;
}

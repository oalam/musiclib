#include "host/Mk2Thread.h"

#include "host/Events.h"

#include <chrono>
#include <cstring>
#include <span>
#include <utility>

namespace misstrack::host
{

Mk2Thread::Mk2Thread (Mk2Target& targetToUse, Mk2Source sourceToUse, Timing timingToUse)
    : target (targetToUse), source (std::move (sourceToUse)), timing (timingToUse),
      thread ([this] { run(); })
{
}

Mk2Thread::Mk2Thread (Mk2Target& targetToUse, Mk2Source sourceToUse)
    : Mk2Thread (targetToUse, std::move (sourceToUse), Timing {})
{
}

Mk2Thread::~Mk2Thread()
{
    {
        const std::lock_guard lock (stopMutex);
        stopping.store (true);
    }
    stopSignal.notify_all();
    thread.join();
}

bool Mk2Thread::waitOrStop (int ms)
{
    std::unique_lock lock (stopMutex);
    return stopSignal.wait_for (lock, std::chrono::milliseconds (ms), [this] { return stopping.load(); });
}

void Mk2Thread::push (const facade::Controls& controls) noexcept
{
    for (const auto& c : controls)
        target.pushMk2 (c.controller, c.value);
}

void Mk2Thread::run()
{
    while (! stopping.load())
    {
        try
        {
            if (source.present())
            {
                ::mk2::Device device = source.open();
                session (device);
            }
        }
        catch (const ::mk2::Error&)
        {
            // MK2 debranchee ou refusee : on la rend et on la recherche.
        }

        if (open.exchange (false))
        {
            push (translator.releaseAll());
            target.setMk2Direct (false);
        }
        if (waitOrStop (timing.scanMs))
            return;
    }
}

void Mk2Thread::session (::mk2::Device& device)
{
    ::mk2::InputDecoder decoder;
    translator = {};
    refresh (device, true); // leve si la MK2 refuse l'ecriture : elle n'est pas prise
    target.setMk2Direct (true);
    open.store (true);

    double drawnAt = nowMs();
    while (! stopping.load())
    {
        const auto report = device.read (timing.readMs);
        try
        {
            for (const auto& event : decoder.feed (report))
                push (translator.translate (event));
        }
        catch (const ::mk2::ReportError&)
        {
            // rapport tronque : ignore, le suivant redonne l'etat
        }

        const double now = nowMs();
        if (now - drawnAt >= timing.refreshMs)
        {
            drawnAt = now;
            refresh (device, false);
        }
    }

    // Arret de l'hote : tout eteindre.
    device.send (::mk2::LedState {});
    const Frame black {};
    for (int display = 0; display < ::mk2::displayCount; ++display)
        device.sendFrame (display, black);
}

void Mk2Thread::refresh (::mk2::Device& device, bool everything)
{
    const Status status = target.status();

    drawMk2 (screens[0], screens[1], status);
    for (int display = 0; display < ::mk2::displayCount; ++display)
        for (int chunk = 0; chunk < ::mk2::chunkCount; ++chunk)
        {
            const auto at = (std::size_t) (chunk * ::mk2::chunkBytes);
            const std::uint8_t* now = screens[(std::size_t) display].data() + at;
            std::uint8_t* before = sent[(std::size_t) display].data() + at;
            if (! everything && std::memcmp (now, before, (std::size_t) ::mk2::chunkBytes) == 0)
                continue;
            std::memcpy (before, now, (std::size_t) ::mk2::chunkBytes);
            device.write (::mk2::chunkReport (display, chunk, std::span (now, (std::size_t) ::mk2::chunkBytes)));
        }

    const auto leds = facade::leds (status, translator.held());
    if (everything || ! (leds == ledsSent))
    {
        ledsSent = leds;
        device.send (leds);
    }
}

} // namespace misstrack::host

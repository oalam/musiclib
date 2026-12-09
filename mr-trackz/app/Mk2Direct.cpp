#include "app/Mk2Direct.h"

#include "mk2/Hidapi.h"

#include <cstring>
#include <span>

namespace mrtrackz
{

Mk2Direct::Mk2Direct (AudioHost& hostToUse) : juce::Thread ("mk2"), host (hostToUse)
{
    startThread();
}

Mk2Direct::~Mk2Direct()
{
    stopThread (2000);
}

void Mk2Direct::push (const facade::Controls& controls) noexcept
{
    for (const auto& c : controls)
        host.pushMk2 (c.controller, c.value);
}

void Mk2Direct::run()
{
    while (! threadShouldExit())
    {
        try
        {
            if (::mk2::countDevices() > 0)
            {
                ::mk2::Device device = ::mk2::openDevice();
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
            host.setMk2Direct (false);
        }
        wait (scanMs);
    }
}

void Mk2Direct::session (::mk2::Device& device)
{
    ::mk2::InputDecoder decoder;
    translator = {};
    refresh (device, true); // leve si la MK2 refuse l'ecriture : elle n'est pas prise
    host.setMk2Direct (true);
    open.store (true);

    double drawnAt = juce::Time::getMillisecondCounterHiRes();
    while (! threadShouldExit())
    {
        const auto report = device.read (readMs);
        try
        {
            for (const auto& event : decoder.feed (report))
                push (translator.translate (event));
        }
        catch (const ::mk2::ReportError&)
        {
            // rapport tronque : ignore, le suivant redonne l'etat
        }

        const double now = juce::Time::getMillisecondCounterHiRes();
        if (now - drawnAt >= refreshMs)
        {
            drawnAt = now;
            refresh (device, false);
        }
    }

    // Fermeture de l'app : tout eteindre.
    device.send (::mk2::LedState {});
    const Frame black {};
    for (int display = 0; display < ::mk2::displayCount; ++display)
        device.sendFrame (display, black);
}

void Mk2Direct::refresh (::mk2::Device& device, bool everything)
{
    const Status status = host.status();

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

} // namespace mrtrackz

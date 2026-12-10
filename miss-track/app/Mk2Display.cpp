#include "app/Mk2Display.h"

#include "engine/Messages.h"

#include <cstring>

namespace misstrack
{

namespace
{
    constexpr int refreshSeconds = 2; // renvoi complet, meme sans changement
}

Mk2Display::~Mk2Display()
{
    if (out == nullptr)
        return;
    for (auto& screen : screens)
        screen.clear();
    send (true);
}

void Mk2Display::connect()
{
    const auto available = juce::MidiOutput::getAvailableDevices();
    if (out != nullptr)
    {
        for (const auto& info : available)
            if (info.identifier == out->getIdentifier())
                return; // toujours la
        out.reset();
    }
    for (const auto& info : available)
        if (info.name == mk2PortName)
        {
            out = juce::MidiOutput::openDevice (info.identifier);
            if (out != nullptr)
                return;
        }
}

void Mk2Display::update (const Status& status, int ticksPerSecond)
{
    const bool wasConnected = connected();
    if (ticks % ticksPerSecond == 0)
        connect();
    const bool everything = (connected() && ! wasConnected) || ticks % (refreshSeconds * ticksPerSecond) == 0;
    ++ticks;
    if (! connected())
        return;

    drawMk2 (screens[0], screens[1], status);
    send (everything);

    std::array<std::uint8_t, mk2::sceneMessageBytes> scenes;
    const int size = mk2::sceneMessage (status, scenes.data());
    if (everything || scenes != scenesSent)
    {
        scenesSent = scenes;
        out->sendMessageNow (juce::MidiMessage::createSysExMessage (scenes.data() + 1, size - 2)); // sans F0 ni F7
    }
}

void Mk2Display::send (bool everything)
{
    std::array<std::uint8_t, mk2::messageBytes> message;
    for (int s = 0; s < mk2::screens; ++s)
        for (int chunk = 0; chunk < mk2::chunks; ++chunk)
        {
            const auto at = (std::size_t) (chunk * mk2::chunkBytes);
            const std::uint8_t* now = screens[(std::size_t) s].data() + at;
            std::uint8_t* before = sent[(std::size_t) s].data() + at;
            if (! everything && std::memcmp (now, before, (std::size_t) mk2::chunkBytes) == 0)
                continue;
            std::memcpy (before, now, (std::size_t) mk2::chunkBytes);
            const int size = mk2::chunkMessage (screens[(std::size_t) s], s, chunk, message.data());
            out->sendMessageNow (juce::MidiMessage::createSysExMessage (message.data() + 1, size - 2)); // sans F0 ni F7
        }
}

} // namespace misstrack

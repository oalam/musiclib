#pragma once

#include "app/AudioHost.h"
#include "app/Mk2Facade.h"
#include "engine/Mk2Screens.h"
#include "mk2/Device.h"

#include <array>
#include <atomic>

namespace mrtrackz
{

/** MK2 tenue en direct par l'app, en HID (SPEC.md, « Slice 7 », 7.C).

    Un seul fil possede le peripherique : il lit les rapports, pousse les
    commandes dans la file de l'hote, puis, trente fois par seconde, dessine
    les deux ecrans et les LED et n'ecrit que ce qui a change. La MK2 est
    cherchee une fois par seconde ; debranchee, elle est rendue et reprise a
    son retour. Tant qu'elle n'est pas la, l'app garde l'entree `mk-brain
    trackz` (cf. AudioHost et Mk2Display). */
class Mk2Direct final : private juce::Thread
{
public:
    explicit Mk2Direct (AudioHost& hostToUse);
    ~Mk2Direct() override; // LED et ecrans eteints a la fermeture de l'app

    bool connected() const noexcept { return open.load(); }

private:
    using Frame = std::array<std::uint8_t, ::mk2::frameBytes>;

    static constexpr int scanMs = 1000;
    static constexpr int readMs = 5;
    static constexpr double refreshMs = 1000.0 / 30.0;

    void run() override;
    void session (::mk2::Device& device);
    void refresh (::mk2::Device& device, bool everything);
    void push (const facade::Controls& controls) noexcept;

    AudioHost& host;
    std::atomic<bool> open { false };

    facade::Translator translator;
    std::array<Screen, ::mk2::displayCount> screens { Screen (::mk2::displayWidth), Screen (::mk2::displayWidth) };
    std::array<Frame, ::mk2::displayCount> sent {};
    ::mk2::LedState ledsSent;
};

} // namespace mrtrackz

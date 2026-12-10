#pragma once

#include "engine/Mk2Screens.h"
#include "host/Mk2Facade.h"
#include "mk2/Device.h"

#include <array>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

namespace misstrack::host
{

/** Ce que le fil de la MK2 demande a l'hote (AudioHost sur le Mac, JackHost
    sur le Pi). */
class Mk2Target
{
public:
    virtual ~Mk2Target() = default;

    /** Une commande de la table (Messages.h), vers le fil audio. Un seul fil
        appelant, celui de la MK2. */
    virtual void pushMk2 (int controller, int value) noexcept = 0;
    /** Vrai tant que la MK2 est tenue en HID. */
    virtual void setMk2Direct (bool direct) noexcept = 0;
    /** Etat du moteur, pour les ecrans et les LED. */
    virtual Status status() const noexcept = 0;
};

/** D'ou vient la MK2 : hidapi dans les hotes (`hidapiSource`, mk2/Hidapi.h),
    une fausse poignee dans les tests. */
struct Mk2Source
{
    std::function<bool()> present;       // une MK2 est visible
    std::function<::mk2::Device()> open; // leve ::mk2::Error si elle se refuse
};

/** MK2 tenue en direct par l'hote, en HID (SPEC.md, « Slice 7 », 7.C, et
    « Slice 8 »). Sans JUCE : le meme fil sert l'app Mac et l'hote du Pi.

    Un seul fil possede le peripherique : il lit les rapports, pousse les
    commandes vers l'hote, puis, trente fois par seconde, dessine les deux
    ecrans et les LED et n'ecrit que ce qui a change. La MK2 est cherchee une
    fois par seconde ; debranchee, elle est rendue et reprise a son retour. */
class Mk2Thread final
{
public:
    struct Timing
    {
        int scanMs = 1000;
        int readMs = 5;
        double refreshMs = 1000.0 / 30.0;
    };

    Mk2Thread (Mk2Target& targetToUse, Mk2Source sourceToUse, Timing timingToUse);
    Mk2Thread (Mk2Target& targetToUse, Mk2Source sourceToUse);
    ~Mk2Thread(); // LED et ecrans eteints a l'arret de l'hote

    Mk2Thread (const Mk2Thread&) = delete;
    Mk2Thread& operator= (const Mk2Thread&) = delete;

    bool connected() const noexcept { return open.load(); }

private:
    using Frame = std::array<std::uint8_t, ::mk2::frameBytes>;

    void run();
    void session (::mk2::Device& device);
    void refresh (::mk2::Device& device, bool everything);
    void push (const facade::Controls& controls) noexcept;
    bool waitOrStop (int ms);

    Mk2Target& target;
    Mk2Source source;
    Timing timing;
    std::atomic<bool> open { false }, stopping { false };
    std::mutex stopMutex;
    std::condition_variable stopSignal;

    facade::Translator translator;
    std::array<Screen, ::mk2::displayCount> screens { Screen (::mk2::displayWidth), Screen (::mk2::displayWidth) };
    std::array<Frame, ::mk2::displayCount> sent {};
    ::mk2::LedState ledsSent;

    std::thread thread; // en dernier : part quand tout le reste est construit
};

} // namespace misstrack::host

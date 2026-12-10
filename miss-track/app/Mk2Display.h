#pragma once

#include "engine/Mk2Screens.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <memory>

namespace misstrack
{

/** Ecrans de la MK2 : l'app les dessine (Mk2Screens.h) et envoie les tranches
    qui ont change au port de retour de `mr-brain trackz`, en SysEx.

    Appele par le timer de la fenetre, hors du thread audio. Le port est
    cherche une fois par seconde ; tout est renvoye a son ouverture, puis
    toutes les deux secondes, pour qu'un mr-brain relance retrouve ses ecrans. */
class Mk2Display final
{
public:
    Mk2Display() = default;
    ~Mk2Display(); // ecrans eteints a la fermeture de l'app

    /** A chaque battement du timer de la fenetre, `ticksPerSecond` fois par seconde. */
    void update (const Status& status, int ticksPerSecond);
    bool connected() const noexcept { return out != nullptr; }

private:
    using Frame = std::array<std::uint8_t, mk2::chunkBytes * mk2::chunks>;

    void connect();
    void send (bool everything);

    std::unique_ptr<juce::MidiOutput> out;
    std::array<Screen, mk2::screens> screens { Screen (mk2::width), Screen (mk2::width) };
    std::array<Frame, mk2::screens> sent {};
    std::array<std::uint8_t, mk2::sceneMessageBytes> scenesSent {}; // etat des scenes, pour les LED
    int ticks = 0;
};

} // namespace misstrack

#pragma once

#include "engine/Config.h"

#include <array>

// Canaux MIDI des parties (SPEC.md, « Slice 9 : deux parties »), de 1 a 16.
// Au depart : 13 pour la partie 1, 14 pour la partie 2, les tracks des deux
// voix melodiques de la doctrine. Seul le canal de la partie 2 route : la
// partie 1 ecoute tous les autres. Celui de la partie 1 ne sert qu'a
// l'emetteur (mr-brain).
namespace misstables::host
{
    inline constexpr std::array<int, numParts> defaultChannels{13, 14};

    constexpr int validChannel(int channel, int fallback) noexcept
    {
        return channel >= 1 && channel <= 16 ? channel : fallback;
    }
}

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// Ecrans rendus a mr-brain pour la MK2 (ARBITRAGES.md, « Slice 21 », 21.D) :
// les deux ecrans de 256 x 64 que la fenetre dessine partent en SysEx sur le
// port MIDI de sortie de l'app, par tranches de 8 lignes. Meme format que les
// ecrans de miss-track vers `mr-brain trackz` (miss-track/SPEC.md, 4.D) :
//
//   7D 01 <ecran 0 ou 1> <tranche 0 a 7> <293 octets de 7 bits>
//
// sans F0 ni F7. Les 256 octets d'une tranche sont tasses par groupes de 7,
// chacun precede d'un octet qui porte leurs bits de poids fort (bit i : octet
// i du groupe). Sans JUCE.
namespace misstables::host::screenlink
{
    inline constexpr std::uint8_t manufacturer = 0x7d; // identifiant hors commerce
    inline constexpr std::uint8_t kindChunk = 0x01;
    inline constexpr int screens = 2;
    inline constexpr int chunks = 8;
    inline constexpr int chunkBytes = 256;                          // 8 lignes de 32 octets
    inline constexpr int frameBytes = chunks * chunkBytes;          // 2 048
    inline constexpr int packedBytes = chunkBytes + (chunkBytes + 6) / 7; // 256 + 37 = 293
    inline constexpr int header = 4;
    inline constexpr int messageBytes = header + packedBytes;       // 297

    using Message = std::array<std::uint8_t, messageBytes>;

    // La tranche `chunk` de l'ecran `screen`, lue dans `frame` (2 048 octets,
    // 8 pixels par octet, bit de poids fort a gauche).
    constexpr Message pack(const std::uint8_t* frame, int screen, int chunk) noexcept
    {
        Message out {};
        out[0] = manufacturer;
        out[1] = kindChunk;
        out[2] = static_cast<std::uint8_t>(screen);
        out[3] = static_cast<std::uint8_t>(chunk);
        const std::uint8_t* rows = frame + chunk * chunkBytes;
        std::size_t at = header;
        for (int group = 0; group < chunkBytes; group += 7)
        {
            const std::size_t high = at++;
            for (int i = 0; i < 7 && group + i < chunkBytes; ++i)
            {
                const std::uint8_t byte = rows[group + i];
                out[high] = static_cast<std::uint8_t>(out[high] | ((byte >> 7) << i));
                out[at++] = byte & 0x7f;
            }
        }
        return out;
    }
}

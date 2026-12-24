#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace fx
{

// LFO de case (SPEC.md de miss-track, « Slice 10 », 10.H ; de miss-tables,
// slice 7.E) : il module le parametre de la case placee juste avant la sienne,
// cale sur la clock. En-tete seul : une forme calculee de la position, sans etat.
namespace lfo
{
    inline constexpr int rates = 8; // crans du second : periode de 8, 4, 2, 1 mesures, puis 1/2, 1/4, 1/8, 1/16 de mesure
    inline constexpr std::array<int, rates> ticks { 768, 384, 192, 96, 48, 24, 12, 6 }; // en tics de la clock (24 par noire)
    inline constexpr std::array<const char*, rates> names { "8B", "4B", "2B", "1B", "1/2", "1/4", "1/8", "1/16" };
    inline constexpr float reach = 0.5f; // profondeur a fond : la cible bouge de la moitie de sa course de chaque cote
    enum Wave { tri = 0, saw, sqr, rnd, waves };
    inline constexpr std::array<const char*, waves> waveNames { "TRI", "SAW", "SQR", "RND" };
    inline constexpr double sawReturn = 0.125; // part de la periode que `SAW` prend pour revenir a son depart

    /** Forme du LFO, de -1 a 1, a la position `tick` de la clock pour une periode de `period` tics.
        `TRI` part de 0 et monte ; `SAW` descend de 1 a -1, puis
        revient sans saut (retour adouci) ; `SQR` : 1 puis -1 ; `RND` : une
        valeur par periode, tenue, la meme pour une meme periode du pattern. */
    inline float shape (int wave, double tick, int period) noexcept
    {
        const double turns = tick / (double) period;
        const double whole = std::floor (turns);
        const double p = turns - whole;
        switch (wave)
        {
            case saw:
            {
                // Retour adouci (SPEC.md, question 31) : la rampe ne revient pas a son depart en
                // un echantillon. La premiere periode descend de 1 a -1 sur toute sa duree ; les
                // suivantes remontent de -1 a 1 sur leur premier huitieme, puis redescendent sur
                // le reste : le bout de la rampe tombe toujours sur la fin de la periode.
                if (whole < 1.0)
                    return (float) (1.0 - 2.0 * p);
                return p < sawReturn ? (float) (-1.0 + 2.0 * p / sawReturn)
                                        : (float) (1.0 - 2.0 * (p - sawReturn) / (1.0 - sawReturn));
            }
            case sqr: return p < 0.5 ? 1.0f : -1.0f;
            case rnd:
            {
                auto h = (std::uint32_t) (std::int64_t) whole * 2654435761u + (std::uint32_t) period * 40503u;
                h ^= h >> 15;
                h *= 2246822519u;
                h ^= h >> 13;
                return (float) (h >> 8) / 8388607.5f - 1.0f; // 24 bits, de -1 a 1
            }
            default: return (float) (p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0));
        }
    }
}

} // namespace fx

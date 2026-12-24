#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace host
{

/** Case d'etat entre le fil audio et les autres (fenetre, fil de la MK2,
    ligne d'etat du terminal) : le fil audio y publie un etat `T` a la fin de
    chaque bloc, les autres le relisent quand ils veulent.

    Sans verrou ni attente : l'etat est range par mots de 64 bits, un
    atomique par mot. Une lecture peut meler deux blocs voisins, ce qui ne se
    voit pas a l'ecran ; un champ simple (8 octets au plus, a son alignement
    naturel) tient dans un seul mot et se relit donc toujours entier.

    Venue de miss-track (`host/StatusCell`) pour servir aussi a miss-tables
    (SPEC.md de miss-tables, « 8.D : valeurs jouees »). Avant toute
    publication, la case rend `T {}`. */
template <typename T>
class StatusCell final
{
    static_assert (std::is_trivially_copyable_v<T>, "l'etat se copie octet par octet");
    static_assert (std::is_default_constructible_v<T>, "la case rend T {} avant toute publication");
    static_assert (alignof (T) <= alignof (std::uint64_t), "un champ ne doit pas chevaucher deux mots");

public:
    StatusCell() noexcept { publish (T {}); }

    /** Du fil audio (ou avant son depart). */
    void publish (const T& state) noexcept
    {
        std::array<std::uint64_t, wordCount> raw {};
        std::memcpy (raw.data(), &state, sizeof (T));
        for (std::size_t i = 0; i < wordCount; ++i)
            words[i].store (raw[i], std::memory_order_relaxed);
    }

    T read() const noexcept
    {
        std::array<std::uint64_t, wordCount> raw;
        for (std::size_t i = 0; i < wordCount; ++i)
            raw[i] = words[i].load (std::memory_order_relaxed);
        T state;
        std::memcpy (&state, raw.data(), sizeof (T));
        return state;
    }

private:
    static constexpr std::size_t wordCount = (sizeof (T) + sizeof (std::uint64_t) - 1) / sizeof (std::uint64_t);
    std::array<std::atomic<std::uint64_t>, wordCount> words;
};

} // namespace host

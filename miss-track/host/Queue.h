#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace misstrack::host
{

/** File sans verrou a un ecrivain et un lecteur : un fil (MIDI, MK2) empile,
    le fil audio depile. Ni allocation ni attente d'un cote comme de l'autre.

    `Capacity` cases, dont une reste vide : la file tient `Capacity - 1`
    elements. Pleine, elle refuse le nouvel element plutot que d'ecraser. */
template <typename T, std::size_t Capacity>
class SpscQueue final
{
public:
    /** Faux si la file est pleine : l'element est perdu. */
    bool push (const T& item) noexcept
    {
        const std::size_t w = writeAt.load (std::memory_order_relaxed);
        const std::size_t next = (w + 1) % Capacity;
        if (next == readAt.load (std::memory_order_acquire))
            return false;
        items[w] = item;
        writeAt.store (next, std::memory_order_release);
        return true;
    }

    /** Faux si la file est vide. */
    bool pop (T& item) noexcept
    {
        const std::size_t r = readAt.load (std::memory_order_relaxed);
        if (r == writeAt.load (std::memory_order_acquire))
            return false;
        item = items[r];
        readAt.store ((r + 1) % Capacity, std::memory_order_release);
        return true;
    }

private:
    std::array<T, Capacity> items {};
    std::atomic<std::size_t> writeAt { 0 }, readAt { 0 };
};

} // namespace misstrack::host

#include "engine/Scenes.h"

#include <algorithm>

namespace mrtrackz
{

void Scenes::select (int side, int steps) noexcept
{
    auto& s = slots[(std::size_t) side];
    const int next = std::clamp (s + steps, none, count - 1);
    if (next != s) // la scene qui part reprend ses valeurs de la banque
        forget (side);
    s = next;
}

void Scenes::place (int side, int index) noexcept
{
    if (index < 0 || index >= count)
        return;
    auto& s = slots[(std::size_t) side];
    if (index != s) // la scene qui part reprend ses valeurs de la banque
        forget (side);
    s = index;
}

void Scenes::restore (const Bank& newBank, const std::array<int, 2>& newSlots) noexcept
{
    bank = newBank;
    for (auto& s : bank)
        for (auto& raw : s.raw)
            raw = std::clamp (raw, 0, param::course);
    for (int side = 0; side < 2; ++side)
    {
        slots[(std::size_t) side] = std::clamp (newSlots[(std::size_t) side], none, count - 1);
        forget (side);
    }
}

bool Scenes::used (int index) const noexcept
{
    const auto& locked = bank[(std::size_t) index].locked;
    return std::find (locked.begin(), locked.end(), true) != locked.end();
}

void Scenes::lock (int side, int index, int raw) noexcept
{
    if (empty (side))
        return;
    auto& s = scene (side);
    s.raw[(std::size_t) index] = std::clamp (raw, 0, param::course);
    s.locked[(std::size_t) index] = true;
    forget (side, index);
}

void Scenes::nudge (int side, int index, int steps) noexcept
{
    if (! locked (side, index))
        return;
    const int stored = storedValue (side, index);
    offsets[(std::size_t) side][(std::size_t) index] = std::clamp (lockValue (side, index) + steps, 0, param::course) - stored;
}

float Scenes::blend (int index, int current, float x) const noexcept
{
    const auto from = (float) (locked (a, index) ? lockValue (a, index) : current);
    const auto to = (float) (locked (b, index) ? lockValue (b, index) : current);
    return from + x * (to - from);
}

} // namespace mrtrackz

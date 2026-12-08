#include "engine/Scenes.h"

#include <algorithm>

namespace mrtrackz
{

void Scenes::select (int side, int steps) noexcept
{
    auto& s = slots[(std::size_t) side];
    s = std::clamp (s + steps, 0, count - 1);
}

void Scenes::lock (int side, int index, int raw) noexcept
{
    auto& s = scene (side);
    s.raw[(std::size_t) index] = std::clamp (raw, 0, param::course);
    s.locked[(std::size_t) index] = true;
}

float Scenes::blend (int index, int current, float x) const noexcept
{
    const auto from = (float) (locked (a, index) ? lockValue (a, index) : current);
    const auto to = (float) (locked (b, index) ? lockValue (b, index) : current);
    return from + x * (to - from);
}

} // namespace mrtrackz

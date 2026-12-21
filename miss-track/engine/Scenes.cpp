#include "engine/Scenes.h"

#include <algorithm>

namespace misstrack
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
    {
        for (auto& raw : s.raw)
            raw = std::clamp (raw, 0, param::course);
        for (std::size_t i = 0; i < s.start.size(); ++i) // pas de depart sans verrou
        {
            s.start[i] = std::clamp (s.start[i], 0, param::course);
            s.started[i] = s.started[i] && s.locked[i];
        }
        // Gabarit relu : rangs bornes, un parametre une seule fois (le doublon devient une case vide).
        std::array<bool, param::count> seen {};
        for (auto& c : s.cases)
        {
            if (c < 0 || c >= param::count || seen[(std::size_t) c])
                c = param::none;
            else
                seen[(std::size_t) c] = true;
        }
    }
    loose = param::defaultCases;
    for (int side = 0; side < 2; ++side)
    {
        slots[(std::size_t) side] = std::clamp (newSlots[(std::size_t) side], none, count - 1);
        forget (side);
    }
}

bool Scenes::used (int index) const noexcept
{
    const auto& s = bank[(std::size_t) index];
    return s.cases != factoryCases (index) || std::find (s.locked.begin(), s.locked.end(), true) != s.locked.end();
}

void Scenes::lock (int side, int index, int raw) noexcept
{
    if (empty (side))
        return;
    auto& s = scene (side);
    s.raw[(std::size_t) index] = std::clamp (raw, 0, param::course);
    s.locked[(std::size_t) index] = true;
    offsets[(std::size_t) side][(std::size_t) index] = 0; // la retouche du depart, elle, reste
}

void Scenes::setStart (int index, int raw) noexcept
{
    if (! empty (a) || ! locked (b, index))
        return;
    auto& s = scene (b);
    s.start[(std::size_t) index] = std::clamp (raw, 0, param::course);
    s.started[(std::size_t) index] = true;
    startOffsets[(std::size_t) index] = 0;
}

void Scenes::nudge (int side, int index, int steps) noexcept
{
    if (! locked (side, index))
        return;
    const int stored = storedValue (side, index);
    offsets[(std::size_t) side][(std::size_t) index] = std::clamp (lockValue (side, index) + steps, 0, param::course) - stored;
    if (side == b && hasStart (index)) // le depart suit : les deux bouts bougent ensemble
        startOffsets[(std::size_t) index] = std::clamp (startValue (index) + steps, 0, param::course) - scene (b).start[(std::size_t) index];
}

const param::Cases& Scenes::cases (int side) const noexcept
{
    if (! empty (side))
        return scene (side).cases;
    return empty (1 - side) ? loose : scene (1 - side).cases;
}

bool Scenes::active (int side, int index) const noexcept
{
    const auto& c = cases (side);
    return std::find (c.begin(), c.end(), (std::int8_t) index) != c.end();
}

void Scenes::assign (int side, int position, int index) noexcept
{
    if (! editable (side) || position < 0 || position >= param::cases || index < param::none || index >= param::count)
        return;
    auto& c = empty (side) ? loose : scene (side).cases;
    const auto next = (std::int8_t) index;
    if (index != param::none)
    {
        const auto other = std::find (c.begin(), c.end(), next);
        if (other != c.end())
            *other = c[(std::size_t) position]; // echange : la case d'ou il vient recoit le parametre deloge
    }
    c[(std::size_t) position] = next;
}

void Scenes::prune (int side) noexcept
{
    if (! editable (side))
        return;
    auto& c = empty (side) ? loose : scene (side).cases;
    for (auto& held : c)
    {
        const int owner = held == param::none ? (int) param::none : param::principal (held);
        if (owner != param::none && std::find (c.begin(), c.end(), (std::int8_t) owner) == c.end())
            held = param::none;
    }
    // Pas de trou : les cases remplies se tassent vers la gauche, dans leur ordre.
    std::size_t filled = 0;
    for (std::size_t i = 0; i < c.size(); ++i)
        if (c[i] != param::none)
            c[filled++] = c[i];
    for (; filled < c.size(); ++filled)
        c[filled] = (std::int8_t) param::none;
}

param::Order Scenes::order() const noexcept
{
    param::Order out {};
    int n = 0;
    auto add = [&out, &n] (int index) noexcept
    {
        if (index == param::none || param::stage[(std::size_t) index] != param::Stage::insert || param::second[(std::size_t) index])
            return;
        if (std::find (out.begin(), out.begin() + n, (std::int8_t) index) == out.begin() + n)
            out[(std::size_t) n++] = (std::int8_t) index;
    };
    for (const int c : shown())
        add (c);
    for (const int c : cases (a))
        add (c);
    for (const int c : param::legacyOrder)
        add (c);
    return out;
}

float Scenes::sideValue (int side, int index, int current) const noexcept
{
    if (! active (side, index))
        return (float) param::neutral (index);
    if (side == a && hasStart (index))
        return (float) startValue (index);
    return (float) (locked (side, index) ? lockValue (side, index) : current);
}

int Scenes::lfoTarget (int side) const noexcept
{
    const auto& c = cases (side);
    for (std::size_t i = 1; i < c.size(); ++i)
        if (c[i] == param::lfo)
            return c[i - 1] == param::lfo2 ? param::none : c[i - 1];
    return param::none;
}

float Scenes::blend (int index, int current, float x, const std::array<float, 2>& shift) const noexcept
{
    auto value = [this, index, current, &shift] (int side) noexcept
    {
        const float v = sideValue (side, index, current);
        const float s = shift[(std::size_t) side];
        return s == 0.0f ? v : std::clamp (v + s, 0.0f, (float) param::course);
    };
    const float from = value (a), to = value (b);
    return from + x * (to - from);
}

} // namespace misstrack

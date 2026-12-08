#pragma once

#include <array>
#include <cmath>

namespace mrtrackz
{

/** Les 8 parametres d'effet, dans l'ordre des encodeurs (SPEC.md, « Slice 3 »). */
namespace param
{
    enum Index { filt = 0, dly, frz, rtrg, spd, kill, lofi, rev, count };

    inline constexpr std::array<const char*, count> names { "FILT", "DLY", "FRZ", "RTRG", "SPD", "KILL", "LOFI", "REV" };
    inline constexpr std::array<bool, count> bipolar { true, false, false, false, true, false, false, false };

    inline constexpr int course = 1024;      // pas bruts de la MK2 pour la course entiere : 1 tour
    inline constexpr float deadZone = 0.04f; // zone neutre au centre des bipolaires, en part de la course

    constexpr int neutral (int index) noexcept { return bipolar[(std::size_t) index] ? course / 2 : 0; }

    /** Valeur jouee : de 0 a 1, ou de -1 a 1 pour un bipolaire, 0 dans la zone neutre. */
    inline float value (int index, float raw) noexcept
    {
        if (! bipolar[(std::size_t) index])
            return raw / (float) course;
        const float x = (raw - (float) (course / 2)) / (float) (course / 2);
        const float a = std::abs (x);
        if (a <= deadZone)
            return 0.0f;
        return std::copysign ((a - deadZone) / (1.0f - deadZone), x);
    }
}

namespace param
{
    inline float value (int index, int raw) noexcept { return value (index, (float) raw); }
}

using ParamValues = std::array<float, param::count>;

} // namespace mrtrackz

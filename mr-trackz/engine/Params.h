#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace mrtrackz
{

/** Les parametres d'effet (SPEC.md, « Slice 3 »). Leur rang est celui du gabarit
    par defaut : le parametre i sur l'encodeur i. Depuis la slice 10, chaque scene
    porte son gabarit et peut ranger les parametres autrement sur ses 8 cases. */
namespace param
{
    enum Index { filt = 0, dly, frz, rtrg, spd, kill, lofi, rev, count };

    inline constexpr std::array<const char*, count> names { "FILT", "DLY", "FRZ", "RTRG", "SPD", "KILL", "LOFI", "REV" };
    inline constexpr std::array<bool, count> bipolar { true, false, false, false, true, false, false, false };

    inline constexpr int cases = 8; // encodeurs d'effet : les cases d'un gabarit
    inline constexpr int none = -1; // case vide

    /** Gabarit : le parametre tenu par chacune des 8 cases, ou `none`. */
    using Cases = std::array<std::int8_t, cases>;
    inline constexpr Cases defaultCases { filt, dly, frz, rtrg, spd, kill, lofi, rev };

    /** Etage de la chaine (SPEC.md, « Slice 10 »). La lecture de la boucle passe en
        tete et le delay puis la reverb en fin, quelle que soit la case ; seuls les
        inserts se rangent dans l'ordre des cases. */
    enum class Stage { read, insert, tail };
    inline constexpr std::array<Stage, count> stage { Stage::insert, Stage::tail, Stage::tail, Stage::read,
                                                      Stage::read, Stage::insert, Stage::insert, Stage::tail };
    inline constexpr int inserts = 3;
    /** Inserts dans l'ordre de la chaine. */
    using Order = std::array<std::int8_t, inserts>;
    inline constexpr Order legacyOrder { lofi, filt, kill }; // ordre fixe du moteur jusqu'a la v0.18.0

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

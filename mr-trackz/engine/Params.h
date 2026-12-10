#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace mrtrackz
{

/** Les parametres d'effet (SPEC.md, « Slice 3 » et « Slice 10 »). Les 8 premiers ont le
    rang du gabarit par defaut : le parametre i sur l'encodeur i. Depuis la slice 10, chaque scene
    porte son gabarit et peut ranger les parametres autrement sur ses 8 cases. */
namespace param
{
    enum Index { filt = 0, dly, frz, rtrg, spd, kill, lofi, rev, gate, gate2, duck, duck2, drop, comb, comb2, count };

    inline constexpr std::array<const char*, count> names { "FILT", "DLY", "FRZ", "RTRG", "SPD", "KILL", "LOFI", "REV",
                                                            "GATE", "GATE2", "DUCK", "DUCK2", "DROP", "COMB", "COMB2" };
    inline constexpr std::array<bool, count> bipolar { true, false, false, false, true, false, false, false,
                                                       false, false, false, false, false, false, false };
    /** Second parametre d'un effet (SPEC.md, « Slice 10 », 10.D) : il regle l'effet, il ne le
        met pas en circuit et ne lui donne pas sa place dans la chaine. */
    inline constexpr std::array<bool, count> second { false, false, false, false, false, false, false, false,
                                                      false, true, false, true, false, false, true };

    inline constexpr int course = 1024; // pas bruts de la MK2 pour la course entiere : 1 tour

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
                                                      Stage::read, Stage::insert, Stage::insert, Stage::tail,
                                                      Stage::insert, Stage::insert, Stage::insert, Stage::insert,
                                                      Stage::insert, Stage::insert, Stage::insert };
    inline constexpr int inserts = 7;
    /** Inserts dans l'ordre de la chaine, designes par leur parametre principal. */
    using Order = std::array<std::int8_t, inserts>;
    /** Ordre hors gabarit : LOFI, FILT, KILL (l'ordre fixe du moteur jusqu'a la v0.18.0), puis ceux du lot 1. */
    inline constexpr Order legacyOrder { lofi, filt, kill, gate, duck, drop, comb };

    inline constexpr float deadZone = 0.04f; // zone neutre au centre des bipolaires, en part de la course

    // Crans des seconds parametres du lot 1.
    inline constexpr int gateDivisions = 4;                                     // GATE2
    inline constexpr std::array<int, gateDivisions> gateTicks { 24, 12, 8, 6 }; // 1/4, 1/8, 1/8 ternaire, 1/16 de mesure
    inline constexpr std::array<const char*, gateDivisions> gateNames { "1/4", "1/8", "1/8T", "1/16" };
    inline constexpr int combNotes = 37;        // COMB2 : de do 2 a do 5 par demi-tons
    inline constexpr double combLowHz = 65.406; // do 2
    inline constexpr double duckFastMs = 60.0, duckSlowMs = 600.0; // DUCK2 : temps de retour

    /** Neutre, en pas bruts : la valeur d'un parametre hors gabarit, et celle du lancement.
        Bipolaires : le centre. GATE2 : la croche (milieu du cran 1, 1024 * 1,5 / 4 = 384).
        DUCK2 : 150 ms (1024 * ln (150 / 60) / ln (10) = 407). COMB2 : fa 2, 5 demi-tons
        au-dessus du do 2 (milieu du cran 5, 1024 * 5,5 / 37 = 152). */
    inline constexpr std::array<int, count> neutrals { course / 2, 0, 0, 0, course / 2, 0, 0, 0, 0, 384, 0, 407, 0, 0, 152 };
    constexpr int neutral (int index) noexcept { return neutrals[(std::size_t) index]; }

    /** Cran d'une valeur de 0 a 1 dans une liste de `n` crans egaux. */
    constexpr int notch (float value, int n) noexcept
    {
        const int i = (int) (value * (float) n);
        return i < 0 ? 0 : (i >= n ? n - 1 : i);
    }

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

    /** Valeur montree en texte a la place de la barre (GATE2 : `1/8T` ; COMB2 : `F2`, `A#2`).
        Rend faux pour un parametre qui garde sa barre. */
    inline bool valueText (int index, float value, char* out, std::size_t size) noexcept
    {
        if (index == gate2)
        {
            std::snprintf (out, size, "%s", gateNames[(std::size_t) notch (value, gateDivisions)]);
            return true;
        }
        if (index == comb2)
        {
            constexpr std::array<const char*, 12> notes { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const int n = notch (value, combNotes);
            std::snprintf (out, size, "%s%d", notes[(std::size_t) (n % 12)], 2 + n / 12);
            return true;
        }
        return false;
    }
}

using ParamValues = std::array<float, param::count>;

} // namespace mrtrackz

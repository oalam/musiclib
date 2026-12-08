#pragma once

#include "engine/Params.h"

#include <array>

namespace mrtrackz
{

/** Banque de 16 scenes et les deux emplacements A et B (SPEC.md, « Scenes et
    projets » et « Slice 4 »).

    Une scene ne porte que des verrous : pour chacun des 8 parametres, une
    valeur en pas bruts, ou rien. Le crossfader interpole chaque parametre
    entre son cote A et son cote B ; un cote sans verrou vaut la valeur
    courante (regle de l'Octatrack), donc sans aucun verrou le fader ne
    touche pas le parametre. */
class Scenes final
{
public:
    static constexpr int count = 16;
    enum Side { a = 0, b = 1 };

    /** Rang (de 0 a 15) de la scene en place dans l'emplacement. */
    int slot (int side) const noexcept { return slots[(std::size_t) side]; }
    /** Change la scene de l'emplacement, en crans, avec butees. */
    void select (int side, int steps) noexcept;

    bool locked (int side, int index) const noexcept { return scene (side).locked[(std::size_t) index]; }
    int lockValue (int side, int index) const noexcept { return scene (side).raw[(std::size_t) index]; }
    void lock (int side, int index, int raw) noexcept;
    void clear (int side, int index) noexcept { scene (side).locked[(std::size_t) index] = false; }
    /** Vide la scene de l'emplacement : tous ses verrous sont retires. */
    void clearAll (int side) noexcept { scene (side).locked.fill (false); }

    /** Valeur jouee, en pas bruts, pour la valeur courante `current` et la
        position `x` du fader (0 = butee A, 1 = butee B). */
    float blend (int index, int current, float x) const noexcept;

private:
    struct Scene
    {
        std::array<int, param::count> raw {};
        std::array<bool, param::count> locked {};
    };

    Scene& scene (int side) noexcept { return bank[(std::size_t) slots[(std::size_t) side]]; }
    const Scene& scene (int side) const noexcept { return bank[(std::size_t) slots[(std::size_t) side]]; }

    std::array<Scene, count> bank {};
    std::array<int, 2> slots { 0, 1 }; // au lancement : scene 01 en A, 02 en B
};

} // namespace mrtrackz

#pragma once

#include "engine/Config.h"

#include <array>
#include <cstdint>
#include <string_view>

// Matrice 4 x 4 et liste de 8 emplacements (SPEC.md, « Liste de matrices et
// glissement »). Case (source, cible) = indice source * 4 + cible ; la
// diagonale est la reinjection.
namespace misstables
{
    enum class CellType : std::uint8_t { phase, sync, ring };

    constexpr int cellIndex(int source, int target) { return source * numOps + target; }

    // Ce qui glisse ensemble : 16 profondeurs, 16 types, 4 niveaux de sortie.
    struct MatrixState
    {
        std::array<float, numCells> depth{};
        std::array<CellType, numCells> type{};
        std::array<float, numOps> out{};
    };

    // Edition d'une matrice en jeu (ARBITRAGES.md, slice 8.G) : rangs des
    // reglages d'un emplacement. Les pages citent les 16 profondeurs puis
    // les 4 niveaux de sortie ; les 16 types sont hors page (Ctrl + encodeur).
    namespace mtx
    {
        inline constexpr int outFirst = numCells;           // apres les 16 profondeurs
        inline constexpr int pageIds = numCells + numOps;   // ce qu'une page peut citer
        inline constexpr int typeFirst = pageIds;           // 16 types, valeur = CellType
        inline constexpr int ids = typeFirst + numCells;
    }

    struct MatrixSlot
    {
        bool used = false;
        MatrixState state;
    };

    class MatrixList
    {
    public:
        std::array<MatrixSlot, numSlots> slots;

        int usedCount() const;

        // Matrice entendue a une position de 1.0 a 8.0. Les emplacements vides
        // sont sautes. Entre deux emplacements dont une case change de type, la
        // profondeur passe par zero a mi-course.
        MatrixState at(float position) const;

        // Rang (0 a 7) de l'emplacement pris le plus proche de `position` :
        // la position compte les emplacements pris, comme `at`. -1 : aucun
        // emplacement pris. C'est lui que la fenetre regle (slice 8.G) et
        // que la frise du schema allume.
        int nearest(float position) const;
    };

    // Les 8 prereglages d'usine : PARA, STACK, STACK FB, 2 X 2, 3 > 1,
    // 2 > 1 + 1, RING, HYDRA. Faux si le nom est inconnu.
    bool matrixPreset(std::string_view name, MatrixState& state);
}

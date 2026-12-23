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
    };

    // Prereglages d'usine en modulation de phase : PARA, STACK, STACK FB,
    // 2 X 2, 3 > 1, 2 > 1 + 1. Faux si le nom est inconnu.
    bool matrixPreset(std::string_view name, MatrixState& state);
}

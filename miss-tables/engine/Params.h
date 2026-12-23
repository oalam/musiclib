#pragma once

#include "engine/Config.h"

#include <string>
#include <string_view>
#include <vector>

// Parametres declares par nom (SPEC.md, « Identite des parametres »). Le nom
// est l'identifiant stable : les patchs le citent. L'indice sert au moteur
// seulement, il ne sort jamais d'un processus.
namespace misstables
{
    struct ParamInfo
    {
        std::string name;
        float min;
        float max;
        float def;
        bool continuous; // faux : hors des scenes, pas d'interpolation
    };

    namespace op
    {
        enum Param { ratio, detune, level, pan, table, position, attack, decay, sustain, release, phase, count };
    }

    // Valeurs de opN.phase (SPEC.md, « Phase a la note »).
    inline constexpr float phaseReset = 0.0f;
    inline constexpr float phaseFree = 1.0f;

    namespace param
    {
        inline constexpr int perOp = op::count;
        inline constexpr int ampAttack = numOps * perOp;
        inline constexpr int ampDecay = ampAttack + 1;
        inline constexpr int ampSustain = ampAttack + 2;
        inline constexpr int ampRelease = ampAttack + 3;
        inline constexpr int ampLevel = ampAttack + 4;
        inline constexpr int matrixPosition = ampAttack + 5;
        inline constexpr int count = ampAttack + 6;

        constexpr int ofOp(int o, op::Param p) { return o * perOp + static_cast<int>(p); }
    }

    // La table complete, dans l'ordre des indices.
    const std::vector<ParamInfo>& paramTable();

    // Indice d'un parametre par son nom, -1 s'il n'existe pas.
    int findParam(std::string_view name);
}

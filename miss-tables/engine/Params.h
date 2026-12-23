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
        bool continuous; // faux : hors des scenes, pas d'interpolation, pas destination d'une route
        std::vector<std::string> values{}; // noms des valeurs 0, 1, 2... d'un parametre a choix
    };

    namespace op
    {
        enum Param { ratio, detune, level, pan, table, position, attack, decay, sustain, release, phase, count };
    }

    // Valeurs de opN.phase (SPEC.md, « Phase a la note »).
    inline constexpr float phaseReset = 0.0f;
    inline constexpr float phaseFree = 1.0f;

    namespace env
    {
        enum Param { attack, decay, sustain, release, count };
    }

    namespace lfo
    {
        enum Param { rate, shape, mode, count };
        enum Shape { sine, triangle, ramp, saw, square, random, shapeCount };
        enum Mode { fre, trg, modeCount };
    }

    namespace param
    {
        inline constexpr int perOp = op::count;
        inline constexpr int ampAttack = numOps * perOp;
        inline constexpr int ampDecay = ampAttack + 1;
        inline constexpr int ampSustain = ampAttack + 2;
        inline constexpr int ampRelease = ampAttack + 3;
        inline constexpr int ampLevel = ampAttack + 4;
        inline constexpr int matrixPosition = ampAttack + 5;
        inline constexpr int voicePitch = ampAttack + 6;
        inline constexpr int envFirst = voicePitch + 1;
        inline constexpr int lfoFirst = envFirst + numEnvs * env::count;
        inline constexpr int macroFirst = lfoFirst + numLfos * lfo::count;
        inline constexpr int routeFirst = macroFirst + numMacros; // profondeur des 32 routes
        inline constexpr int count = routeFirst + numRoutes;

        constexpr int ofOp(int o, op::Param p) { return o * perOp + static_cast<int>(p); }
        constexpr int ofEnv(int e, env::Param p) { return envFirst + e * env::count + static_cast<int>(p); }
        constexpr int ofLfo(int l, lfo::Param p) { return lfoFirst + l * lfo::count + static_cast<int>(p); }
        constexpr int ofMacro(int m) { return macroFirst + m; }
        constexpr int ofRoute(int r) { return routeFirst + r; }
    }

    // La table complete, dans l'ordre des indices.
    const std::vector<ParamInfo>& paramTable();

    // Indice d'un parametre par son nom, -1 s'il n'existe pas.
    int findParam(std::string_view name);
}

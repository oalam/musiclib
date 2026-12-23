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
        enum Param { speed, mult, shape, mode, fade, phase, count };
        enum Shape { sine, triangle, ramp, saw, square, random, shapeCount };
        enum Mode { fre, trg, hld, one, hlf, modeCount };

        // lfoN.mult : 12 multiplicateurs cales sur le tempo (BPM1 a BPM2K),
        // puis les 12 memes sur la base fixe de 120 BPM (FIX1 a FIX2K).
        inline constexpr int multSteps = 12; // x1, x2, x4 ... x2048
        inline constexpr int multCount = 2 * multSteps;
        inline constexpr double fixedTempo = 120.0;

        // Vitesse en Hz, a la maniere d'Elektron : speed x mult = 128 donne
        // un cycle par mesure de 4 temps ; speed negatif = a l'envers.
        constexpr double hertz(float speed, int mult, double tempo)
        {
            const bool synced = mult < multSteps;
            const double factor = static_cast<double>(1 << (mult % multSteps));
            return static_cast<double>(speed) * factor / 128.0 * (synced ? tempo : fixedTempo) / 240.0;
        }

        // Duree du fondu pour une valeur de lfoN.fade : fade au carre x 10 s.
        constexpr double fadeSeconds(float fade) { return static_cast<double>(fade) * static_cast<double>(fade) * 10.0; }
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

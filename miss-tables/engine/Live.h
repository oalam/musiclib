#pragma once

#include "engine/Config.h"

#include <array>

// Etat joue (SPEC.md, « 8.D : valeurs jouees ») : ce que la derniere voix
// declenchee fait a l'instant, releve par le fil audio une fois par bloc pour
// les dessins. Taille fixe, sans pointeur : il passe du fil audio a la
// fenetre par une case sans verrou (libs/host/StatusCell.h).
namespace misstables
{
    struct Live
    {
        static constexpr int cases = 8; // reglages suivis : ceux de la page affichee
        // Rangs des enveloppes : les libres (ENV1 a ENV3), celles de niveau
        // des operateurs, puis celle de l'ampli.
        static constexpr int opEnvFirst = numEnvs;
        static constexpr int ampEnv = numEnvs + numOps;
        static constexpr int envCount = ampEnv + 1;

        enum Stage { idle, attack, decay, release }; // decay : chute puis tenue

        struct Env
        {
            int stage = idle;
            float level = 0.0f;
        };

        // Faux : aucune voix ne sonne, le reste est au repos.
        bool sounding = false;
        std::array<Env, envCount> envs{};
        std::array<float, numLfos> lfoPhase{}; // de 0 a 1
        // Reglages suivis (Synth::watch) et leur valeur apres modulation. Un
        // rang hors de la table des parametres (-1, reglage du bus) : pas de
        // valeur. Sans voix : les valeurs du patch.
        std::array<int, cases> ids{-1, -1, -1, -1, -1, -1, -1, -1};
        std::array<float, cases> values{};
    };
}

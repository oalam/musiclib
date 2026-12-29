#pragma once

#include "engine/Block.h"

#include <vector>

// Traitements d'operateur (SPEC.md, slices 6.A, 6.C et 6.F.3) : deux
// emplacements en serie par operateur, chacun avec un reglage type et un
// reglage amount de -1 a 1 (0 = sans effet). Un traitement est une classe
// enfichable de engine/blocks/Processors.cpp ; il agit soit sur le spectre du
// cycle, une fois par bloc, soit sur chaque echantillon, dans la voix.
namespace misstables
{
    namespace proc
    {
        // Suit l'ordre de la table ; garde pour les essais.
        // stretch, smear, formant : sur le spectre du cycle (slice 6.A).
        // fold, pd, reso, drive : par echantillon, dans la voix (slice 6.C).
        enum Type { off, stretch, smear, formant, fold, pd, reso, drive, typeCount };
        inline constexpr int perOp = 2; // emplacements en serie
        // FORMANT vers le haut sonne plus fort a energie egale (ecoute du
        // 2026-12-23) : baisse en dB a amount = 1, au prorata entre 0 et 1.
        inline constexpr float formantTrimDb = 3.0f;

        // Un jeu de spectre : amplitude et phase (vecteur unite) par
        // harmonique, indice = rang.
        struct Bins
        {
            float* m;
            float* re;
            float* im;
        };
    }

    namespace proc
    {
        // q[j] = j^exponent pour j de 1 a count (1 023 au plus), sans
        // std::pow par harmonique (slice 27.C) ; q[0] n'est pas ecrit.
        // Bornee a 2^11 ; une valeur a 2e-6 pres d'un entier est cet entier.
        void powers(float exponent, int count, float* q);
    }

    // Une ligne de la table : nom, libelle et fonctions statiques de la
    // classe. Pas de fonction virtuelle : les traitements par echantillon
    // sont appeles dans la boucle des voix par leur adresse. Une fonction
    // absente (nullptr) : la classe n'agit pas a cet endroit.
    struct ProcessorEntry
    {
        BlockInfo info; // libelles : amount

        // Traitement spectral, une fois par calcul de cycle. Applique amount
        // (non nul, de -1 a 1) aux harmoniques 1 a count de in ; limit : rang
        // du dernier harmonique valide de in. Rend vrai si le resultat est
        // dans out, faux s'il est reste dans in.
        bool (*spectrum)(float amount, const proc::Bins& in, const proc::Bins& out, int count, int limit);
        // Rang le plus haut que spectrum lit pour sortir wanted harmoniques ;
        // absente : wanted.
        float (*reach)(float amount, float wanted);

        // Traitements par echantillon. phase : avant la lecture de la table,
        // rend la phase a lire dans [0, 1[ et multiplie window, fenetre
        // appliquee a l'echantillon lu. wave : apres la lecture.
        float (*phase)(float amount, float phase, float& window);
        float (*wave)(float amount, float x);

        bool spectral() const { return spectrum != nullptr; }
        bool perSample() const { return phase != nullptr || wave != nullptr; }
    };

    // La table de la famille (engine/blocks/Processors.cpp) : opN.procK.type
    // vaut 0 pour OFF, puis le rang dans la table plus 1.
    const std::vector<ProcessorEntry>& processorTable();

    // La ligne de la valeur type ; nullptr pour OFF ou hors table.
    inline const ProcessorEntry* processorAt(int type)
    {
        const auto& table = processorTable();
        return type >= 1 && type <= static_cast<int>(table.size()) ? &table[static_cast<std::size_t>(type - 1)] : nullptr;
    }
}

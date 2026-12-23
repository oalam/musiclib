#pragma once

#include "engine/Block.h"
#include "engine/Config.h"
#include "engine/Filters.h"

#include <array>
#include <memory>
#include <vector>

// Source par voix, a cote des operateurs (SPEC.md, slices 6.E et 6.F.1). La
// source s'ajoute aux operateurs a l'entree du filtre 1. Elle est calculee par
// bloc a 48 kHz, puis ramenee a la cadence du moteur : elle ne module pas les
// operateurs et n'est pas modulee par eux.
namespace misstables
{
    // Un modele de source : une classe enfichable de la famille. Une instance
    // par voix, creee au lancement.
    class SourceModel
    {
    public:
        struct Frame
        {
            float note;      // note MIDI, de 0 a 127
            float harmonics; // les trois reglages et l'accent : de 0 a 1
            float timbre;
            float morph;
            float accent;
            bool strike;     // vrai : la note frappe le modele sur cette tranche
        };

        virtual ~SourceModel() = default;
        // Remet l'etat a zero (le modele vient d'etre choisi).
        virtual void reset() = 0;
        // Ecrit n echantillons a 48 kHz (n <= Sources::chunk) dans ses deux
        // sorties, principale et auxiliaire, a son niveau de sortie.
        virtual void render(const Frame& frame, float* out, float* aux, int n) = 0;
    };

    struct SourceEntry
    {
        BlockInfo info; // libelles : harmonics, timbre, morph, aux
        std::unique_ptr<SourceModel> (*make)();
    };

    // La table de la famille (engine/blocks/Sources.cpp) : source.model vaut
    // 0 pour OFF, puis le rang dans la table plus 1.
    const std::vector<SourceEntry>& sourceTable();

    class Sources
    {
    public:
        // Tranche de calcul d'un modele, en echantillons a 48 kHz (24 au plus dans Plaits).
        static constexpr int chunk = 16;

        Sources();
        ~Sources();
        Sources(const Sources&) = delete;
        Sources& operator=(const Sources&) = delete;

        // Ajoute la source de chaque voix active a l'entree de son filtre 1
        // (VoiceBus::left[0] / right[0]). n echantillons a la cadence du
        // moteur, factor = suréchantillonnage (n multiple de factor).
        void process(std::array<VoiceBus, numVoices>& buses, int n, int factor);

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
}

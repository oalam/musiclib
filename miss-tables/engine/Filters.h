#pragma once

#include "engine/Block.h"
#include "engine/Config.h"

#include <array>
#include <memory>
#include <vector>

// Filtres (SPEC.md, « Filtres : slice 4 ») : 2 filtres par voix, en stereo,
// serie ou parallele, calcules par sst-filters. Chaque type est une classe
// enfichable (slice 6.F.4) inscrite dans filterTable(). Les voix sont regroupees par 4 :
// un calcul a 4 voies traite le cote gauche de 4 voix, un autre leur cote
// droit. Les coefficients se refont une fois par bloc et glissent.
namespace misstables
{
    // Ce qu'une voix remet a la banque pour un bloc : ses deux entrees de
    // filtre, le gain de l'ampli (applique apres les filtres) et ses reglages.
    struct VoiceBus
    {
        static constexpr int size = blockSize * maxOversampling;

        struct Setting
        {
            float pitch = 0.0f; // cutoff en demi-tons autour de 440 Hz, enveloppe et clavier compris
            float res = 0.0f;
            float drive = 0.0f;
            float morph = 0.0f;
        };

        std::array<std::array<float, size>, numFilters> left{}; // [0] : entree du filtre 1, [1] : du filtre 2
        std::array<std::array<float, size>, numFilters> right{};
        std::array<float, size> amp{};
        std::array<Setting, numFilters> filter{};
        // Resonateur (slice 6.D) : ses reglages, et la sortie filtree de la
        // voix quand la banque la rend a part (split).
        struct Resonance
        {
            float pitch = 0.0f; // demi-tons autour de 440 Hz
            float structure = 0.25f;
            float brightness = 0.5f;
            float damping = 0.3f;
            float position = 0.25f;
            float mix = 0.5f;
        };
        Resonance resonance{};
        // Source Plaits (slice 6.E), ajoutee a l'entree du filtre 1.
        struct Source
        {
            int model = 0;      // 0 : OFF
            float note = 60.0f; // note MIDI, glissement et voice.pitch compris
            // Les 32 cases de reglage (slice 13.A). Modele de Plaits : cases 1
            // a 3 = harmonics, timbre, morph ; case 4 = fondu de sa sortie
            // principale (0) a sa sortie auxiliaire (1).
            std::array<float, numSourceCases> cases{0.5f, 0.5f, 0.5f};
            float level = 0.0f;
            float accent = 0.0f; // velocite
            bool gate = false;   // la note est tenue (pas encore relachee)
        };
        Source source{};
        std::array<float, size> outLeft{};
        std::array<float, size> outRight{};
        bool active = false;
        bool fresh = false; // premier bloc d'une note : l'etat des filtres repart de zero
        bool restart = false; // ... sauf si la note a repris une voix qui sonnait : l'etat est garde (pas de clic)
    };

    class FilterModel; // engine/blocks/FilterModel.h

    struct FilterEntry
    {
        BlockInfo info; // libelles : cutoff, res, morph
        const FilterModel* model;
    };

    // La table de la famille (engine/blocks/Filters.cpp) : filterN.type vaut
    // 0 pour OFF, puis le rang dans la table plus 1.
    const std::vector<FilterEntry>& filterTable();

    // La classe de la valeur type ; nullptr pour OFF ou hors table.
    inline const FilterModel* filterAt(int type)
    {
        const auto& table = filterTable();
        return type >= 1 && type <= static_cast<int>(table.size()) ? table[static_cast<std::size_t>(type - 1)].model : nullptr;
    }

    class FilterBank
    {
    public:
        // Gain d'entree a drive 1 (24 dB), avant l'ecreteur doux.
        static constexpr float maxDriveGain = 16.0f;

        FilterBank();
        ~FilterBank();
        FilterBank(const FilterBank&) = delete;
        FilterBank& operator=(const FilterBank&) = delete;

        // Ajoute a left et right les n echantillons des voix actives, filtres
        // puis multiplies par leur gain d'ampli. types : filterN.type des deux
        // filtres. En serie, les deux entrees d'une voix passent ensemble dans
        // le filtre 1 puis le filtre 2 ; en parallele, chacune dans le sien.
        // n <= VoiceBus::size. split : rien n'est ajoute a left et right, la
        // sortie de chaque voix active va dans son outLeft / outRight.
        void process(std::array<VoiceBus, numVoices>& buses, const std::array<int, numFilters>& types, bool parallel,
                     double rate, int n, float* left, float* right, bool split = false);

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
}

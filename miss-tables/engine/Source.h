#pragma once

#include "engine/Block.h"
#include "engine/Config.h"
#include "engine/Filters.h"

#include <array>
#include <memory>
#include <string>
#include <string_view>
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
            // Prise a machines (ARBITRAGES.md, slice 13.A).
            bool gate;          // vrai tant que la note est tenue, faux des son relachement
            const float* cases; // les numSourceCases cases, de 0 a 1 ; les trois premieres sont harmonics, timbre, morph
        };

        virtual ~SourceModel() = default;
        // Remet l'etat a zero (le modele vient d'etre choisi).
        virtual void reset() = 0;
        // Ecrit n echantillons a 48 kHz (n <= Sources::chunk) dans ses deux
        // sorties, principale et auxiliaire, a son niveau de sortie. Une
        // machine n'a qu'une sortie : la principale, seule entendue.
        virtual void render(const Frame& frame, float* out, float* aux, int n) = 0;
    };

    struct SourceEntry
    {
        // Modele de Plaits : libelles de harmonics, timbre, morph, aux.
        // Machine : ses cases (info.cases), sans libelles.
        BlockInfo info;
        std::unique_ptr<SourceModel> (*make)();
    };

    // La table de la famille (engine/blocks/Sources.cpp) : source.model vaut
    // 0 pour OFF, puis le rang dans la table plus 1.
    const std::vector<SourceEntry>& sourceTable();
    // Machine SWARMER (engine/blocks/Swarmer.cpp, slice 13.C).
    SourceEntry swarmerEntry();
    // Machine FM DRUM (engine/blocks/FmDrum.cpp, slice 13.D).
    SourceEntry fmDrumEntry();
    // Un cycle de la forme que lisent OP.C et OP.AB de FM DRUM, pour le
    // dessin : value de 0 a 1 le long des six series, phase en cycles.
    float fmDrumShape(float value, float phase);
    // Le modele de rang model dans la table ; nul pour OFF ou hors table.
    const BlockInfo* sourceInfo(int model);

    // Les cases d'une source et leurs noms (ARBITRAGES.md, slice 13.A,
    // point 4). model : le modele en service, nul pour OFF. Les noms sont
    // donnes sans le prefixe « source. ».
    namespace srccase
    {
        // Noms qu'une machine ne peut pas donner a une case : les reglages
        // communs et les noms de Plaits des cases 1 a 4 (m1 a m32 sont
        // refuses a part).
        const std::vector<std::string_view>& reserved();
        // Faute dans la declaration du modele, vide si elle est en regle.
        std::string check(const BlockInfo& model);
        // Case (0 a 31) que designe key, -1 si aucune. Acceptes : m1 a m32
        // pour tout modele, harmonics, timbre, morph et aux pour les cases 1
        // a 4, et les noms de patch d'une machine.
        int find(const BlockInfo* model, std::string_view key);
        // Le nom ecrit dans un patch, un seul par case : le nom de patch de
        // la machine ; sinon les quatre noms de Plaits, puis m5 a m32.
        std::string name(const BlockInfo* model, int index);
        // Valeur d'une case absente du patch : le defaut de la machine (0
        // pour une case qu'elle ne declare pas), sinon celui de la table des
        // parametres.
        float def(const BlockInfo* model, int index);
        // Geste MDL (slice 13.A, point 5) : vrai quand passer du modele from
        // au modele to remet les cases aux defauts de to, c'est-a-dire des
        // qu'une machine est en jeu. D'un modele de Plaits a un autre (ou
        // OFF), les cases sont gardees.
        bool resets(const BlockInfo* from, const BlockInfo* to);
    }

    class Sources
    {
    public:
        // Tranche de calcul d'un modele, en echantillons a 48 kHz (24 au plus dans Plaits).
        static constexpr int chunk = 16;

        // table : les modeles a creer ; une autre que sourceTable() pour les essais.
        explicit Sources(const std::vector<SourceEntry>& table = sourceTable());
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

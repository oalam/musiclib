#pragma once

#include "engine/Config.h"
#include "engine/Envelope.h"
#include "engine/BaseWidth.h"
#include "engine/Filters.h"
#include "engine/Live.h"
#include "engine/Matrix.h"
#include "engine/Patch.h"
#include "engine/Wavetable.h"

#include <array>
#include <cstdint>

// Une voix : 4 operateurs a table calcules ensemble, echantillon par
// echantillon ; chaque case de la matrice lit la sortie de l'echantillon
// precedent de son operateur source (SPEC.md, « Calcul de la matrice »).
// Trois types de case : phase, anneau (fondu du direct vers cible x source)
// et sync (a chaque cycle de la source, la phase de la cible est ramenee
// vers zero d'une fraction egale a la profondeur).
namespace misstables
{
    class Voice
    {
    public:
        // Indice de modulation a profondeur 1, en cycles (2 cycles = 12,6 rad).
        static constexpr float maxIndex = 2.0f;

        // Coupure du passe-haut qui retire la tension continue d'un operateur
        // multiplie par lui-meme (anneau sur la diagonale).
        static constexpr double dcCutoff = 20.0;

        // Morphing spectral : nombre de blocs entre deux calculs du cycle d'un
        // operateur ; le fondu de l'ancien cycle au nouveau dure autant.
        static constexpr int morphBlocks = 1;

        // Niveau du cycle calcule pour le niveau lu `mip` a la cadence `rate`
        // (slice 27.D) : en x2 et x4 le cycle garde les harmoniques sous
        // 24 kHz, comme en x1, au lieu de la moitie de la cadence
        // surechantillonnee. Un niveau de plus par doublement de la cadence.
        // La lecture sans cycle calcule garde sa bande entiere.
        static int morphLevel(int mip, double rate)
        {
            int level = mip;
            for (double r = rate; r > 1.5 * sampleRate; r *= 0.5)
                ++level;
            return level < Wavetable::levels ? level : Wavetable::levels - 1;
        }

        Voice();

        void start(int note, float velocity, const Patch& patch, double rate, std::uint64_t age,
                   const Controls& controls = {});
        // Note liee (voice.mode LEGATO) : la voix prend la hauteur de note en
        // glissant depuis celle qu'elle joue, sans relancer ses enveloppes.
        // Velocite et accent restent ceux de la note qui a ouvert la phrase.
        void glideTo(int note);
        void release();
        void kill();
        // Une table va etre retiree de la banque (slice 12.B) : le cycle
        // calcule qui en venait est oublie, pour qu'une table lue plus tard a
        // la meme adresse ne passe pas pour deja calculee.
        void forgetTable(const Wavetable* table);
        void setPressure(float pressure) { pressure_ = pressure; }

        // Un bloc complet : la modulation avance de n echantillons, les routes
        // donnent les valeurs entendues, la matrice glisse vers la position
        // modulee de cette voix, puis la voix ecrit dans bus ses deux entrees
        // de filtre, le gain de son ampli et les reglages de ses filtres.
        // n <= VoiceBus::size.
        void process(VoiceBus& bus, int n, const Patch& patch, const Controls& controls);

        // Filtre pied / largeur (slice 24), sur les entrees de filtre de bus,
        // apres l'ajout de la source et avant les filtres a types. Sans effet
        // ni calcul a l'etat neutre (filter.base a 0, filter.width a 1). En
        // serie (parallel faux) l'entree 2 est versee dans l'entree 1.
        void shapeBand(VoiceBus& bus, int n, bool parallel);
        // Le meme filtre en POST (filter.bw, slice 24.D) : sur la sortie de la
        // voix rendue a part par la banque (outLeft, outRight), apres les
        // filtres a types et l'ampli.
        void shapeBandOut(VoiceBus& bus, int n);
        bool bandNeutral() const; // pied / largeur a l'etat neutre : rien a calculer

        // Les memes, sans filtres : les deux entrees, multipliees par l'ampli,
        // s'ajoutent a left et right. Pour les essais ; alloue, hors temps reel.
        void process(float* left, float* right, int n, const Patch& patch, const Controls& controls);

        // Ajoute n echantillons dans left et right avec les valeurs deja en
        // place, sans filtres ; la matrice glisse de from a to. Niveaux,
        // panoramiques et gain glissent sur le bloc vers leurs valeurs
        // courantes. Pour les essais ; alloue, hors temps reel.
        void render(float* left, float* right, int n, const MatrixState& from, const MatrixState& to);

        // Etat joue de la voix (slice 8.D) : etape et niveau de ses enveloppes,
        // phase de ses LFO, valeur apres modulation des reglages out.ids. Une
        // route rapide (LFO en bande audio) n'entre pas dans ces valeurs.
        void live(Live& out) const;

        bool active() const { return !amp_.idle(); }
        bool held() const { return active() && !amp_.releasing(); }
        int note() const { return note_; }
        std::uint64_t age() const { return age_; }
        // Hauteur jouee au dernier bloc, en Hz : note, glissement et voice.pitch
        // compris, sans le rapport des operateurs. 0 avant le premier bloc.
        double hertz() const { return hertz_; }
        // Sources de modulation lues au dernier bloc (source::Id) : les routes
        // vers les effets de la partie les relisent (slice 7.E).
        const std::array<float, source::count>& sources() const { return sources_; }
        // Cycles calcules (Wavetable::morph) depuis la construction de la
        // voix : mesure du banc (slice 27.A), sans effet sur le son.
        std::uint64_t morphCount() const { return morphCount_; }

    private:
        struct Operator
        {
            double phase = 0.0;
            double step = 0.0;
            float last = 0.0f;
            float before = 0.0f;
            float dcIn = 0.0f; // passe-haut de l'anneau sur la diagonale
            float dcOut = 0.0f;
            float level = 1.0f; // cibles du bloc
            float left = 0.7071f;
            float right = 0.7071f;
            float curLevel = 1.0f; // valeurs a la fin du bloc precedent
            float curLeft = 0.7071f;
            float curRight = 0.7071f;
            float share = 0.0f; // part envoyee au filtre 2
            float curShare = 0.0f;
            float position = 0.0f;
            int mip = 0;
            const Wavetable* table = nullptr;
            Adsr env;
            // Morphing spectral : le cycle entendu et le precedent, fondus sur
            // la duree d'une mise a jour.
            const Wavetable* morphTable = nullptr; // nul : rien de calcule
            float morphPosition = 0.0f;
            MorphOptions morphOptions;
            int morphLevel = 0;
            int morphSize = 0;
            int morphSizeBefore = 0;
            int morphHalf = 0;      // moitie du tampon qui tient le cycle entendu
            int morphRemaining = 0; // echantillons de fondu restants
            float morphMix = 1.0f;
            float morphStep = 0.0f;
            // Traitements par echantillon : dose a la fin du bloc precedent.
            std::array<float, proc::perOp> procAmount{};
        };

        struct Lfo
        {
            double phase = 0.0;
            double travelled = 0.0; // cycles parcourus depuis la note (ONE, HLF)
            double seconds = 0.0;   // temps depuis la note (fondu)
            float sampled = 0.0f;   // valeur prise a la note (HLD)
            float held = 0.0f; // valeur tenue de la forme random
            std::uint32_t seed = 0x9e3779b9u;
        };

        // Avance les sources de advance echantillons et applique les routes :
        // mod_ recoit les valeurs entendues.
        void modulate(const Patch& patch, const Controls& controls, int advance);
        // Fait fondre l'ecart du glissement sur n echantillons (voice.glide).
        void advanceGlide(int n);
        // Relit les parametres continus dans mod_.
        void update(const Patch& patch);
        // Le calcul : n echantillons ecrits dans les deux entrees de filtre
        // (in[0], in[1]) de chaque cote, et le gain de l'ampli dans amp.
        void renderInto(float* const* left, float* const* right, float* amp, int n, const MatrixState& from,
                        const MatrixState& to);
        // Avance un LFO de samples echantillons a la vitesse hz.
        void advanceLfo(int l, int samples, double hz, int mode);
        float lfoShape(int l, float phase) const;
        const std::array<StepList, numLfos>* steps_ = nullptr; // listes de pas du patch joue (forme step)
        float lfoValue(int l) const;

        // LFO en bande audio (SPEC.md, slice 3.C). Une route d'un LFO vers la
        // hauteur, un niveau ou une position de table est calculee a chaque
        // echantillon : le LFO laisse sa trace sur le bloc, et la route devient
        // une contribution rapide a une case (slot) au lieu d'entrer dans mod_.
        static constexpr int maxBlock = blockSize * maxOversampling;
        static constexpr int slotPitch = 0;                  // voice.pitch
        static constexpr int slotRatio = 1;                  // opN.ratio
        static constexpr int slotDetune = slotRatio + numOps;
        static constexpr int slotOpPitch = slotDetune + numOps; // opN.pitch
        static constexpr int slotLevel = slotOpPitch + numOps;
        static constexpr int slotPosition = slotLevel + numOps;
        static constexpr int slotGain = slotPosition + numOps; // amp.level
        static constexpr int slotCount = slotGain + 1;
        static int fastSlot(int dest); // -1 : destination calculee par bloc
        struct Fast { int slot; int lfo; float amount; };

        std::array<Fast, numRoutes> fast_{};
        int fastCount_ = 0;
        std::uint32_t fastSlots_ = 0; // un bit par case touchee
        int traceLen_ = 0;            // echantillons traces au dernier bloc
        std::array<std::array<float, maxBlock>, numLfos> trace_{};

        // Deux cycles par operateur, et l'espace de travail de la transformee.
        float* morphCycle(int o, int half) { return morphCycles_.data() + static_cast<std::size_t>(o * 2 + half) * (Wavetable::size + 1); }
        std::vector<float> morphCycles_;
        MorphWork morphWork_;
        std::uint64_t morphCount_ = 0;

        std::array<Operator, numOps> ops_;
        std::array<Adsr, numEnvs> envs_;
        std::array<Lfo, numLfos> lfos_;
        std::array<float, param::count> mod_{};
        std::array<float, source::count> sources_{};
        MatrixState heard_; // matrice de cette voix a la fin du bloc precedent
        float pressure_ = 0.0f;
        float curGain_ = 0.0f;
        Adsr amp_;
        double rate_ = sampleRate;
        float dcCoef_ = 0.0f;
        float gain_ = 0.0f;
        float velocity_ = 0.0f;
        float glide_ = 0.0f;      // ecart a la note visee, en demi-tons ; fond vers zero
        float accent_ = 0.0f;     // accent.amount si la note est accentuee, sinon 0
        float accentGain_ = 1.0f;
        std::array<VoiceBus::Setting, numFilters> filters_{};
        // Pied / largeur (slice 24) : un filtre par entree et par cote,
        // [entree][cote] ; en serie seule l'entree 0 sert.
        std::array<std::array<BaseWidth, 2>, numFilters> band_{};
        float bandBase_ = 0.0f;
        float bandWidth_ = 1.0f;
        bool bandIdle_ = true; // saute au bloc precedent : l'etat repart de zero a la reprise
        VoiceBus::Resonance resonance_{};
        VoiceBus::Source source_{};
        bool fresh_ = false;
        bool restart_ = false; // la note en cours a repris la voix pendant qu'elle sonnait
        int note_ = -1;
        std::uint64_t age_ = 0;
        double hertz_ = 0.0;
    };
}

#pragma once

#include "engine/Bus.h"
#include "engine/Config.h"
#include "engine/Decimator.h"
#include "engine/Effects.h"
#include "engine/Filters.h"
#include "engine/Patch.h"
#include "engine/Resonator.h"
#include "engine/Scope.h"
#include "engine/Source.h"
#include "engine/Voice.h"

#include "fx/Ceiling.h"
#include "fx/Reverb.h"

#include <array>
#include <cstdint>

// Le moteur : deux parties (slice 9), un reservoir de 16 voix qu'elles se
// partagent, modulation par voix, 2 filtres par voix calcules par groupes de
// 4 voix, effets de chaque partie (slices 7.B et 7.D), bus delay / reverbe
// commun (slice 7.C) et limiteur de sortie. Sans JUCE ni acces au materiel.
//
// Chaque partie a son patch, ses molettes, ses effets, son niveau et son
// panoramique. La partie 2 (rang 1) est eteinte tant qu'elle n'a pas recu de
// patch : le moteur rend alors exactement ce qu'il rendait a une partie. Les
// methodes sans rang de partie visent la partie 1 (rang 0).
namespace misstables
{
    class Synth
    {
    public:
        // Marge de sortie : 16 voix a plein niveau ne doivent pas ecreter d'office.
        static constexpr float headroom = 0.25f;

        // oversampling : 1, 2 ou 4 (toute autre valeur vaut 1).
        explicit Synth(int oversampling = 1);

        // Coupe les notes de la partie et lui donne ce patch. Charger un
        // patch dans la partie 2 l'allume. L'autre partie continue de sonner.
        // Le bus est choisi de nouveau entre les deux patchs (busOwner).
        void loadPatch(const Patch& patch) { loadPatch(0, patch); }
        void loadPatch(int part, const Patch& patch);
        // Eteint la partie 2 et coupe ses notes ; sans effet sur la partie 1.
        void clearPart(int part);
        bool partOn(int part) const { return valid(part) && parts_[static_cast<std::size_t>(part)].on; }

        // Valeur bornee a la plage du parametre ; indice hors table : sans effet.
        void setParam(int id, float value) { setParam(0, id, value); }
        void setParam(int part, int id, float value);
        float param(int id) const { return param(0, id); }
        float param(int part, int id) const;
        // Retrait d'une table de la banque (slice 12.B), a appeler quand le
        // moteur ne rend pas. usesTable : le patch d'une partie cite cet
        // indice. forgetTable : les voix oublient ce qu'elles en ont calcule.
        bool usesTable(int index) const;
        void forgetTable(const Wavetable* table);
        // Pas d'un LFO regle en jeu (slice 11.B) : id et valeur de
        // misstables::setStep (engine/Patch.h). Les voix qui sonnent lisent
        // la liste du patch de leur partie : le changement s'entend aussitot.
        // CC de jeu (ARBITRAGES.md, slice 29) : `raw` de 0 a 127, pose sur
        // toute la course du reglage. Macros (ccmap::isMacro), niveau d'une
        // case d'effet (ccmap::isCase ; case a OFF : ignore), puis la table
        // du patch (ccTargetOf). Un reglage continu rejoint la valeur en
        // ccmap::glideSamples ; un reglage a crans prend le cran le plus
        // proche, sans rampe. Un reglage du bus change le bus qui joue, pas
        // celui que porte un patch. Rien n'est garde au patch suivant.
        void controlChange(int part, int number, int raw);
        // Entree de la table de CC du patch de la partie, changee en jeu
        // (slice 29.D) : rang de 0 a ccmap::entries - 1, numero -1 = entree
        // liberee. Un patch sans table part de celle par defaut.
        void setCcEntry(int part, int index, int number, int target);
        void setStep(int id, float value) { setStep(0, id, value); }
        void setStep(int part, int id, float value);
        // Route reglee en jeu (ARBITRAGES.md, slice 8.H) : rang, source et
        // destination de misstables::setRoute (engine/Patch.h). Les voix
        // lisent les routes du patch de leur partie a chaque bloc.
        void setRoute(int route, int source, int dest) { setRoute(0, route, source, dest); }
        void setRoute(int part, int route, int source, int dest);
        // Case, sortie ou type d'une matrice (slice 8.G), regle de
        // misstables::setMatrix (engine/Patch.h). Les voix qui sonnent
        // l'entendent au bloc suivant.
        void setMatrix(int part, int slot, int id, float value);
        // La route de rang `route` du patch d'une partie ; libre hors bornes.
        Route route(int part, int route) const;

        // Niveau (0 a 1, 1 au depart) et panoramique (-1 a 1, 0 au depart)
        // d'une partie, apres ses effets. Le niveau vaut aussi pour ses envois
        // au bus. Hors du patch.
        void setLevel(int part, float value);
        void setPan(int part, float value);
        // Niveau du patch d'une partie, en dB (Patch::levelDb, slice 22.B) :
        // apres ses inserts et GAIN, avant le niveau de la partie. Il glisse
        // vers sa cible ; a 0 dB le signal n'est pas touche.
        void setPatchLevel(int part, float db);
        float level(int part) const { return valid(part) ? parts_[static_cast<std::size_t>(part)].level : 0.0f; }
        float pan(int part) const { return valid(part) ? parts_[static_cast<std::size_t>(part)].pan : 0.0f; }

        // Reglages du bus delay / reverbe (bus::Param), bornes a leur plage.
        // Slice 28.A : ils suivent le patch qui fait foi (busOwner), rechoisi a
        // chaque loadPatch et a clearPart ; aucun porteur : les defauts.
        // setBus ecrit aussi la retouche dans le patch qui fait foi ; sans
        // porteur, dans celui de `part`, qui le devient.
        void setBus(int id, float value, int part = 0);
        // Partie dont le patch regle le bus (0 ou 1), -1 : aucune.
        int busOwner() const;
        float bus(int id) const;
        // Vrai tant que le delay ou la reverbe du bus sonne.
        bool busRinging() const { return bus_.ringing(); }

        // voice.mode MONO ou LEGATO : une seule voix de la partie joue la
        // derniere note enfoncee ; la relacher rend la main a la precedente
        // encore tenue. velocity de 0 a 1. Reservoir plein : la voix relachee
        // la plus ancienne cede, sinon la plus ancienne tenue ; une partie ne
        // prend pas de voix a l'autre quand celle-ci n'en a plus que
        // partFloor. Une note pour une partie eteinte est ignoree.
        void noteOn(int note, float velocity) { noteOn(0, note, velocity); }
        void noteOn(int part, int note, float velocity);
        void noteOff(int note) { noteOff(0, note); }
        void noteOff(int part, int note);
        // Relache toutes les notes, des deux parties.
        void allNotesOff();
        void allNotesOff(int part);

        // Pression d'une note tenue, ou de toutes (pression de canal), de 0 a 1.
        void pressure(int note, float value) { pressure(0, note, value); }
        void pressure(int part, int note, float value);
        void channelPressure(float value) { channelPressure(0, value); }
        void channelPressure(int part, float value);
        // Molette de modulation (0 a 1) et de hauteur (-1 a 1) : des sources
        // de modulation, sans effet tant qu'aucune route ne les lit.
        void setWheel(float value) { setWheel(0, value); }
        void setWheel(int part, float value) { if (valid(part)) parts_[static_cast<std::size_t>(part)].controls.wheel = value; }
        void setBend(float value) { setBend(0, value); }
        void setBend(int part, float value) { if (valid(part)) parts_[static_cast<std::size_t>(part)].controls.bend = value; }
        // Tempo des LFO cales, en BPM (120 sans clock) ; commun aux parties.
        void setTempo(double bpm)
        {
            for (auto& part : parts_)
                part.controls.tempo = bpm < 30.0 ? 30.0 : (bpm > 300.0 ? 300.0 : bpm);
        }
        double tempo() const { return parts_[0].controls.tempo; }
        // Position de la clock, en tics (24 par noire) depuis le Start : GATE,
        // DROP et FLNG s'y calent (slice 7.D). Elle avance seule au tempo, a
        // 120 BPM sans clock ; l'hote la recale a chaque top.
        void setPosition(double tick) { position_ = tick; }
        double position() const { return position_; }
        // Seuil du calcul des LFO par echantillon, en Hz (voir Controls).
        void setFastLfoHz(double hz)
        {
            for (auto& part : parts_)
                part.controls.fastLfoHz = hz < 0.0 ? 0.0 : hz;
        }

        // Plafond de sortie (ARBITRAGES.md, slice 31.C). Ferme (le defaut) :
        // le limiteur au plein niveau, sans retard, la sortie du rendu hors
        // ligne. Ouvert : le plafond en crete vraie regle par bus.ceiling
        // (-6 dBFS par defaut) prend sa place, et la sortie est retardee de
        // fx::Ceiling::latency() echantillons. A poser avant de jouer.
        void setOutputCeiling(bool on) { ceilingOn_ = on; }
        bool outputCeiling() const { return ceilingOn_; }

        // frames <= blockSize (borne sinon). Ecrit left et right.
        void process(float* left, float* right, int frames);

        // Etat joue pour les dessins (slice 8.D). watch : le reglage suivi par
        // la case slot (0 a 7) de la page affichee ; -1 ou un rang hors de la
        // table : rien. live : l'etat de la derniere voix declenchee parmi
        // celles qui sonnent ; sans voix, sounding est faux et les valeurs
        // sont celles du patch. Du fil audio, sans allocation. part : la
        // partie regardee.
        void watch(int slot, int id);
        void live(Live& out, int part = 0) const;

        // Oscilloscope de sortie (slice 16.C) : une periode du son de la
        // partie, apres l'ampli et le resonateur, avant ses effets, son
        // niveau et le bus ; calee sur la derniere voix declenchee parmi
        // celles qui sonnent. Du fil audio, sans allocation.
        void scope(ScopeFrame& out, int part = 0) const;

        int activeVoices() const;
        // Voix qui sonnent pour cette partie.
        int activeVoices(int part) const;
        // Voix dont le resonateur sonne encore, note finie ou non.
        // Cycles calcules par toutes les voix depuis la construction (slice
        // 27.A) : le banc en tire le nombre de calculs par bloc.
        std::uint64_t morphCount() const;
        int ringingVoices() const { return parts_[0].resonators.ringing() + parts_[1].resonators.ringing(); }
        int oversampling() const { return factor_; }

    private:
        struct Held { int note; float velocity; };

        // Une partie : son patch et tout ce qui traite ses voix. Les banques
        // sont par partie, pour que deux patchs gardent chacun leurs types de
        // filtre, de source et de resonateur.
        struct Part
        {
            explicit Part(int factor) : left(factor), right(factor) {}

            bool on = false;
            Patch patch;
            Controls controls;
            // Notes tenues en MONO / LEGATO, de la plus ancienne a la derniere.
            std::array<Held, numVoices> stack{};
            int stackCount = 0;
            int lead = -1; // voix du jeu MONO / LEGATO ; -1 : aucune
            Sources sources;
            FilterBank filters;
            Resonators resonators;
            Decimator left;
            Decimator right;
            PartFx fx;
            // Sources des routes vers les effets : celles de la derniere note
            // jouee, tenues quand elle est finie ; molettes et macros en direct.
            std::array<float, source::count> fxSources{};
            std::array<float, efx::cases> fxShift{};
            // Routes vers un reglage de page d'effet (slice 26.C) : les
            // parametres de la partie, ces reglages deplaces par leurs routes.
            std::array<float, param::count> fxParams{};
            bool fxSettingsRouted = false;
            // Rampes des CC de jeu (slice 29.C) : reglages continus en route
            // vers la valeur recue.
            struct Glide
            {
                int id = -1; // -1 : libre
                float target = 0.0f;
                int left = 0; // echantillons restants
            };
            std::array<Glide, 32> glides{};
            float level = 1.0f;
            float pan = 0.0f;
            float patchGain = 1.0f;       // niveau du patch, lineaire : la cible
            float patchGainNow = 1.0f;    // ce qui s'applique, en route vers la cible
            std::array<float, blockSize> delaySend{};
            std::array<float, blockSize> reverbSend{};
            std::array<float, blockSize> chorusSend{};
            Scope scope;
        };

        static bool valid(int part) { return part >= 0 && part < numParts; }
        // Voix libre, sinon la voix qui cede ; elle passe a la partie.
        int allocate(int part);
        // Voix du jeu MONO / LEGATO de la partie : la sienne, sinon une prise au reservoir.
        int takeLead(int part);
        void noteOnMono(int part, int note, float velocity, bool legato);
        bool noteOffMono(int part, int note, bool legato); // faux : note inconnue de la pile
        // Routes vers fxN.value (slice 7.E) : fxShift recoit ce qu'elles
        // ajoutent a chaque case. Faux : aucune route ne vise une case.
        // Routes vers un reglage de page d'effet continu (slice 26.C,
        // fx.chor.rate, fx.dist.freq...) : fxSettingsRouted passe a vrai et
        // fxParams porte les parametres a donner aux effets, ces reglages
        // deplaces ; une frequence en Hz l'est en octaves, comme dans la voix.
        bool modulateFx(int part);
        // Voix, filtres, resonateur et effets d'une partie ; ecrit left, right
        // et les envois de la partie.
        void glide(Part& target, int id, float value);
        void advanceGlides(Part& target, int frames);
        void renderPart(int part, float* left, float* right, int frames, double ticksPerSample);

        int factor_;
        double rate_;
        std::array<Part, numParts> parts_;
        std::array<Voice, numVoices> voices_;
        std::array<int, numVoices> owner_{}; // partie de chaque voix
        std::array<VoiceBus, numVoices> buses_;
        std::uint64_t clock_ = 0;
        std::array<int, Live::cases> watched_{-1, -1, -1, -1, -1, -1, -1, -1};
        double position_ = 0.0;
        FxBus bus_;
        BusParams busParams_ = defaultBus();
        void chooseBus();
        std::array<float, blockSize> scratchLeft_{}; // sortie de la partie 2, avant le melange
        std::array<float, blockSize> scratchRight_{};
        fx::Limiter limiter_; // sans plafond : toujours en circuit, gain 1 sous le plein niveau
        fx::Ceiling ceiling_; // avec plafond (slice 31.C) : a la place du limiteur
        bool ceilingOn_ = false;
        std::array<float, blockSize * maxOversampling> bufferLeft_{};
        std::array<float, blockSize * maxOversampling> bufferRight_{};
    };
}

#pragma once

#include "engine/Bus.h"
#include "engine/Config.h"
#include "engine/Decimator.h"
#include "engine/Effects.h"
#include "engine/Filters.h"
#include "engine/Patch.h"
#include "engine/Resonator.h"
#include "engine/Source.h"
#include "engine/Voice.h"

#include "fx/Reverb.h"

#include <array>
#include <cstdint>

// Le moteur : une partie, un reservoir de 16 voix, modulation par voix,
// 2 filtres par voix calcules par groupes de 4 voix, effets de la partie
// (slices 7.B et 7.D), bus delay / reverbe (slice 7.C) et limiteur de sortie. Sans
// JUCE ni acces au materiel.
namespace misstables
{
    class Synth
    {
    public:
        // Marge de sortie : 16 voix a plein niveau ne doivent pas ecreter d'office.
        static constexpr float headroom = 0.25f;

        // oversampling : 1, 2 ou 4 (toute autre valeur vaut 1).
        explicit Synth(int oversampling = 1);

        void loadPatch(const Patch& patch);

        // Valeur bornee a la plage du parametre ; indice hors table : sans effet.
        void setParam(int id, float value);
        float param(int id) const;

        // Reglages du bus delay / reverbe (bus::Param), bornes a leur plage.
        // Ils sont au moteur : loadPatch ne les change que si le patch porte
        // un objet "bus".
        void setBus(int id, float value);
        float bus(int id) const;
        // Vrai tant que le delay ou la reverbe du bus sonne.
        bool busRinging() const { return bus_.ringing(); }

        // voice.mode MONO ou LEGATO : la voix 1 joue seule la derniere note
        // enfoncee ; la relacher rend la main a la precedente encore tenue.
        // velocity de 0 a 1. Reservoir plein : la voix relachee la plus ancienne
        // cede, sinon la plus ancienne tenue.
        void noteOn(int note, float velocity);
        void noteOff(int note);
        void allNotesOff();

        // Pression d'une note tenue, ou de toutes (pression de canal), de 0 a 1.
        void pressure(int note, float value);
        void channelPressure(float value);
        // Molette de modulation (0 a 1) et de hauteur (-1 a 1) : des sources
        // de modulation, sans effet tant qu'aucune route ne les lit.
        void setWheel(float value) { controls_.wheel = value; }
        void setBend(float value) { controls_.bend = value; }
        // Tempo des LFO cales, en BPM (120 sans clock).
        void setTempo(double bpm) { controls_.tempo = bpm < 30.0 ? 30.0 : (bpm > 300.0 ? 300.0 : bpm); }
        double tempo() const { return controls_.tempo; }
        // Position de la clock, en tics (24 par noire) depuis le Start : GATE,
        // DROP et FLNG s'y calent (slice 7.D). Elle avance seule au tempo, a
        // 120 BPM sans clock ; l'hote la recale a chaque top.
        void setPosition(double tick) { position_ = tick; }
        double position() const { return position_; }
        // Seuil du calcul des LFO par echantillon, en Hz (voir Controls).
        void setFastLfoHz(double hz) { controls_.fastLfoHz = hz < 0.0 ? 0.0 : hz; }

        // frames <= blockSize (borne sinon). Ecrit left et right.
        void process(float* left, float* right, int frames);

        // Etat joue pour les dessins (slice 8.D). watch : le reglage suivi par
        // la case slot (0 a 7) de la page affichee ; -1 ou un rang hors de la
        // table : rien. live : l'etat de la derniere voix declenchee parmi
        // celles qui sonnent ; sans voix, sounding est faux et les valeurs
        // sont celles du patch. Du fil audio, sans allocation.
        void watch(int slot, int id);
        void live(Live& out) const;

        int activeVoices() const;
        // Voix dont le resonateur sonne encore, note finie ou non.
        int ringingVoices() const { return resonators_.ringing(); }
        int oversampling() const { return factor_; }

    private:
        struct Held { int note; float velocity; };

        void noteOnMono(int note, float velocity, bool legato);
        bool noteOffMono(int note, bool legato); // faux : note inconnue de la pile
        // Routes vers fxN.value (slice 7.E) : fxShift_ recoit ce qu'elles
        // ajoutent a chaque case. Faux : aucune route ne vise une case.
        bool modulateFx();

        // Notes tenues en MONO / LEGATO, de la plus ancienne a la derniere.
        std::array<Held, numVoices> stack_{};
        int stackCount_ = 0;
        int factor_;
        double rate_;
        Patch patch_;
        Controls controls_;
        std::array<Voice, numVoices> voices_;
        std::array<VoiceBus, numVoices> buses_;
        Sources sources_;
        FilterBank filters_;
        Resonators resonators_;
        std::uint64_t clock_ = 0;
        std::array<int, Live::cases> watched_{-1, -1, -1, -1, -1, -1, -1, -1};
        double position_ = 0.0;
        Decimator left_;
        Decimator right_;
        PartFx fx_;
        // Sources des routes vers les effets : celles de la derniere note
        // jouee, tenues quand elle est finie ; molettes et macros en direct.
        std::array<float, source::count> fxSources_{};
        std::array<float, efx::cases> fxShift_{};
        FxBus bus_;
        BusParams busParams_ = defaultBus();
        std::array<float, blockSize> delaySend_{};
        std::array<float, blockSize> reverbSend_{};
        fx::Limiter limiter_; // toujours en circuit : gain 1 sous le plein niveau
        std::array<float, blockSize * maxOversampling> bufferLeft_{};
        std::array<float, blockSize * maxOversampling> bufferRight_{};
    };
}

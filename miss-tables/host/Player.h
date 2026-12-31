#pragma once

#include "engine/Patch.h"
#include "engine/Synth.h"
#include "host/ClockFollower.h"
#include "host/Parts.h"
#include "host/Queue.h" // libs/host/
#include "host/Sequence.h"

#include <atomic>

#include <array>
#include <bitset>
#include <cstdint>

// Ce qui relie un hote (app Mac, plus tard hote du Pi 5) au moteur, sans JUCE :
// les evenements de jeu, leur file vers le fil audio, et le rendu qui les pose
// a leur place dans le bloc.
namespace misstables::host
{
    struct Event
    {
        // param : un reglage change en jeu (slice 8.C), `note` = rang du
        // parametre, `velocity` = sa valeur. bus : de meme pour un reglage du
        // bus delay / reverbe (bus::Param, slice 8.E.2).
        // watch : la fenetre dit quel reglage une case de la page affichee
        // montre (slice 8.D), `note` = rang de la case (0 a 7), `velocity` =
        // rang du parametre (-1 : case vide).
        // step : un pas de LFO change en jeu (slice 11.B), `note` = son rang
        // (lfo::lengthId, lfo::stepId), `velocity` = nombre de pas ou demi-tons.
        // channel : le canal MIDI d'une partie change (slice 9.B), `part` = la
        // partie, `note` = son canal (1 a 16).
        // route : une route de modulation change en jeu (slice 8.H), `note` =
        // son rang (0 a 31), `velocity` = sa source (source::Id, -1 : route
        // liberee), `extra` = sa destination (rang d'un parametre continu).
        // La profondeur passe par param (routeN.depth).
        // cc : un CC de jeu recu sur le canal d'une partie (slice 29), `note` =
        // son numero, `velocity` = sa valeur brute, de 0 a 127. Le Player en
        // tire la partie, le moteur le reglage (Synth::controlChange).
        // ccEntry : une entree de la table de CC du patch change (slice
        // 29.D), `note` = son rang (0 a 15), `velocity` = le numero de CC
        // (-1 : entree liberee), `extra` = la cible (ccmap).
        // seqPress, seqPressure, seqRelease, seqView, seqLength : gestes des
        // pads de pas, page affichee et longueur, venus de mr-brain (slice
        // 33.B, host/Remote.h). `part` = la track (0 a 17), `note` = le pas
        // (0 a 127), la page (seqView) ou le nombre de pages (seqLength), `velocity` = la force ou la pression brute (0 a 127),
        // `extra` = la note du trig pose (seqPress).
        // seqLock : pad de pas tenu + encodeur (slice 33.D.2), `note` = rang du
        // parametre, `velocity` = la valeur verrouillee, `part` = -1. Track de
        // la DT2 (slice 33.G) : `part` = la track (0 a 15), `note` = le numero
        // de CC, `velocity` = sa valeur (0 a 127).
        // seqTrig : une case des pages `TRIG` ou `SETUP` tournee (33.C.2),
        // `note` = la case (seq::field), `velocity` = les crans, signes.
        // seqNote : note frappee au clavier pad de pas tenu, `part` = la
        // track, `note` = le pas, `velocity` = la note, `extra` = 1 si elle
        // remplace celles du pas.
        // seqRecOn, seqRecOff : note jouee puis relachee en enregistrement en
        // direct (slice 34.B), `part` = la track, `note` = la note,
        // `velocity` = la force (1 a 127).
        // seqRecPressure (34.A) : `part` = la track, `note` = la note,
        // `velocity` = la pression (0 a 127). seqSwing (34.C) : `note` = le
        // swing, de 50 a 75. metronome (slice 36) : `note` = 1 en service.
        // seqShift (slice 35) : `part` = la track, `note` = la page,
        // `velocity` = 1 a droite, 0 a gauche.
        // stop, resume : Stop (0xFC) et Continue (0xFB) du transport, pour le
        // sequenceur `SEQ` (slice 33.A).
        enum class Kind { noteOn, noteOff, allNotesOff, pressure, channelPressure, wheel, bend, clock, param, start, bus, watch, channel, step, route, matrix, level, cc, ccEntry, stop, resume, seqPress, seqPressure, seqRelease, seqView, seqLength, seqCopyStep, seqCopyPage, seqCopyTrack, seqClear, seqWrite, seqLock, seqSpeed, seqSteps, seqFill, seqTrig, seqNote, seqMute, seqRecOn, seqRecOff, seqShift, seqRecPressure, seqSwing, metronome };
        Kind kind = Kind::allNotesOff;
        int note = 0;
        float velocity = 0.0f; // de 0 a 1 ; valeur pour pression et molettes (hauteur : -1 a 1)
        double timeMs = 0.0;   // instant d'arrivee, sur l'horloge de nowMs
        // Canal MIDI du message, de 1 a 16 : le Player en tire la partie.
        // 0 : l'evenement vient de l'hote (fenetre, clavier dessine) et vise
        // `part`.
        int channel = 0;
        int part = 0;
        // matrix (slice 8.G) : `note` = rang de mtx (engine/Matrix.h),
        // `velocity` = sa valeur, `extra` = l'emplacement (0 a 7).
        int extra = 0; // second entier d'un evenement route ou matrix
        // seqCopyStep, seqCopyPage, seqCopyTrack, seqClear, seqWrite (slice
        // 33.E) : les champs de remote::SeqRequest, `note` = step, `velocity`
        // = value, `extra` = note, `extra2` = extra.
        int extra2 = 0;
    };

    using EventQueue = ::host::SpscQueue<Event, 1024>;

    // Horloge monotone commune aux fils qui datent et au fil audio.
    double nowMs() noexcept;

    // Un message MIDI de canal vers un evenement, qui garde son canal. Tous
    // les canaux sont ecoutes. Note on de velocite 0 = note off ;
    // CC 120 et 123 = tout relacher. Pression par note et de canal, molette de
    // modulation (CC 1) et de hauteur : sources de modulation du patch.
    // CC de jeu (slice 29, ccmap::known) : 70 a 77 macros, 80 a 87 cases
    // d'effets, 20 a 31 et 102 a 119 table du patch.
    // Clock MIDI (0xF8) : mesure du tempo par le Player. Start (0xFA) : la
    // position de la clock repart de 0 (slice 7.D). Stop (0xFC) et Continue
    // (0xFB) : arret et reprise du sequenceur `SEQ` (slice 33.A).
    // Faux : message ignore, out inchange.
    bool fromMidi(std::uint8_t status, std::uint8_t data1, std::uint8_t data2, double timeMs, Event& out) noexcept;

    // Rendu d'un bloc de l'hote, de taille quelconque, par tranches de
    // blockSize au plus.
    class Player
    {
    public:
        // Les evenements dates a partir de fromMs sont joues a leur place :
        // (timeMs - fromMs) * 48 echantillons. Plus anciens : au debut du bloc.
        // Au-dela du bloc : gardes pour l'appel suivant. L'hote passe en fromMs
        // l'instant de son rappel precedent : chaque note est retardee d'un bloc
        // de l'hote, toutes du meme retard.
        void render(Synth& synth, EventQueue& queue, float* left, float* right, int frames, double fromMs) noexcept;

        // Tempo mesure sur la clock MIDI : 24 tops par noire, par le suiveur de
        // libs/host/ClockFollower.h (droite de regression sur 4 mesures, reprise
        // courte a un saut de tempo) : la gigue de l'emetteur ne fait pas osciller
        // le tempo ni la position.
        // Sans top depuis 2 s, retour a 120 BPM.
        // Position (slice 7.D) : les tops sont comptes depuis le Start (0xFA),
        // le top qui suit le Start porte la position 0. Chaque top recale la
        // position du moteur, qui avance seule entre deux tops. Clock prise en
        // route, sans Start : le compte part du tic entier le plus proche de
        // la position du moteur.
        static constexpr double clockTimeoutMs = 2000.0;

        // Canal vers partie (slice 9.B) : un message sur le canal de la partie
        // 2 va a la partie 2 si elle est allumee ; tout autre canal, et tous
        // les canaux tant qu'elle est eteinte, vont a la partie 1. Un
        // relachement ou une pression de note suit la partie qui a recu
        // l'enfoncement, meme si la partie 2 s'est allumee ou eteinte, ou si
        // son canal a change, entre-temps. Un « tout relacher » (CC 120 ou
        // 123) ne relache que la partie de son canal ; venu de l'hote
        // (canal 0), les deux.
        // setChannel : du fil audio seulement ; un autre fil passe par un
        // evenement Kind::channel. Canal hors de 1 a 16 : sans effet.
        void setChannel(int part, int channel) noexcept;
        int channel(int part) const noexcept { return part >= 0 && part < numParts ? channels_[static_cast<std::size_t>(part)] : 0; }

        // Sequenceur `SEQ` (ARBITRAGES.md, slice 33.A) : les sequences des deux
        // parties sont jouees dans le rendu, chaque pas pose a son
        // echantillon sur la position de la clock. Start : le top qui suit
        // porte le pas 1 ; Stop relache les notes des sequences, pas celles du
        // clavier ; Continue reprend au pas de l'arret. Sans Start, rien ne
        // joue. setSequences : du fil audio, ou sous le verrou qui l'ecarte.
        void setSequences(const seq::Set& set) noexcept { sequencer_.load(set); }
        const seq::Sequencer& sequencer() const noexcept { return sequencer_; }
        // Un patch vient d'etre charge dans la partie (33.D) : les verrous en
        // cours ne rendront pas les valeurs de l'ancien. Comme setSequences :
        // du fil audio, ou sous le verrou qui l'ecarte.
        void forgetLocks(int part) noexcept { sequencer_.forget(part); }

        // Notes et CC des sequences des tracks de la DT2 (slice 33.G), dates :
        // le fil audio les empile, l'hote les depile (un seul fil lecteur) et
        // les envoie a `dueMs` sur son port, ou mr-brain les relaie.
        struct Relay
        {
            enum class Kind : std::uint8_t { noteOff, noteOn, cc, free }; // free : le verrou d'un CC cesse
            Kind kind = Kind::noteOff;
            std::uint8_t track = 0; // de 0 a 15
            std::uint8_t data1 = 0; // note ou numero de CC
            std::uint8_t data2 = 0; // velocite ou valeur
            double dueMs = 0.0;     // horloge des evenements (celle de `fromMs`)
        };
        bool popRelay(Relay& out) noexcept
        {
            const auto tail = relayTail_.load(std::memory_order_relaxed);
            if (tail == relayHead_.load(std::memory_order_acquire))
                return false;
            out = relays_[tail % relays_.size()];
            relayTail_.store(tail + 1, std::memory_order_release);
            return true;
        }

    private:
        // Ce que le sequenceur joue : les parties au moteur, les tracks de la DT2 a la file.
        struct SeqSink
        {
            Synth& synth;
            Player& player;
            void noteOn(int part, int note, float velocity) noexcept { synth.noteOn(part, note, velocity); }
            void noteOff(int part, int note) noexcept { synth.noteOff(part, note); }
            void pressure(int part, int note, float value) noexcept { synth.pressure(part, note, value); }
            float param(int part, int id) const noexcept { return synth.param(part, id); }
            void setParam(int part, int id, float value) noexcept { synth.setParam(part, id, value); }
            void trackOn(int track, int note, int velocity) noexcept { player.relay(Relay::Kind::noteOn, track, note, velocity); }
            void trackOff(int track, int note) noexcept { player.relay(Relay::Kind::noteOff, track, note, 0); }
            void trackCc(int track, int cc, int value) noexcept { player.relay(Relay::Kind::cc, track, cc, value); }
            void trackFree(int track, int cc) noexcept { player.relay(Relay::Kind::free, track, cc, 0); }
        };
        // File pleine (hote arrete) : le message est perdu.
        void relay(Relay::Kind kind, int track, int data1, int data2) noexcept
        {
            const auto head = relayHead_.load(std::memory_order_relaxed);
            if (head - relayTail_.load(std::memory_order_acquire) >= relays_.size())
                return;
            relays_[head % relays_.size()] = {kind, static_cast<std::uint8_t>(track), static_cast<std::uint8_t>(data1 & 0x7f),
                                              static_cast<std::uint8_t>(data2 < 0 ? 0 : data2 > 127 ? 127 : data2), relayMs_};
            relayHead_.store(head + 1, std::memory_order_release);
        }
        std::array<Relay, 256> relays_{};
        std::atomic<std::uint32_t> relayHead_{0};
        std::atomic<std::uint32_t> relayTail_{0};
        double relayMs_ = 0.0; // instant de la tranche en cours de rendu

        void onClock(Synth& synth, double timeMs) noexcept;
        int partOf(const Synth& synth, const Event& e) const noexcept;
        void apply(Synth& synth, const Event& e) noexcept;

        std::array<int, numParts> channels_ = defaultChannels;
        // Notes enfoncees parties a la partie 2, par canal (rang 0 a 15).
        std::array<std::bitset<128>, 16> toSecond_{};

        double lastClockMs_ = -1.0;
        ::host::ClockFollower follower_; // tempo : droite de regression sur les derniers tops
        std::int64_t ticks_ = 0; // rang du prochain top
        bool started_ = false;   // Start recu, top 0 attendu
        seq::Sequencer sequencer_;
        // Metronome (slice 36) : un clic par temps tant que la lecture tourne,
        // ajoute a la sortie apres les parties et leurs effets.
        void click(const Synth& synth, double before, float* left, float* right, int frames) noexcept;
        bool metronome_ = false;
        std::int64_t clickBeat_ = -1; // dernier temps clique ; -1 : aucun depuis le Start
        int clickLeft_ = 0;           // echantillons du clic en cours qui restent
        double clickPhase_ = 0.0, clickStep_ = 0.0;
        Event pending_{};
        bool hasPending_ = false;
    };
}

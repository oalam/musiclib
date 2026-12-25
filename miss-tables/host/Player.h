#pragma once

#include "engine/Synth.h"
#include "host/ClockFollower.h"
#include "host/Queue.h" // libs/host/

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
        enum class Kind { noteOn, noteOff, allNotesOff, pressure, channelPressure, wheel, bend, clock, param, start, bus, watch };
        Kind kind = Kind::allNotesOff;
        int note = 0;
        float velocity = 0.0f; // de 0 a 1 ; valeur pour pression et molettes (hauteur : -1 a 1)
        double timeMs = 0.0;   // instant d'arrivee, sur l'horloge de nowMs
    };

    using EventQueue = ::host::SpscQueue<Event, 1024>;

    // Horloge monotone commune aux fils qui datent et au fil audio.
    double nowMs() noexcept;

    // Un message MIDI de canal vers un evenement. Tous les canaux sont ecoutes
    // (une seule partie en slice 1.B). Note on de velocite 0 = note off ;
    // CC 120 et 123 = tout relacher. Pression par note et de canal, molette de
    // modulation (CC 1) et de hauteur : sources de modulation du patch.
    // Clock MIDI (0xF8) : mesure du tempo par le Player. Start (0xFA) : la
    // position de la clock repart de 0 (slice 7.D).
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

    private:
        void onClock(Synth& synth, double timeMs) noexcept;

        double lastClockMs_ = -1.0;
        ::host::ClockFollower follower_; // tempo : droite de regression sur les derniers tops
        std::int64_t ticks_ = 0; // rang du prochain top
        bool started_ = false;   // Start recu, top 0 attendu
        Event pending_{};
        bool hasPending_ = false;
    };
}

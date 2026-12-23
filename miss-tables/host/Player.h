#pragma once

#include "engine/Synth.h"
#include "host/Queue.h" // libs/host/

#include <cstdint>

// Ce qui relie un hote (app Mac, plus tard hote du Pi 5) au moteur, sans JUCE :
// les evenements de jeu, leur file vers le fil audio, et le rendu qui les pose
// a leur place dans le bloc.
namespace misstables::host
{
    struct Event
    {
        enum class Kind { noteOn, noteOff, allNotesOff, pressure, channelPressure, wheel, bend };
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

    private:
        Event pending_{};
        bool hasPending_ = false;
    };
}

#pragma once

#include "engine/ClockFollower.h"

#include <array>
#include <cstdint>
#include <vector>

namespace mrtrackz
{

/** Etat lu par l'ecran. */
struct Status
{
    double bpm = 0.0;          // 0 : pas de tempo
    bool clockRunning = false;
    bool countedFromStart = false;
    int lengthBars = 2;        // longueur de la prochaine capture
    bool loop = false;         // une boucle est figee
    int loopBars = 0;          // longueur de la boucle figee
    bool recapturePending = false;
    int fader = 0;             // 0 = butee A, faderSteps = butee B
    int faderSteps = 16;
};

/** Moteur de la boite : memoire tournante, capture, boucle, fondu.

    Sans JUCE ni libDaisy, sans allocation apres `prepare`. Toutes les
    methodes hors `prepare` s'appellent du thread audio : l'hote y fait
    entrer la clock et les commandes par une file sans verrou.

    Slice 1 : la boucle joue au tempo de sa capture, sans etirement ni effet. */
class Engine final
{
public:
    static constexpr int faderSteps = 16;        // crans de l'encodeur maitre pour la course (question 18)
    static constexpr int barsInMemory = 5;       // 4 mesures capturees + la mesure en cours
    static constexpr double spliceSeconds = 0.005; // fondu du point de bouclage et des remplacements
    static constexpr double gainSeconds = 0.010;   // lissage du fondu entre deux crans

    /** Hors thread audio. `slowestBpm` dimensionne la memoire tournante. */
    void prepare (double sampleRate, double slowestBpm = 120.0);

    void clockStart() noexcept { clock.start(); }
    void clockStop() noexcept { clock.stop(); }
    void clockContinue() noexcept { clock.resume(); }
    /** `samplePos` : instant du tic dans le temps du moteur (cf. `now`). */
    void clockTick (double samplePos) noexcept;

    /** Control Change de la table (Messages.h). SHIFT, crans et butees sont interpretes ici. */
    void control (int controller, int value) noexcept;

    /** Les sorties peuvent etre les entrees (traitement en place). */
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept;

    /** Echantillons traites depuis `prepare` : l'instant du debut du prochain bloc. */
    std::int64_t now() const noexcept { return written; }

    Status status() const noexcept;
    const ClockFollower& clockFollower() const noexcept { return clock; }

private:
    struct Voice
    {
        std::vector<float> left, right;
        int length = 0;
        int pos = 0;
        bool active = false;
    };

    void moveFader (int steps) noexcept;
    void pressCapture() noexcept;
    /** Fige les `bars` mesures qui s'achevent a la barre `barPos`. */
    bool capture (std::int64_t barPos) noexcept;
    void release() noexcept;

    ClockFollower clock;
    double rate = 48000.0;

    std::vector<float> ringL, ringR;
    std::int64_t written = 0;

    std::array<Voice, 2> voices;
    int current = 0;
    int splice = 0;        // longueur des fondus courts, en echantillons
    int switchLeft = 0;    // echantillons restants du fondu entre l'ancienne voix et la nouvelle

    bool hasLoop = false;
    int loopBars = 0;
    bool recapturePending = false;

    int lengthIndex = 1;   // dans {1, 2, 4}
    int fader = 0;
    bool shiftHeld = false;

    float gainA = 1.0f, gainB = 0.0f;
    float targetA = 1.0f, targetB = 0.0f;
    float gainCoeff = 0.0f;
};

} // namespace mrtrackz

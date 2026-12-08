#pragma once

#include "engine/Params.h"

#include <array>

namespace mrtrackz
{

/** Filtre a variable d'etat (forme trapezoidale), un canal. */
class Svf final
{
public:
    void reset() noexcept { ic1 = ic2 = 0.0f; }
    void set (double cutoffHz, double q, double sampleRate) noexcept;
    float lowPass (float x) noexcept { step (x); return v2; }
    float highPass (float x) noexcept { step (x); return x - k * v1 - v2; }

private:
    void step (float x) noexcept
    {
        const float v3 = x - ic2;
        v1 = a1 * ic1 + a2 * v3;
        v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
    }

    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.0f;
    float ic1 = 0.0f, ic2 = 0.0f, v1 = 0.0f, v2 = 0.0f;
};

/** Effets de la boucle (slice 3.A : LOFI, FILT, KILL ; le direct n'y passe jamais).

    Chaine : LOFI -> FILT -> KILL. Un parametre au neutre met son effet hors
    circuit : la boucle sort alors intacte, echantillon par echantillon. Les
    valeurs sont lissees, puis les coefficients recalcules toutes les
    `controlInterval` echantillons, pour tourner un encodeur sans bruit. */
class LoopFx final
{
public:
    static constexpr int controlInterval = 16;
    static constexpr double smoothingSeconds = 0.015;
    static constexpr double resonance = 0.2; // resonance du filtre, au menu en 3.D

    void prepare (double sampleRate) noexcept;
    void setTargets (const ParamValues& newTargets) noexcept { targets = newTargets; }
    void process (float& left, float& right) noexcept;

private:
    void update() noexcept;

    double rate = 48000.0;
    float smoothing = 1.0f;
    int countdown = 0;
    ParamValues targets {}, values {};

    // LOFI : saturation chaude sur la premiere moitie de la course, destruction sur la seconde
    float drive = 0.0f, driveNorm = 1.0f, clipMix = 0.0f, makeup = 1.0f;
    float levels = 2048.0f, holdStep = 1.0f, holdPhase = 1.0f;
    float heldL = 0.0f, heldR = 0.0f;
    std::array<Svf, 2> lofiPre, lofiPost; // avant et apres la reduction de frequence, contre le repliement
    bool lofiOn = false, crushOn = false;

    // FILT : passe-bas a gauche, passe-haut a droite
    std::array<Svf, 2> filter;
    int filterMode = 0; // -1 passe-bas, 0 hors circuit, 1 passe-haut

    // KILL : passe-haut 24 dB, deux cellules par canal
    std::array<Svf, 4> kill;
    bool killOn = false;
};

} // namespace mrtrackz

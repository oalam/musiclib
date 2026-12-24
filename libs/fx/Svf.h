#pragma once

#include <cmath>

// Effets partages par miss-track et miss-tables (SPEC.md de miss-tables,
// « Slice 7 : effets »). Une classe par effet, toutes de la meme forme :
// `prepare (sampleRate)` alloue, hors fil audio ; `update (...)` recoit les
// valeurs jouees (de 0 a 1, Hz, tics) et refait les coefficients, a la cadence
// de controle de l'appelant ; `process (left, right)` traite un echantillon.
// Aucune dependance hors de la bibliotheque standard, aucune allocation hors
// de `prepare`.
namespace fx
{

inline constexpr double pi = 3.14159265358979323846;

/** De `from` a `to` en parts egales d'octave, pour `x` de 0 a 1. */
inline double sweep (double from, double to, double x) noexcept { return from * std::pow (to / from, x); }

/** Filtre a variable d'etat (forme trapezoidale), un canal. */
class Svf final
{
public:
    void reset() noexcept { ic1 = ic2 = 0.0f; }
    void set (double cutoffHz, double q, double sampleRate) noexcept;
    float lowPass (float x) noexcept { step (x); return v2; }
    float bandPass (float x) noexcept { step (x); return k * v1; } // gain 1 a la coupure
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

} // namespace fx

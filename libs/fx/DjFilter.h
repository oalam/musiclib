#pragma once

#include "fx/Svf.h"

#include <array>

namespace fx
{

/** FILT : 12 dB, passe-bas de 20 kHz a 80 Hz a gauche de la course, passe-haut de 20 Hz a 8 kHz
    a droite. */
class DjFilter final
{
public:
    void prepare (double sampleRate) noexcept { *this = DjFilter(); rate = sampleRate; }
    /** `amount` de -1 a 1 ; 0 : hors circuit. `resonance` de 0 a 1. */
    void update (float amount, double resonance) noexcept;
    /** -1 passe-bas, 0 hors circuit, 1 passe-haut. */
    int mode() const noexcept { return filterMode; }
    void process (float& left, float& right) noexcept
    {
        if (filterMode < 0)
        {
            left = filter[0].lowPass (left);
            right = filter[1].lowPass (right);
        }
        else if (filterMode > 0)
        {
            left = filter[0].highPass (left);
            right = filter[1].highPass (right);
        }
    }

private:
    double rate = 48000.0;
    std::array<Svf, 2> filter;
    int filterMode = 0;
};

/** KILL : passe-haut 24 dB (Butterworth, deux cellules par canal), de 20 a 250 Hz. */
class Kill final
{
public:
    void prepare (double sampleRate) noexcept { *this = Kill(); rate = sampleRate; }
    /** `amount` de 0 a 1 ; 0 : hors circuit. */
    void update (float amount) noexcept;
    bool on() const noexcept { return killOn; }
    void process (float& left, float& right) noexcept
    {
        if (killOn)
        {
            left = kill[2].highPass (kill[0].highPass (left));
            right = kill[3].highPass (kill[1].highPass (right));
        }
    }

private:
    double rate = 48000.0;
    std::array<Svf, 4> kill;
    bool killOn = false;
};

} // namespace fx

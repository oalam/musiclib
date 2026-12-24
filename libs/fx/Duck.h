#pragma once

#include "fx/Svf.h"

namespace fx
{

namespace duck
{
    inline constexpr double fastMs = 60.0, slowMs = 600.0; // second : temps de retour
}

/** DUCK : le signal s'efface sous le grave d'un autre (le direct, dans miss-track). */
class Duck final
{
public:
    static constexpr float depth = 2.763f;      // a fond : - 24 dB (24 / 20 * ln 10)
    static constexpr float reference = 0.25f;   // grave ecoute a - 12 dBFS : effacement complet
    static constexpr double bandHz = 120.0;     // n'ecoute que le grave
    static constexpr double attackSeconds = 0.002;

    void prepare (double sampleRate) noexcept;
    /** `amount` de 0 a 1 ; `back` de 0 a 1 : retour de 60 a 600 ms, compte a 95 % (3 constantes de temps). */
    void update (float amount, float back) noexcept;
    bool on() const noexcept { return duckOn; }
    /** Gain applique a l'instant (1 hors circuit). */
    float gain() const noexcept;
    /** `key` : le signal ecoute, en mono. */
    void process (float& left, float& right, float key) noexcept;

private:
    double rate = 48000.0;
    Svf duckBand;
    bool duckOn = false;
    float duckEnv = 0.0f, duckAmount = 0.0f, duckAttack = 1.0f, duckRelease = 1.0f;
};

} // namespace fx

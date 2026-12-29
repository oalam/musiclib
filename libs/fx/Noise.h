#pragma once

#include "fx/Svf.h"

#include <array>
#include <cstdint>

namespace fx
{

namespace noise
{
    enum Type { white = 0, pink, up, down, high, band, crush, dust, types }; // second : la forme
    inline constexpr std::array<const char*, types> names { "WHT", "PNK", "UP", "DOWN", "HP", "BP", "CRSH", "DUST" };
    inline constexpr float peak = 0.5f;                       // niveau a 100 % : - 6 dBFS en crete
    inline constexpr double lowHz = 200.0, highHz = 12000.0;  // course de la coupure (UP, DOWN, HP)
    inline constexpr double bandHighHz = 8000.0;              // BP : de 200 Hz a 8 kHz
    inline constexpr double riseDb = 18.0;                    // formes filtrees : le niveau monte de - 18 dB a 0 dB
    inline constexpr float fadeIn = 0.05f;                    // debut de course : le souffle entre sans saut
    inline constexpr double crushLowHz = 200.0;               // CRSH : cadence des paliers, de 200 Hz a celle des echantillons
    inline constexpr double dustLow = 0.0005;                 // DUST : part des echantillons qui claquent, de 0,05 % a tous
}

/** NOISE : souffle ajoute au signal. Sa valeur est la position de la variation, le second la
    forme. WHT et PNK : le niveau seul. UP, DOWN, HP, BP : un filtre resonant qui se deplace en
    parts egales d'octave, niveau de - 18 dB a 0 dB. CRSH : des paliers de plus en plus courts.
    DUST : des claquements de plus en plus serres. Deux bruits sans lien, gauche et droite. */
class Noise final
{
public:
    void prepare (double sampleRate) noexcept { *this = Noise(); rate = sampleRate; }
    /** Niveau du souffle, de 0 a 1 (1 : - 6 dBFS en crete), et resonance de ses filtres. */
    void setLevel (float level) noexcept { noiseAmount = level; }
    void setQ (double q) noexcept { noiseQ = q; }
    /** Bornes de la course de la coupure, en Hz (UP, DOWN, HP ; le bas vaut aussi pour BP), et
        montee du niveau des formes filtrees, en dB (miss-tables, slice 26 : `fx.noise.low`,
        `fx.noise.high`, `fx.noise.rise`). Remis a leur defaut par `prepare`. */
    void setRange (double lowHz, double highHz) noexcept { noiseLow = lowHz; noiseHigh = highHz; }
    void setRise (double db) noexcept { noiseRise = db; }
    /** Duree minimum de la montee, en tics pour toute la course ; 0 : la position suit sa valeur
        aussitot. Elle redescend toujours aussitot. Sans tempo connu, pas de limite. */
    void setTicks (int ticks) noexcept { noiseTicks = ticks; }
    /** Le tirage repart de sa graine et la montee du bas : un souffle reproductible. */
    void restart() noexcept;
    /** `wanted` de 0 a 1 ; 0 : hors circuit. `interval` : echantillons entre deux appels. */
    void update (float wanted, int type, bool timed, double samplesPerTick, int interval) noexcept;
    bool on() const noexcept { return noiseOn; }
    /** Position du souffle a l'instant, de 0 a 1. */
    float position() const noexcept { return noisePos; }
    void process (float& left, float& right) noexcept;

private:
    static constexpr std::uint32_t noiseSeedL = 0x2545f491u, noiseSeedR = 0x85ebca6bu;
    static constexpr float pinkScale = 0.16f; // bruit rose : facteur pose pour une crete entre 0,7 et 1 fois celle du blanc (test sur 10 s), bornee ensuite
    struct NoiseVoice
    {
        explicit NoiseVoice (std::uint32_t seed) noexcept : state (seed) {}
        std::uint32_t state = 1;
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
        float held = 0.0f, phase = 1.0f; // CRSH : palier tenu
        Svf sweep;
    };
    double rate = 48000.0;
    std::array<NoiseVoice, 2> noiseVoices { NoiseVoice { noiseSeedL }, NoiseVoice { noiseSeedR } };
    bool noiseOn = false;
    int noiseType = noise::up;
    double noiseQ = 4.0, noiseLow = noise::lowHz, noiseHigh = noise::highHz, noiseRise = noise::riseDb;
    float noiseAmount = 1.0f, noiseLevel = 0.0f;
    int noiseTicks = 0;
    float noisePos = 0.0f;
    float noiseStep = 1.0f;    // CRSH : part d'un palier par echantillon
    float noiseDensity = 1.0f; // DUST : part des echantillons qui claquent
};

} // namespace fx

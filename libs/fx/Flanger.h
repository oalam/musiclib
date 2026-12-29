#pragma once

#include <array>
#include <cmath>
#include <vector>

namespace fx
{

namespace flanger
{
    inline constexpr int rates = 6; // second : un aller-retour en 8, 4, 2, 1 mesures, puis 1/2, 1/4 de mesure
    inline constexpr std::array<int, rates> ticks { 768, 384, 192, 96, 48, 24 };
    inline constexpr std::array<const char*, rates> names { "8B", "4B", "2B", "1B", "1/2", "1/4" };
    inline constexpr double longMs = 6.0, shortMs = 0.3; // retard a l'origine, et a la moitie du balayage
    inline constexpr float mix = 0.5f;                   // a fond : moitie sec, moitie retarde

    /** Avancee du balayage, de 0 (retard long, a l'origine et a la fin) a 1 (retard court, a la
        moitie), pour `tick` tics comptes depuis l'origine et un balayage de `period` tics. */
    inline double sweep (double tick, int period) noexcept
    {
        const double turns = tick / (double) period;
        const double p = turns - std::floor (turns);
        return p < 0.5 ? 2.0 * p : 2.0 - 2.0 * p;
    }
    /** Retard, en ms, pour une avancee `x` du balayage : de 6 a 0,3 ms en parts egales d'octave. */
    inline double delayMs (double x) noexcept { return longMs * std::pow (shortMs / longMs, x); }
}

/** FLNG : une ligne a retard courte par canal, meme retard des deux cotes (sommable en mono) ; le
    retard balaie en triangle depuis l'origine, cale sur la clock. Sans tempo, hors circuit. Sa
    valeur dose la part du signal retarde (de 0 a 50 %) et la reinjection. La reinjection passe par
    un passe-haut a 150 Hz : sans lui, le grave sous la premiere dent monterait de
    1 / (1 - reinjection), + 15 dB a 90 %. */
class Flanger final
{
public:
    static constexpr float defaultFeedback = 0.6f;
    static constexpr double feedbackHz = 150.0; // la reinjection ne reprend que ce qui est au-dessus : le grave ne monte pas
    static constexpr float glide = 0.05f; // le retard rejoint sa cible en 20 echantillons environ : pas de clic si la clock se recale

    void prepare (double sampleRate);
    /** Reinjection quand l'effet est a fond, de 0 a 0,9. */
    void setFeedback (float amount) noexcept { flngFeedbackMax = amount; }
    /** Retard a l'origine et a la moitie du balayage, en ms, 10 ms au plus (miss-tables, slice 26 :
        `fx.flng.long`, `fx.flng.short`) ; part du signal retarde a fond de course (`fx.flng.mix`) ;
        frequence, en Hz, au-dessus de laquelle la reinjection reprend le signal (`fx.flng.hpf`).
        Remis a leur defaut par `prepare`. */
    void setDelays (double longMs, double shortMs) noexcept { flngLong = longMs; flngShort = shortMs; }
    void setMix (float part) noexcept { flngMix = part; }
    void setFeedbackHz (double hz) noexcept;
    /** Origine du balayage, en tics de la clock : retard long. */
    void setOrigin (double tick) noexcept { motionOrigin = tick; }
    /** `amount` de 0 a 1 ; 0 : hors circuit. `period` : duree d'un aller-retour, en tics. */
    void update (bool timed, float amount, int period) noexcept;
    bool on() const noexcept { return flngOn; }
    void process (float& left, float& right, double clockTick) noexcept;

private:
    double rate = 48000.0;
    std::vector<float> flngL, flngR;
    int flngWrite = 0, flngPeriod = 384;
    bool flngOn = false;
    double motionOrigin = 0.0, flngLength = 0.0;
    double flngLong = flanger::longMs, flngShort = flanger::shortMs, flngHz = feedbackHz;
    float flngMix = flanger::mix;
    float flngFeedbackMax = defaultFeedback, flngFeedback = 0.0f, flngWet = 0.0f;
    float flngLowCoeff = 0.0f, flngLowL = 0.0f, flngLowR = 0.0f;
};

} // namespace fx

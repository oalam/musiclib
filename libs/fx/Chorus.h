#pragma once

#include "fx/Svf.h"

#include <array>
#include <cmath>
#include <vector>

namespace fx
{

namespace chorus
{
    inline constexpr double centerMs = 12.0, depthMs = 4.0; // retard des voix : 12 ms, plus ou moins 4 ms a fond
    inline constexpr float mix = 0.5f;                      // a fond : moitie sec, moitie voix
    inline constexpr double slowHz = 0.1, fastHz = 5.0;     // second : la vitesse
    inline constexpr double lowHz = 150.0;                  // en dessous, le grave reste sec
    inline constexpr double maxDepthMs = 8.0;               // en envoi : la profondeur se regle, la ligne fait 21 ms
    /** Vitesse de la modulation, en Hz, pour la valeur du second (de 0 a 1). */
    inline double hz (double value) noexcept { return slowHz * std::pow (fastHz / slowHz, value); }
}

/** CHOR : seul ce qui passe 150 Hz (passe-haut 24 dB, deux cellules par canal) entre dans la
    ligne ; deux voix par canal la relisent autour de 12 ms. La modulation est un point qui tourne :
    voix gauches sur sin et cos, voix droites un quart de tour plus loin. Sa valeur dose la part des
    voix (de 0 a 50 %) et la profondeur ; le second la vitesse, de 0,1 a 5 Hz, libre (pas de clock). */
class Chorus final
{
public:
    static constexpr float glide = 0.002f; // quantite et profondeur rejoignent leur cible en 10 ms environ

    void prepare (double sampleRate);
    /** `amount` de 0 a 1 ; 0 : hors circuit. `speed` de 0 a 1. */
    void update (float amount, float speed) noexcept { updateHz (amount, chorus::hz (speed)); }
    /** Comme `update`, la vitesse donnee en Hz (miss-tables, slice 26 : `fx.chor.rate`). */
    void updateHz (float amount, double hz) noexcept;
    bool on() const noexcept { return chorOn; }
    /** Tour de la modulation, de 0 a 1. */
    float phase() const noexcept;
    void process (float& left, float& right) noexcept;

    /** En envoi (miss-tables, slice 26.G) : le chorus ne recoit que ce qu'on lui envoie et ne
        rend que ses voix, sans le signal d'entree. `depthMs` : ecart des voix autour de 12 ms,
        borne a `maxDepthMs`, independant du niveau ; `hz` : vitesse ; `highPassHz` : rien
        n'entre en dessous (24 dB), 0 : hors circuit. A la cadence de controle. L'insert
        (`update`, `process`) ne s'en sert pas : son traitement est inchange. */
    void setSend (double depthMs, double hz, double highPassHz) noexcept;
    void processSend (float inL, float inR, float& outL, float& outR) noexcept;
    /** Vide la ligne ; la profondeur prend sa cible sans glisser. */
    void clear() noexcept;

private:
    double rate = 48000.0;
    std::vector<float> chorL, chorR;
    std::array<Svf, 4> chorHigh;
    int chorWrite = 0;
    bool chorOn = false;
    float chorSin = 0.0f, chorCos = 1.0f, chorTurnCos = 1.0f, chorTurnSin = 0.0f;
    float chorWet = 0.0f, chorWetTarget = 0.0f, chorDepth = 0.0f, chorDepthTarget = 0.0f, chorCenter = 576.0f;
    double sendHighHz = chorus::lowHz;
};

} // namespace fx

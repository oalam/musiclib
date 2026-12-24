#pragma once

#include "fx/Svf.h"

#include <array>

namespace fx
{

/** LOFI : saturation chaude sur la premiere moitie de la course, destruction (ecretage, bits de
    12 a 4, frequence d'echantillonnage jusqu'a 4 kHz) sur la seconde. Niveau de sortie compense. */
class Lofi final
{
public:
    void prepare (double sampleRate) noexcept { *this = Lofi(); rate = sampleRate; }
    /** `amount` de 0 a 1 ; 0 : hors circuit. */
    void update (float amount) noexcept;
    bool on() const noexcept { return lofiOn; }
    void process (float& left, float& right) noexcept;

private:
    double rate = 48000.0;
    float drive = 0.0f, driveNorm = 1.0f, clipMix = 0.0f, makeup = 1.0f;
    float levels = 2048.0f, holdStep = 1.0f, holdPhase = 1.0f;
    float heldL = 0.0f, heldR = 0.0f;
    std::array<Svf, 2> lofiPre, lofiPost; // avant et apres la reduction de frequence, contre le repliement
    bool lofiOn = false, crushOn = false;
};

} // namespace fx

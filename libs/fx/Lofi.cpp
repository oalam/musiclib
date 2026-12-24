#include "fx/Lofi.h"

#include <algorithm>
#include <cmath>

namespace fx
{

void Lofi::update (float lofi) noexcept
{
    // Premiere moitie de la course : saturation chaude, de plus en plus poussee, aigu
    // adouci. Seconde moitie : la saturation vire a l'ecretage, les bits tombent de 12 a 4 et
    // la frequence d'echantillonnage de celle du moteur a 4 kHz, filtree avant et apres pour
    // que le repliement ne sonne pas aigre. Niveau de sortie compense.
    if (lofi > 0.0f && ! lofiOn)
    {
        holdPhase = 1.0f;
        for (auto& f : lofiPre)  f.reset();
        for (auto& f : lofiPost) f.reset();
    }
    lofiOn = lofi > 0.0f;
    if (lofiOn)
    {
        const double crush = std::max (0.0, (lofi - 0.5) / 0.5);
        drive = (float) (0.01 + 24.0 * std::pow (lofi, 1.3)); // mord des le debut de la course
        driveNorm = 1.0f / std::tanh (drive);
        clipMix = (float) crush;
        // Compensation ajustee sur une mesure (motif techno synthetique, 2026-12-08) : niveau
        // total tenu a 1 dB pres sur toute la course.
        makeup = 0.24f + 0.76f / (1.0f + std::pow (drive / 1.9f, 1.5f));
        crushOn = crush > 0.0;
        levels = (float) std::pow (2.0, 11.0 - 8.0 * crush);
        const double reduced = sweep (rate, 4000.0, crush);
        holdStep = (float) (reduced / rate);
        const double tone = std::min (sweep (18000.0, 7000.0, std::min (1.0, lofi / 0.5)), 0.8 * reduced); // 3,2 kHz en butee : un peu de repliement, pour le mordant
        for (auto& f : lofiPre)  f.set (tone, 0.707, rate);
        for (auto& f : lofiPost) f.set (tone, 0.707, rate);
    }
}

void Lofi::process (float& left, float& right) noexcept
{
    if (lofiOn)
    {
        auto saturate = [this] (float x) noexcept
        {
            const float d = drive * x;
            const float soft = std::tanh (d) * driveNorm;
            return soft + clipMix * (std::clamp (d, -1.0f, 1.0f) - soft);
        };
        left = saturate (left);
        right = saturate (right);

        if (crushOn)
        {
            left = lofiPre[0].lowPass (left);
            right = lofiPre[1].lowPass (right);
            holdPhase += holdStep;
            if (holdPhase >= 1.0f)
            {
                holdPhase -= 1.0f;
                heldL = std::round (left * levels) / levels;
                heldR = std::round (right * levels) / levels;
            }
            left = heldL;
            right = heldR;
        }
        left = makeup * lofiPost[0].lowPass (left);
        right = makeup * lofiPost[1].lowPass (right);
    }
}

} // namespace fx

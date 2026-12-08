#include "engine/LoopFx.h"

#include <algorithm>
#include <cmath>

namespace mrtrackz
{

namespace
{
    constexpr double pi = 3.14159265358979323846;
    constexpr float snap = 1.0e-4f;

    double sweep (double from, double to, double x) noexcept { return from * std::pow (to / from, x); }
}

void Svf::set (double cutoffHz, double q, double sampleRate) noexcept
{
    const double g = std::tan (pi * std::min (cutoffHz, 0.45 * sampleRate) / sampleRate);
    const double kk = 1.0 / q;
    const double d = 1.0 / (1.0 + g * (g + kk));
    k = (float) kk;
    a1 = (float) d;
    a2 = (float) (g * d);
    a3 = (float) (g * g * d);
}

void LoopFx::prepare (double sampleRate) noexcept
{
    *this = LoopFx();
    rate = sampleRate;
    smoothing = 1.0f - (float) std::exp (-(double) controlInterval / (smoothingSeconds * sampleRate));
}

void LoopFx::update() noexcept
{
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        values[i] += smoothing * (targets[i] - values[i]);
        if (std::abs (targets[i] - values[i]) < snap)
            values[i] = targets[i];
    }

    // LOFI. Premiere moitie de la course : saturation chaude, de plus en plus poussee, aigu
    // adouci. Seconde moitie : la saturation vire a l'ecretage, les bits tombent de 12 a 4 et
    // la frequence d'echantillonnage de celle du moteur a 4 kHz, filtree avant et apres pour
    // que le repliement ne sonne pas aigre. Niveau de sortie compense.
    const float lofi = values[param::lofi];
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
        makeup = 1.0f / (1.0f + 0.15f * drive);
        crushOn = crush > 0.0;
        levels = (float) std::pow (2.0, 11.0 - 8.0 * crush);
        const double reduced = sweep (rate, 4000.0, crush);
        holdStep = (float) (reduced / rate);
        const double tone = std::min (sweep (18000.0, 7000.0, std::min (1.0, lofi / 0.5)), 0.8 * reduced); // 3,2 kHz en butee : un peu de repliement, pour le mordant
        for (auto& f : lofiPre)  f.set (tone, 0.707, rate);
        for (auto& f : lofiPost) f.set (tone, 0.707, rate);
    }

    // FILT : 12 dB, passe-bas de 20 kHz a 80 Hz a gauche, passe-haut de 20 Hz a 8 kHz a droite.
    const float filt = values[param::filt];
    const int mode = filt < 0.0f ? -1 : (filt > 0.0f ? 1 : 0);
    if (mode != filterMode)
    {
        for (auto& f : filter)
            f.reset();
        filterMode = mode;
    }
    if (mode != 0)
    {
        const double cutoff = mode < 0 ? sweep (20000.0, 80.0, -filt) : sweep (20.0, 8000.0, filt);
        const double q = 0.707 * std::pow (4.0, resonance);
        for (auto& f : filter)
            f.set (cutoff, q, rate);
    }

    // KILL : passe-haut 24 dB (Butterworth), de 20 a 250 Hz.
    const float amount = values[param::kill];
    if (amount > 0.0f && ! killOn)
        for (auto& f : kill)
            f.reset();
    killOn = amount > 0.0f;
    if (killOn)
    {
        const double cutoff = sweep (20.0, 250.0, amount);
        kill[0].set (cutoff, 0.5412, rate);
        kill[1].set (cutoff, 0.5412, rate);
        kill[2].set (cutoff, 1.3066, rate);
        kill[3].set (cutoff, 1.3066, rate);
    }
}

void LoopFx::process (float& left, float& right) noexcept
{
    if (--countdown <= 0)
    {
        countdown = controlInterval;
        update();
    }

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

    if (killOn)
    {
        left = kill[2].highPass (kill[0].highPass (left));
        right = kill[3].highPass (kill[1].highPass (right));
    }
}

} // namespace mrtrackz

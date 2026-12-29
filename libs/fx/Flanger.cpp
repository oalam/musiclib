#include "fx/Flanger.h"

#include "fx/Svf.h"

#include <algorithm>

namespace fx
{

void Flanger::prepare (double sampleRate)
{
    *this = Flanger();
    rate = sampleRate;
    const auto length = (std::size_t) std::lround (512.0 * sampleRate / 48000.0); // 6 ms a 48 kHz = 288 echantillons
    flngL.assign (length, 0.0f);
    flngR.assign (length, 0.0f);
    flngLowCoeff = 1.0f - (float) std::exp (-2.0 * pi * feedbackHz / sampleRate);
}

void Flanger::setFeedbackHz (double hz) noexcept
{
    if (hz == flngHz)
        return;
    flngHz = hz;
    flngLowCoeff = 1.0f - (float) std::exp (-2.0 * pi * flngHz / rate);
}

void Flanger::update (bool timed, float amount, int period) noexcept
{
    flngPeriod = period;
    const bool flanging = timed && amount > 0.0f;
    if (flanging && ! flngOn)
    {
        std::fill (flngL.begin(), flngL.end(), 0.0f);
        std::fill (flngR.begin(), flngR.end(), 0.0f);
        flngLowL = flngLowR = 0.0f;
        flngLength = 0.0; // pose sur sa cible au premier echantillon
    }
    flngOn = flanging;
    flngWet = flngMix * amount;
    flngFeedback = flngFeedbackMax * amount;
}

void Flanger::process (float& left, float& right, double clockTick) noexcept
{
    if (! flngOn)
        return;
    const auto size = (int) flngL.size();
    const double target = 0.001 * rate * flngLong * std::pow (flngShort / flngLong, flanger::sweep (clockTick - motionOrigin, flngPeriod));
    flngLength = flngLength > 0.0 ? flngLength + glide * (target - flngLength) : target;
    double at = (double) flngWrite - flngLength;
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    const float backL = flngL[(std::size_t) i0] + frac * (flngL[(std::size_t) i1] - flngL[(std::size_t) i0]);
    const float backR = flngR[(std::size_t) i0] + frac * (flngR[(std::size_t) i1] - flngR[(std::size_t) i0]);
    flngLowL += flngLowCoeff * (backL - flngLowL);
    flngLowR += flngLowCoeff * (backR - flngLowR);
    flngL[(std::size_t) flngWrite] = left + flngFeedback * (backL - flngLowL);
    flngR[(std::size_t) flngWrite] = right + flngFeedback * (backR - flngLowR);
    if (++flngWrite >= size)
        flngWrite = 0;
    left = (1.0f - flngWet) * left + flngWet * backL;
    right = (1.0f - flngWet) * right + flngWet * backR;
}

} // namespace fx

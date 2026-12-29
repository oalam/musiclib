#include "fx/Chorus.h"

#include <algorithm>

namespace fx
{

void Chorus::prepare (double sampleRate)
{
    *this = Chorus();
    rate = sampleRate;
    const auto length = (std::size_t) std::lround (1024.0 * sampleRate / 48000.0); // 12 + 4 ms a 48 kHz = 768 echantillons
    chorL.assign (length, 0.0f);
    chorR.assign (length, 0.0f);
    chorCenter = (float) (0.001 * chorus::centerMs * sampleRate);
    chorHigh[0].set (chorus::lowHz, 0.5412, sampleRate); // Butterworth 24 dB, comme KILL
    chorHigh[1].set (chorus::lowHz, 0.5412, sampleRate);
    chorHigh[2].set (chorus::lowHz, 1.3066, sampleRate);
    chorHigh[3].set (chorus::lowHz, 1.3066, sampleRate);
}

void Chorus::updateHz (float amount, double hz) noexcept
{
    if (amount > 0.0f && ! chorOn)
    {
        std::fill (chorL.begin(), chorL.end(), 0.0f);
        std::fill (chorR.begin(), chorR.end(), 0.0f);
        for (auto& f : chorHigh)
            f.reset();
        chorWet = chorDepth = 0.0f;
    }
    chorOn = amount > 0.0f;
    chorWetTarget = chorus::mix * amount;
    chorDepthTarget = (float) (0.001 * chorus::depthMs * rate) * amount;
    const double turn = 2.0 * pi * hz / rate; // angle par echantillon
    chorTurnCos = (float) std::cos (turn);
    chorTurnSin = (float) std::sin (turn);
    const float radius = std::sqrt (chorSin * chorSin + chorCos * chorCos); // le point reste sur le cercle
    chorSin /= radius;
    chorCos /= radius;
}

float Chorus::phase() const noexcept
{
    const float turns = std::atan2 (chorSin, chorCos) / (float) (2.0 * pi);
    return turns < 0.0f ? turns + 1.0f : turns;
}

void Chorus::process (float& left, float& right) noexcept
{
    if (! chorOn)
        return;
    const auto size = (int) chorL.size();
    const float highL = chorHigh[2].highPass (chorHigh[0].highPass (left));
    const float highR = chorHigh[3].highPass (chorHigh[1].highPass (right));
    chorL[(std::size_t) chorWrite] = highL;
    chorR[(std::size_t) chorWrite] = highR;

    const float s = chorSin * chorTurnCos + chorCos * chorTurnSin;
    chorCos = chorCos * chorTurnCos - chorSin * chorTurnSin;
    chorSin = s;
    chorWet += glide * (chorWetTarget - chorWet);
    chorDepth += glide * (chorDepthTarget - chorDepth);

    auto read = [this, size] (const std::vector<float>& line, float delay) noexcept
    {
        float at = (float) chorWrite - delay;
        if (at < 0.0f)
            at += (float) size;
        const int i0 = (int) at;
        const int i1 = i0 + 1 < size ? i0 + 1 : 0;
        const float frac = at - (float) i0;
        return line[(std::size_t) i0] + frac * (line[(std::size_t) i1] - line[(std::size_t) i0]);
    };
    const float voicesL = 0.5f * (read (chorL, chorCenter + chorDepth * chorSin) + read (chorL, chorCenter + chorDepth * chorCos));
    const float voicesR = 0.5f * (read (chorR, chorCenter + chorDepth * chorCos) + read (chorR, chorCenter - chorDepth * chorSin));
    if (++chorWrite >= size)
        chorWrite = 0;
    // Le grave (sous 150 Hz) n'est pas touche : seule la part haute est echangee contre les voix.
    left += chorWet * (voicesL - highL);
    right += chorWet * (voicesR - highR);
}

void Chorus::setSend (double depthMs, double hz, double highPassHz) noexcept
{
    chorDepthTarget = (float) (0.001 * std::clamp (depthMs, 0.0, chorus::maxDepthMs) * rate);
    const double turn = 2.0 * pi * hz / rate;
    chorTurnCos = (float) std::cos (turn);
    chorTurnSin = (float) std::sin (turn);
    const float radius = std::sqrt (chorSin * chorSin + chorCos * chorCos);
    chorSin /= radius;
    chorCos /= radius;
    const double high = std::max (0.0, highPassHz);
    if (high != sendHighHz)
    {
        if (sendHighHz <= 0.0 || high <= 0.0)
            for (auto& f : chorHigh)
                f.reset();
        if (high > 0.0)
        {
            chorHigh[0].set (high, 0.5412, rate);
            chorHigh[1].set (high, 0.5412, rate);
            chorHigh[2].set (high, 1.3066, rate);
            chorHigh[3].set (high, 1.3066, rate);
        }
        sendHighHz = high;
    }
}

void Chorus::clear() noexcept
{
    std::fill (chorL.begin(), chorL.end(), 0.0f);
    std::fill (chorR.begin(), chorR.end(), 0.0f);
    for (auto& f : chorHigh)
        f.reset();
    chorDepth = chorDepthTarget;
}

void Chorus::processSend (float inL, float inR, float& outL, float& outR) noexcept
{
    const auto size = (int) chorL.size();
    if (sendHighHz > 0.0)
    {
        inL = chorHigh[2].highPass (chorHigh[0].highPass (inL));
        inR = chorHigh[3].highPass (chorHigh[1].highPass (inR));
    }
    chorL[(std::size_t) chorWrite] = inL;
    chorR[(std::size_t) chorWrite] = inR;

    const float s = chorSin * chorTurnCos + chorCos * chorTurnSin;
    chorCos = chorCos * chorTurnCos - chorSin * chorTurnSin;
    chorSin = s;
    chorDepth += glide * (chorDepthTarget - chorDepth);

    auto read = [this, size] (const std::vector<float>& line, float delay) noexcept
    {
        float at = (float) chorWrite - delay;
        if (at < 0.0f)
            at += (float) size;
        const int i0 = (int) at;
        const int i1 = i0 + 1 < size ? i0 + 1 : 0;
        const float frac = at - (float) i0;
        return line[(std::size_t) i0] + frac * (line[(std::size_t) i1] - line[(std::size_t) i0]);
    };
    outL = 0.5f * (read (chorL, chorCenter + chorDepth * chorSin) + read (chorL, chorCenter + chorDepth * chorCos));
    outR = 0.5f * (read (chorR, chorCenter + chorDepth * chorCos) + read (chorR, chorCenter - chorDepth * chorSin));
    if (++chorWrite >= size)
        chorWrite = 0;
}

} // namespace fx

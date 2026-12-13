#include "engine/GrainCloud.h"

#include <algorithm>
#include <cmath>

namespace misstrack
{

namespace
{
    constexpr double pi = 3.14159265358979323846;
    constexpr float halfPi = 1.57079632679f;
    constexpr float snap = 1.0e-4f;
}

void GrainCloud::prepare (double sampleRate) noexcept
{
    *this = GrainCloud();
    rate = sampleRate;
    coeff = 1.0f - (float) std::exp (-1.0 / (smoothingSeconds * sampleRate));
    for (int i = 0; i <= tableSize; ++i)
        bell[(std::size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * pi * i / tableSize));
}

void GrainCloud::release() noexcept
{
    held = false;
    mix = 0.0f;
    for (auto& g : grains)
        g.length = 0;
}

float GrainCloud::window (const Grain& g) const noexcept
{
    const float x = ((float) g.at + 0.5f) * (float) tableSize / (float) g.length;
    const int i = std::min (tableSize - 1, (int) x);
    const float f = x - (float) i;
    return bell[(std::size_t) i] + f * (bell[(std::size_t) i + 1] - bell[(std::size_t) i]);
}

std::uint32_t GrainCloud::draw() noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int GrainCloud::next (int position, int length, std::array<SlicePlayer::Tap, voices>& taps, float& loopGain) noexcept
{
    loopGain = 1.0f;
    if (length <= 0 || (target <= 0.0f && mix == 0.0f))
        return 0;

    mix += coeff * (target - mix);
    if (std::abs (target - mix) < snap)
        mix = target;
    if (mix <= 0.0f)
    {
        release(); // revenu a 0 : le point est relache
        return 0;
    }

    if (! held) // GRAIN quitte 0 : le point se fige, le tirage repart de sa graine
    {
        held = true;
        anchor = position;
        state = seed;
        untilNext = 0;
        nextSlot = 0;
    }

    const int size = std::clamp ((int) std::lround (0.001 * param::grainMs (sizeValue) * rate), 16, length);
    auto& free = grains[(std::size_t) nextSlot];
    if (--untilNext <= 0 && free.length == 0) // un depart tous les quarts de grain, a moins d'un grain du point
    {
        const int jitter = (int) (draw() % (std::uint32_t) (2 * size)) - size;
        int start = (anchor - size / 2 + jitter) % length;
        if (start < 0)
            start += length;
        free = { start, 0, size };
        untilNext = std::max (1, size / voices);
        nextSlot = (nextSlot + 1) % voices;
    }

    loopGain = std::cos (mix * halfPi);
    const float wet = level * std::sin (mix * halfPi);
    int n = 0;
    for (auto& g : grains)
    {
        if (g.length == 0)
            continue;
        int pos = g.start + g.at;
        if (pos >= length)
            pos -= length;
        taps[(std::size_t) n++] = { pos, wet * window (g), 0.0f };
        if (++g.at >= g.length)
            g.length = 0;
    }
    return n;
}

} // namespace misstrack

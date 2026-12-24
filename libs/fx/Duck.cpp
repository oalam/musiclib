#include "fx/Duck.h"

#include <algorithm>
#include <cmath>

namespace fx
{

void Duck::prepare (double sampleRate) noexcept
{
    *this = Duck();
    rate = sampleRate;
    duckBand.set (bandHz, 0.707, sampleRate);
    duckAttack = 1.0f - (float) std::exp (-1.0 / (attackSeconds * sampleRate));
}

void Duck::update (float amount, float back) noexcept
{
    if (amount > 0.0f && ! duckOn)
    {
        duckBand.reset();
        duckEnv = 0.0f;
    }
    duckOn = amount > 0.0f;
    duckAmount = depth * amount;
    const double seconds = 0.001 * sweep (duck::fastMs, duck::slowMs, back);
    duckRelease = 1.0f - (float) std::exp (-3.0 / (seconds * rate));
}

float Duck::gain() const noexcept
{
    return duckOn ? std::exp (-duckAmount * duckEnv) : 1.0f;
}

void Duck::process (float& left, float& right, float key) noexcept
{
    if (! duckOn)
        return;
    const float level = std::min (1.0f, std::abs (duckBand.lowPass (key)) / reference);
    duckEnv += (level > duckEnv ? duckAttack : duckRelease) * (level - duckEnv);
    const float g = std::exp (-duckAmount * duckEnv);
    left *= g;
    right *= g;
}

} // namespace fx

#include "fx/DjFilter.h"

#include <cmath>

namespace fx
{

void DjFilter::update (float filt, double resonance) noexcept
{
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
}

void Kill::update (float amount) noexcept
{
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

} // namespace fx

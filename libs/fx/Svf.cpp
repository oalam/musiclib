#include "fx/Svf.h"

#include <algorithm>

namespace fx
{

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

} // namespace fx

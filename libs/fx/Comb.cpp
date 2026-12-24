#include "fx/Comb.h"

#include "fx/Svf.h"

#include <algorithm>
#include <cmath>

namespace fx
{

void Comb::prepare (double sampleRate)
{
    *this = Comb();
    rate = sampleRate;
    const auto longest = (std::size_t) std::ceil (sampleRate / comb::lowHz) + 4; // la note la plus grave
    combL.assign (longest, 0.0f);
    combR.assign (longest, 0.0f);
    combDamp = 1.0f - (float) std::exp (-2.0 * pi * 5000.0 / sampleRate);
}

void Comb::update (float amount, int note) noexcept
{
    combTarget = rate / (comb::lowHz * std::pow (2.0, note / 12.0));
    if (amount > 0.0f && ! combOn)
    {
        std::fill (combL.begin(), combL.end(), 0.0f);
        std::fill (combR.begin(), combR.end(), 0.0f);
        combLowL = combLowR = 0.0f;
        combLength = combTarget;
    }
    combOn = amount > 0.0f;
    combFeedback = maxFeedback * std::sqrt (amount);
    combLevel = std::sqrt (1.0f - combFeedback * combFeedback);
}

void Comb::process (float& left, float& right) noexcept
{
    if (! combOn)
        return;
    const auto size = (int) combL.size();
    combLength += 0.002 * (combTarget - combLength); // la note glisse, sans clic
    double at = (double) combWrite - combLength;
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    const float backL = combL[(std::size_t) i0] + frac * (combL[(std::size_t) i1] - combL[(std::size_t) i0]);
    const float backR = combR[(std::size_t) i0] + frac * (combR[(std::size_t) i1] - combR[(std::size_t) i0]);
    combLowL += combDamp * (backL - combLowL);
    combLowR += combDamp * (backR - combLowR);
    const float l = left + combFeedback * combLowL, r = right + combFeedback * combLowR;
    combL[(std::size_t) combWrite] = l;
    combR[(std::size_t) combWrite] = r;
    if (++combWrite >= size)
        combWrite = 0;
    left = combLevel * l;
    right = combLevel * r;
}

} // namespace fx

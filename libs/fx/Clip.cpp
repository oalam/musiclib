#include "fx/Clip.h"

#include <algorithm>
#include <cmath>

namespace fx
{

float clip::threshold (float amount) noexcept
{
    return (float) std::pow (10.0, floorDb * (double) std::clamp (amount, 0.0f, 1.0f) / 20.0);
}

float clip::curve (float u, float knee, int shape) noexcept
{
    const float k = std::clamp (knee, 0.0f, 1.0f);
    const float start = 1.0f - k;
    if (u <= start)
        return u;
    if (k <= 0.0f)
        return 1.0f;
    const float e = (u - start) / k; // depassement, en largeurs de coude ; pente 1 a l'entree du coude
    float s = 1.0f;
    switch (shape)
    {
        case soft:    s = e < 2.0f ? e - 0.25f * e * e : 1.0f; break;
        case tangent: s = std::tanh (e); break;
        default:      s = e < 1.5f ? e - 4.0f * e * e * e / 27.0f : 1.0f; break;
    }
    return start + k * s;
}

void Clip::prepare (double sampleRate)
{
    *this = Clip();
    stage1.design (Dist::stage1Taps, Dist::attenuationDb);
    stage2.design (Dist::stage2Taps, Dist::attenuationDb);
    fadeStep = (float) (1.0 / (fadeSeconds * sampleRate));
}

void Clip::update (float amount, float newKnee, int newShape, float asym, float newMix, float gain) noexcept
{
    const bool wasOn = clipOn;
    clipOn = amount > 0.0f;
    if (! clipOn)
        return;
    if (! wasOn && fade <= 0.0f)
        for (auto& c : channels)
            c = Channel();
    const float threshold = clip::threshold (amount);
    const float a = std::clamp (asym, -1.0f, 1.0f);
    const float lowered = threshold * (float) std::pow (10.0, -clip::asymDb * (double) std::abs (a) / 20.0);
    high = a < 0.0f ? lowered : threshold;
    low = a > 0.0f ? lowered : threshold;
    knee = std::clamp (newKnee, 0.0f, 1.0f);
    form = std::clamp (newShape, 0, (int) clip::shapes - 1);
    mix = std::clamp (newMix, 0.0f, 1.0f);
    makeup = (float) std::pow (10.0, clip::gainDb * (double) std::clamp (gain, 0.0f, 1.0f) / 20.0);
}

float Clip::shape (float x) const noexcept
{
    return x >= 0.0f ? high * clip::curve (x / high, knee, form) : -low * clip::curve (-x / low, knee, form);
}

void Clip::process (Channel& c, float& x) noexcept
{
    constexpr int mask = 63;
    const float direct = x;
    c.dry[(std::size_t) dryAt] = x;
    const float delayed = c.dry[(std::size_t) ((dryAt - latency()) & mask)];
    float a0, a1, b0, b1, b2, b3;
    stage1.up (c.up1, x, a0, a1);
    stage2.up (c.up2, a0, b0, b1);
    stage2.up (c.up2, a1, b2, b3);
    const float d0 = stage2.down (c.down2, shape (b0), shape (b1));
    const float d1 = stage2.down (c.down2, shape (b2), shape (b3));
    const float wet = makeup * stage1.down (c.down1, c.hold, d0);
    c.hold = d1;
    const float out = delayed + mix * (wet - delayed);
    x = direct + fade * (out - direct);
}

void Clip::process (float& left, float& right) noexcept
{
    if (! clipOn && fade <= 0.0f)
        return;
    fade = std::clamp (fade + (clipOn ? fadeStep : -fadeStep), 0.0f, 1.0f);
    process (channels[0], left);
    process (channels[1], right);
    dryAt = (dryAt + 1) & 63;
}

} // namespace fx

#include "fx/Dist.h"

#include "fx/Svf.h"

#include <algorithm>
#include <cmath>

namespace fx
{

namespace
{
    constexpr float halfPi = 1.57079632679f;

    // Fonction de Bessel modifiee d'ordre 0, pour la fenetre de Kaiser.
    double bessel0 (double x) noexcept
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 32; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
        }
        return sum;
    }
}

double dist::driveGain (float drive, int type) noexcept
{
    const double x = (double) std::clamp (drive, 0.0f, 1.0f);
    if (type == linFold || type == sinFold)
        return std::pow (10.0, (foldMinDb + (foldMaxDb - foldMinDb) * x) / 20.0);
    return std::pow (10.0, (type == rect ? rectDriveDb : driveDb) * x / 20.0);
}

void HalfBand::design (int taps, double attenuation)
{
    mid = (taps - 1) / 2;
    const double beta = 0.1102 * (attenuation - 8.7);
    std::vector<double> h ((std::size_t) taps, 0.0);
    double side = 0.0;
    for (int k = 0; k < taps; k += 2) // rangs pairs : les seuls non nuls hors du centre
    {
        const double t = (double) (k - mid);
        const double r = t / (double) (mid + 1);
        const double window = bessel0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / bessel0 (beta);
        h[(std::size_t) k] = std::sin (0.5 * pi * t) / (pi * t) * window;
        side += h[(std::size_t) k];
    }
    // Gain 1 au continu : le centre vaut 0,5, les autres se partagent 0,5.
    even.assign ((std::size_t) (mid + 1), 0.0f);
    for (int k = 0; k < taps; k += 2)
        even[(std::size_t) (k / 2)] = (float) (h[(std::size_t) k] * 0.5 / side);
}

void HalfBand::up (State& s, float x, float& y0, float& y1) const noexcept
{
    constexpr int mask = historySize - 1;
    s.at = (s.at + 1) & mask;
    s.history[(std::size_t) s.at] = x;
    // Entree intercalee de zeros, gain 2 : les rangs pairs donnent l'echantillon pair, le centre
    // rend l'entree retardee.
    float sum = 0.0f;
    for (std::size_t i = 0; i < even.size(); ++i)
        sum += even[i] * s.history[(std::size_t) ((s.at - (int) i) & mask)];
    y0 = 2.0f * sum;
    y1 = s.history[(std::size_t) ((s.at - (mid - 1) / 2) & mask)];
}

float HalfBand::down (State& s, float v0, float v1) const noexcept
{
    constexpr int mask = historySize - 1;
    s.at = (s.at + 1) & mask;
    s.history[(std::size_t) s.at] = v0;
    float sum = 0.5f * s.history[(std::size_t) ((s.at - mid) & mask)];
    for (std::size_t i = 0; i < even.size(); ++i)
        sum += even[i] * s.history[(std::size_t) ((s.at - 2 * (int) i) & mask)];
    s.at = (s.at + 1) & mask;
    s.history[(std::size_t) s.at] = v1;
    return sum;
}

void Dist::prepare (double sampleRate)
{
    *this = Dist();
    rate = sampleRate;
    stage1.design (stage1Taps, attenuationDb);
    stage2.design (stage2Taps, attenuationDb);
    const double high = sampleRate * dist::oversampling;
    fadeStep = (float) (1.0 / (fadeSeconds * sampleRate));
    lowCoeff = 1.0f - (float) std::exp (-2.0 * pi * dist::ovdrSplitHz / high);
    toneCoeff = 1.0f - (float) std::exp (-2.0 * pi * 5000.0 / high);
    envelopeDecay = (float) std::exp (-1.0 / (0.02 * high));
    dcCoeff = 1.0f - (float) std::exp (-2.0 * pi * dcHz / sampleRate);
    // STOMP : passe-bande a 800 Hz, Q 0,7, retire a moitie (etat variable, cadence de base).
    scoopG = (float) std::tan (pi * 800.0 / sampleRate);
    scoopK = 1.0f / 0.7f;
}

float Dist::core (float d) const noexcept
{
    switch (type)
    {
        case dist::tube:    return d >= 0.0f ? std::tanh (d) : std::tanh (0.7f * d) / 0.7f;
        case dist::soft:
        case dist::ovdr:    return std::tanh (d);
        case dist::hard:    return std::clamp (d, -1.0f, 1.0f);
        case dist::diode:   return d >= 0.0f ? 1.0f - std::exp (-d) : -0.3f * (1.0f - std::exp (d));
        case dist::linFold:
        {
            float t = 0.25f * d + 0.25f;
            t -= std::floor (t);
            return 1.0f - 4.0f * std::abs (t - 0.5f);
        }
        case dist::sinFold: return std::sin (halfPi * d);
        case dist::asym:    return d >= 0.0f ? std::tanh (d) : std::max (d, -1.0f);
        case dist::rect:
        {
            const float s = std::tanh (d);
            return s + amount * (std::abs (s) - s);
        }
        case dist::sinShp:  return std::sin (halfPi * (1.0f + 2.0f * amount) * std::tanh (d));
        case dist::stomp:   return std::clamp (4.0f * d, -0.6f, 1.0f);
        default:            return std::tanh (d); // ZERO SQ : la part carree depend du niveau suivi
    }
}

float Dist::shape (Channel& c, float x) noexcept
{
    if (type == dist::ovdr)
    {
        // Ce qui passe 250 Hz (`dist::ovdrSplitHz`) est pousse a plein gain, le grave aux trois quarts des dB
        // seulement (`dist::ovdrLowShare`) : il reste plus propre. Aigu adouci apres.
        c.low += lowCoeff * (x - c.low);
        const float d = lowGain * x + (gain - lowGain) * (x - c.low) + bias;
        c.tone += toneCoeff * (std::tanh (d) - c.tone);
        return c.tone;
    }
    const float d = gain * x + bias;
    if (type == dist::zeroSq)
    {
        const float s = std::tanh (d);
        c.envelope = std::max (std::abs (s), c.envelope * envelopeDecay);
        return s + amount * (std::copysign (c.envelope, d) - s);
    }
    return core (d);
}

void Dist::update (float drive, int newType, float newMix, float newBias) noexcept
{
    const bool wasOn = distOn;
    distOn = drive > 0.0f;
    if (! distOn)
        return;
    if (! wasOn && fade <= 0.0f)
        for (auto& c : channels)
            c = Channel();

    type = std::clamp (newType, 0, (int) dist::types - 1);
    amount = std::clamp (drive, 0.0f, 1.0f);
    gain = (float) dist::driveGain (drive, type);
    lowGain = std::pow (gain, (float) dist::ovdrLowShare);
    mix = std::clamp (newMix, 0.0f, 1.0f);
    bias = std::clamp (newBias, -1.0f, 1.0f);

    // Compensation : niveau efficace de la forme sur une periode du sinus de reference, continu
    // retire. Les types a memoire sont approches par leur forme sans memoire.
    constexpr int points = 64;
    const float peak = std::tanh (gain * dist::reference);
    double mean = 0.0, square = 0.0;
    for (int i = 0; i < points; ++i)
    {
        const float d = gain * dist::reference * std::sin ((float) (2.0 * pi * (i + 0.5) / points)) + bias;
        float y = core (d);
        if (type == dist::zeroSq)
            y += amount * (std::copysign (peak, d) - y);
        mean += y;
        square += (double) y * y;
    }
    mean /= points;
    const double level = std::sqrt (std::max (0.0, square / points - mean * mean));
    makeup = (float) std::clamp ((double) dist::reference * 0.70710678 / std::max (level, 1.0e-6), 0.05, 4.0);
    // Retouche mesuree sur des sons reels (SPEC.md de miss-tables, slice 7.F.2) : le grave moins
    // pousse et l'aigu adouci d'OVDR lui retirent 2 dB que la forme sans memoire ne voit pas.
    if (type == dist::ovdr)
        makeup *= 1.26f;
}

void Dist::process (Channel& c, float& x) noexcept
{
    constexpr int mask = 63;
    const float direct = x;
    c.dry[(std::size_t) dryAt] = x;
    const float delayed = c.dry[(std::size_t) ((dryAt - latency()) & mask)];

    float a0, a1, b0, b1, b2, b3;
    stage1.up (c.up1, x, a0, a1);
    stage2.up (c.up2, a0, b0, b1);
    stage2.up (c.up2, a1, b2, b3);
    const float d0 = stage2.down (c.down2, shape (c, b0), shape (c, b1));
    const float d1 = stage2.down (c.down2, shape (c, b2), shape (c, b3));
    float wet = stage1.down (c.down1, c.hold, d0);
    c.hold = d1;

    if (type == dist::stomp)
    {
        const float v1 = (c.scoopA + scoopG * (wet - c.scoopB)) / (1.0f + scoopG * (scoopG + scoopK));
        const float v2 = c.scoopB + scoopG * v1;
        c.scoopA = 2.0f * v1 - c.scoopA;
        c.scoopB = 2.0f * v2 - c.scoopB;
        wet -= 0.5f * scoopK * v1;
    }
    c.dc += dcCoeff * (wet - c.dc);
    wet = makeup * (wet - c.dc);

    const float out = delayed + mix * (wet - delayed);
    x = direct + fade * (out - direct);
}

void Dist::process (float& left, float& right) noexcept
{
    if (! distOn && fade <= 0.0f)
        return;
    fade = std::clamp (fade + (distOn ? fadeStep : -fadeStep), 0.0f, 1.0f);
    process (channels[0], left);
    process (channels[1], right);
    dryAt = (dryAt + 1) & 63;
}

} // namespace fx

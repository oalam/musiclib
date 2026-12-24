#include "fx/Reverb.h"

#include "fx/Svf.h"

#include <algorithm>
#include <cmath>

namespace fx
{

void Reverb::prepare (double sampleRate, double seconds)
{
    *this = Reverb();
    rate = sampleRate;
    // Longueurs premieres entre elles, de 30 a 62 ms, pour une queue dense sans battement.
    constexpr std::array<int, lineCount> lengths { 1423, 1637, 1871, 2083, 2311, 2539, 2749, 2971 };
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const auto n = (std::size_t) std::lround (lengths[i] * sampleRate / 48000.0);
        lines[i].buffer.assign (n, 0.0f);
    }
    setSeconds (seconds);
    constexpr std::array<int, 2> diffusion { 225, 341 };
    for (std::size_t i = 0; i < diffusers.size(); ++i)
        diffusers[i].buffer.assign ((std::size_t) std::lround (diffusion[i] * sampleRate / 48000.0), 0.0f);
    reverbDamp = 1.0f - (float) std::exp (-2.0 * pi * 5000.0 / sampleRate);
}

void Reverb::setSeconds (double seconds) noexcept
{
    for (auto& line : lines)
        line.gain = (float) std::pow (10.0, -3.0 * (double) line.buffer.size() / (seconds * rate));
}

void Reverb::clear() noexcept
{
    for (auto& line : lines)
    {
        std::fill (line.buffer.begin(), line.buffer.end(), 0.0f);
        line.low = 0.0f;
    }
    for (auto& d : diffusers)
        std::fill (d.buffer.begin(), d.buffer.end(), 0.0f);
    reverbLevel = 0.0f;
    reverbOn = false;
}

void Reverb::process (float in, float& outL, float& outR) noexcept
{
    for (auto& d : diffusers) // passe-tout en serie : densifie l'attaque
    {
        const float delayed = d.buffer[(std::size_t) d.index];
        const float v = in + 0.6f * delayed;
        d.buffer[(std::size_t) d.index] = v;
        if (++d.index >= (int) d.buffer.size())
            d.index = 0;
        in = delayed - 0.6f * v;
    }

    std::array<float, lineCount> out;
    float sum = 0.0f;
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        auto& line = lines[i];
        line.low += reverbDamp * (line.buffer[(std::size_t) line.index] - line.low);
        out[i] = line.gain * line.low;
        sum += out[i];
    }
    sum *= 2.0f / (float) lineCount;
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        auto& line = lines[i];
        line.buffer[(std::size_t) line.index] = out[i] - sum + in;
        if (++line.index >= (int) line.buffer.size())
            line.index = 0;
    }

    outL = returnLevel * (out[0] - out[2] + out[4] - out[6]);
    outR = returnLevel * (out[1] - out[3] + out[5] - out[7]);
    reverbLevel = std::max ({ std::abs (outL), std::abs (outR), std::abs (in), reverbLevel * 0.99995f });
}

void Limiter::process (float& left, float& right, bool engaged) noexcept
{
    if (! engaged && limiterGain >= 1.0f)
        return; // tout au neutre : le signal sort intact

    limiterGain = std::min (1.0f, limiterGain + limiterStep);
    if (engaged)
    {
        const float peak = std::max (std::abs (left), std::abs (right));
        if (peak * limiterGain > ceiling)
            limiterGain = ceiling / peak; // attaque immediate : jamais au-dessus du plafond
    }
    left *= limiterGain;
    right *= limiterGain;
}

} // namespace fx

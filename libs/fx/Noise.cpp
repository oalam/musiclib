#include "fx/Noise.h"

#include <algorithm>
#include <cmath>

namespace fx
{

void Noise::restart() noexcept
{
    noiseVoices[0] = NoiseVoice { noiseSeedL };
    noiseVoices[1] = NoiseVoice { noiseSeedR };
    noisePos = 0.0f; // la montee repart du bas
    for (auto& v : noiseVoices) // les coefficients du filtre repartent avec la voix : reposes au prochain `update`
        v.sweep.set (noise::lowHz, noiseQ, rate);
}

void Noise::update (float wanted, int type, bool timed, double samplesPerTick, int interval) noexcept
{
    // La position ne monte pas plus vite que toute la course en `noiseTicks` : une valeur poussee
    // d'un coup lance une montee, au lieu de poser le souffle deja ouvert. Elle redescend aussitot.
    if (wanted > noisePos && noiseTicks > 0 && timed)
        noisePos = std::min (wanted, noisePos + (float) (interval / (noiseTicks * samplesPerTick)));
    else
        noisePos = wanted;
    const float value = noisePos;
    noiseType = type;
    noiseOn = value > 0.0f;
    if (noiseOn)
    {
        const double x = value;
        const float full = noise::peak * noiseAmount;
        const float entry = std::min (1.0f, value / noise::fadeIn);
        const float rise = entry * (float) std::pow (10.0, -noise::riseDb * (1.0 - x) / 20.0);
        double cutoff = 0.0;
        switch (noiseType)
        {
            case noise::up:   cutoff = sweep (noise::lowHz, noise::highHz, x); noiseLevel = full * rise; break;
            case noise::down: cutoff = sweep (noise::highHz, noise::lowHz, x); noiseLevel = full * rise; break;
            case noise::high: cutoff = sweep (noise::highHz, noise::lowHz, x); noiseLevel = full * rise; break;
            case noise::band: cutoff = sweep (noise::lowHz, noise::bandHighHz, x); noiseLevel = 2.0f * full * rise; break; // bande etroite : 6 dB de rattrapage
            case noise::crush:
                noiseStep = (float) std::min (1.0, sweep (noise::crushLowHz, rate, x) / rate);
                noiseLevel = full * rise;
                break;
            case noise::dust:
                noiseDensity = (float) sweep (noise::dustLow, 1.0, x);
                noiseLevel = full * entry;
                break;
            default: noiseLevel = full * value; break;
        }
        if (cutoff > 0.0)
            for (auto& v : noiseVoices)
                v.sweep.set (cutoff, noiseQ, rate);
    }
}

void Noise::process (float& left, float& right) noexcept
{
    if (! noiseOn)
        return;
    std::array<float, 2> out {};
    for (std::size_t c = 0; c < 2; ++c)
    {
        auto& v = noiseVoices[c];
        auto draw = [&v]() noexcept // xorshift : meme suite a chaque `restart` ; 24 bits, de 0 a 1
        {
            v.state ^= v.state << 13;
            v.state ^= v.state >> 17;
            v.state ^= v.state << 5;
            return (float) (v.state >> 8) / 16777216.0f;
        };
        const float white = 2.0f * draw() - 1.0f;
        switch (noiseType)
        {
            case noise::pink: // filtre de Kellet, version courte : - 3 dB par octave
                v.b0 = 0.99765f * v.b0 + white * 0.0990460f;
                v.b1 = 0.96300f * v.b1 + white * 0.2965164f;
                v.b2 = 0.57000f * v.b2 + white * 1.0526913f;
                out[c] = std::clamp (pinkScale * (v.b0 + v.b1 + v.b2 + white * 0.1848f), -1.0f, 1.0f);
                break;
            case noise::up:
            case noise::down: out[c] = v.sweep.lowPass (white); break;
            case noise::high: out[c] = v.sweep.highPass (white); break;
            case noise::band: out[c] = v.sweep.bandPass (white); break;
            case noise::crush:
                v.phase += noiseStep;
                if (v.phase >= 1.0f)
                {
                    v.phase -= 1.0f;
                    v.held = white;
                }
                out[c] = v.held;
                break;
            case noise::dust: out[c] = draw() < noiseDensity ? white : 0.0f; break;
            default: out[c] = white; break;
        }
    }
    left += noiseLevel * out[0];
    right += noiseLevel * out[1];
}

} // namespace fx

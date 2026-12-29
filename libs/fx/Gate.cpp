#include "fx/Gate.h"

#include <algorithm>
#include <cmath>

namespace fx
{

void Gate::prepare (double sampleRate) noexcept
{
    *this = Gate();
    rate = sampleRate;
    edge = 1.0f - (float) std::exp (-1.0 / (edgeSeconds * sampleRate));
}

void Gate::setEdge (double seconds) noexcept
{
    if (seconds == edgeTime)
        return;
    edgeTime = seconds;
    edge = 1.0f - (float) std::exp (-1.0 / (edgeTime * rate));
}

void Gate::process (float& left, float& right, double clockTick) noexcept
{
    if (! gateOn)
        return;
    double phase = std::fmod (clockTick, (double) gateDivision);
    if (phase < 0.0)
        phase += gateDivision;
    // Ouvert sur le debut de la division, ferme sur le reste.
    gateGain += edge * ((phase < gateOpen * gateDivision ? 1.0f : gateFloor) - gateGain);
    left *= gateGain;
    right *= gateGain;
}

void Drop::prepare (double sampleRate) noexcept
{
    *this = Drop();
    rate = sampleRate;
    edge = 1.0f - (float) std::exp (-1.0 / (edgeSeconds * sampleRate));
    reseed();
}

void Drop::setEdge (double seconds) noexcept
{
    if (seconds == edgeTime)
        return;
    edgeTime = seconds;
    edge = 1.0f - (float) std::exp (-1.0 / (edgeTime * rate));
}

void Drop::reseed() noexcept
{
    for (auto& draw : dropDraws) // xorshift : pas d'allocation, meme suite a chaque lancement
    {
        dropState ^= dropState << 13;
        dropState ^= dropState >> 17;
        dropState ^= dropState << 5;
        draw = (float) (dropState >> 8) / 16777216.0f;
    }
}

std::uint16_t Drop::holes() const noexcept
{
    unsigned result = 0;
    if (dropOn)
        for (std::size_t i = 0; i < dropDraws.size(); ++i)
            if (dropDraws[i] < dropDensity)
                result |= 1u << i;
    return (std::uint16_t) result;
}

void Drop::process (float& left, float& right, double clockTick) noexcept
{
    if (! dropOn)
        return;
    constexpr double bar = 96.0, slotTicks = bar / slots;
    double phase = std::fmod (clockTick, bar);
    if (phase < 0.0)
        phase += bar;
    const auto slot = (std::size_t) std::min (slots - 1, (int) (phase / slotTicks));
    // Un tirage par double croche : monter la densite ajoute des trous sans deplacer les autres.
    dropGain += edge * ((dropDraws[slot] < dropDensity ? 0.0f : 1.0f) - dropGain);
    left *= dropGain;
    right *= dropGain;
}

} // namespace fx

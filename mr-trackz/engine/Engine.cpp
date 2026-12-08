#include "engine/Engine.h"

#include "engine/Messages.h"

#include <algorithm>
#include <cmath>

namespace mrtrackz
{

namespace
{
    constexpr std::array<int, 3> lengths { 1, 2, 4 };
    constexpr float gainSnap = 1.0e-4f;
    constexpr double halfPi = 1.57079632679489661923;
}

void Engine::prepare (double sampleRate, double slowestBpm)
{
    *this = Engine();
    rate = sampleRate;
    clock.prepare (sampleRate);

    splice = std::max (1, (int) std::lround (spliceSeconds * sampleRate));
    const double barSeconds = 4.0 * 60.0 / slowestBpm;
    const auto loopMax = (std::size_t) std::ceil (lengths.back() * barSeconds * sampleRate);
    const auto ringSize = (std::size_t) std::ceil (barsInMemory * barSeconds * sampleRate) + (std::size_t) splice;

    ringL.assign (ringSize, 0.0f);
    ringR.assign (ringSize, 0.0f);
    for (auto& v : voices)
    {
        v.left.assign (loopMax, 0.0f);
        v.right.assign (loopMax, 0.0f);
    }
    gainCoeff = 1.0f - (float) std::exp (-1.0 / (gainSeconds * sampleRate));
}

void Engine::clockTick (double samplePos) noexcept
{
    clock.tick (samplePos);
    if (recapturePending && clock.running() && clock.onBar() && capture (clock.position()))
        recapturePending = false;
}

void Engine::control (int controller, int value) noexcept
{
    switch (controller)
    {
        case cc::shift:
            shiftHeld = value >= cc::pressed;
            break;
        case cc::master:
        {
            const int steps = value - cc::relativeCenter;
            if (shiftHeld) // SELECT : longueur de la prochaine capture
                lengthIndex = std::clamp (lengthIndex + steps, 0, (int) lengths.size() - 1);
            else
                moveFader (steps);
            break;
        }
        case cc::capture:
            if (value >= cc::pressed)
                pressCapture();
            break;
        default: // encodeurs d'effet, boutons A et B, CLEAR, appui de SELECT : slices 3 et 4
            break;
    }
}

void Engine::moveFader (int steps) noexcept
{
    const int before = fader;
    fader = std::clamp (fader + steps, 0, faderSteps);
    if (fader == before)
        return;

    const double x = (double) fader / faderSteps; // puissance constante
    targetA = fader == faderSteps ? 0.0f : (float) std::cos (x * halfPi);
    targetB = fader == 0 ? 0.0f : (float) std::sin (x * halfPi);

    if (before == 0 && ! hasLoop) // sortie de la butee A : capture automatique
        capture (clock.lastBar());
    else if (fader == 0) // retour en butee A : la boucle est relachee
        release();
}

void Engine::pressCapture() noexcept
{
    if (fader == 0 || ! hasLoop)
        capture (clock.lastBar()); // en butee A : aussitot, et un nouvel appui remplace
    else
        recapturePending = true;   // boucle audible : a la barre de mesure suivante
}

bool Engine::capture (std::int64_t barPos) noexcept
{
    if (barPos < 0 || ! clock.running() || ! clock.hasTempo())
        return false;

    const int bars = lengths[(std::size_t) lengthIndex];
    const auto length = (std::int64_t) std::llround (bars * ClockFollower::ticksPerBar * clock.samplesPerTick());
    const auto ringSize = (std::int64_t) ringL.size();
    const std::int64_t end = std::min ((std::int64_t) std::llround (clock.timeOf (barPos)), written);
    const std::int64_t begin = end - length;
    const std::int64_t oldest = std::max<std::int64_t> (0, written - ringSize);

    auto& v = voices[(std::size_t) (1 - current)];
    if (length <= splice || length > (std::int64_t) v.left.size() || begin - splice < oldest)
        return false; // pas assez de mesures en memoire, ou tempo sous le plus lent prevu

    auto ringAt = [ringSize] (std::int64_t i) { return (std::size_t) (i % ringSize); };
    for (std::int64_t i = 0; i < length; ++i)
    {
        v.left[(std::size_t) i] = ringL[ringAt (begin + i)];
        v.right[(std::size_t) i] = ringR[ringAt (begin + i)];
    }

    // Point de bouclage : la fin glisse vers ce qui precedait le debut, donc
    // le dernier echantillon rejoint le premier sans saut.
    for (int i = 0; i < splice; ++i)
    {
        const float w = (float) (i + 1) / (float) splice;
        const auto at = (std::size_t) (length - splice + i);
        const std::int64_t before = begin - splice + i;
        v.left[at] += w * (ringL[ringAt (before)] - v.left[at]);
        v.right[at] += w * (ringR[ringAt (before)] - v.right[at]);
    }

    v.length = (int) length;
    v.pos = (int) ((written - end) % length); // en phase avec la mesure en cours
    v.active = true;

    switchLeft = voices[(std::size_t) current].active ? splice : 0;
    if (switchLeft == 0)
        voices[(std::size_t) current].active = false;
    current = 1 - current;

    hasLoop = true;
    loopBars = bars;
    recapturePending = false;
    return true;
}

void Engine::release() noexcept
{
    hasLoop = false; // la voix s'eteint quand le gain de la boucle est retombe
    recapturePending = false;
}

void Engine::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept
{
    const auto ringSize = (std::int64_t) ringL.size();
    if (ringSize == 0)
        return;

    auto& now = voices[(std::size_t) current];
    auto& old = voices[(std::size_t) (1 - current)];

    for (int i = 0; i < numSamples; ++i)
    {
        const float l = inL[i], r = inR[i];
        const auto w = (std::size_t) (written % ringSize);
        ringL[w] = l;
        ringR[w] = r;
        ++written;

        gainA += gainCoeff * (targetA - gainA);
        gainB += gainCoeff * (targetB - gainB);
        if (std::abs (targetA - gainA) < gainSnap) gainA = targetA;
        if (std::abs (targetB - gainB) < gainSnap) gainB = targetB;

        float loopL = 0.0f, loopR = 0.0f;
        if (now.active)
        {
            float in = 1.0f;
            if (switchLeft > 0) // remplacement : l'ancienne voix s'efface sous la nouvelle
            {
                in = 1.0f - (float) switchLeft / (float) splice;
                loopL = (1.0f - in) * old.left[(std::size_t) old.pos];
                loopR = (1.0f - in) * old.right[(std::size_t) old.pos];
                if (++old.pos >= old.length) old.pos = 0;
                if (--switchLeft == 0) old.active = false;
            }
            loopL += in * now.left[(std::size_t) now.pos];
            loopR += in * now.right[(std::size_t) now.pos];
            if (++now.pos >= now.length) now.pos = 0;

            if (! hasLoop && gainB == 0.0f && targetB == 0.0f) // relachee et inaudible
            {
                now.active = false;
                old.active = false;
                switchLeft = 0;
            }
        }

        outL[i] = gainA * l + gainB * loopL;
        outR[i] = gainA * r + gainB * loopR;
    }
}

Status Engine::status() const noexcept
{
    Status s;
    s.bpm = clock.bpm();
    s.clockRunning = clock.running();
    s.countedFromStart = clock.countedFromStart();
    s.lengthBars = lengths[(std::size_t) lengthIndex];
    s.loop = hasLoop;
    s.loopBars = hasLoop ? loopBars : 0;
    s.recapturePending = recapturePending;
    s.fader = fader;
    s.faderSteps = faderSteps;
    return s;
}

} // namespace mrtrackz

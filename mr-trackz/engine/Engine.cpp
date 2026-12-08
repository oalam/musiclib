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
        v.player.prepare (sampleRate);
    }
    for (int i = 0; i < param::count; ++i)
        rawParams[(std::size_t) i] = param::neutral (i);
    fx.prepare (sampleRate);
    longPress = (std::int64_t) std::llround (longPressSeconds * sampleRate);
    applySettings();
    gainCoeff = 1.0f - (float) std::exp (-1.0 / (gainSeconds * sampleRate));
}

void Engine::clockStart() noexcept
{
    clock.start();
    for (auto& v : voices)
        if (v.active)
            v.player.resync (clock, true);
}

void Engine::clockContinue() noexcept
{
    clock.resume();
    for (auto& v : voices)
        if (v.active)
            v.player.resync (clock, false);
}

void Engine::clockTick (double samplePos) noexcept
{
    clock.tick (samplePos);
    if (clock.running() && clock.onBar())
        ++barsSinceFade;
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
            if (! shiftHeld)
                moveFader (steps);
            else if (menu.isOpen()) // SELECT, menu ouvert : lignes, ou valeur du reglage en edition
            {
                if (menu.turn (steps))
                    applySettings();
            }
            else // SELECT, menu ferme : longueur de la prochaine capture
                lengthIndex = std::clamp (lengthIndex + steps, 0, (int) lengths.size() - 1);
            break;
        }
        case cc::masterPush:
            pressSelect (value >= cc::pressed);
            break;
        case cc::buttonA:
        case cc::buttonB:
            if (value >= cc::pressed) // A ou B tenu : SELECT choisira une scene (slice 4), le menu se referme
                menu.close();
            break;
        case cc::capture:
            if (value >= cc::pressed)
                pressCapture();
            break;
        case cc::clear:
            clearHeld = value >= cc::pressed;
            break;
        default:
            if (controller >= cc::encoderFirst && controller <= cc::encoderLast)
                turnEncoder (controller - cc::encoderFirst, value - cc::relativeCenter);
            break;
    }
}

void Engine::turnEncoder (int index, int steps) noexcept
{
    auto& raw = rawParams[(std::size_t) index];
    if (clearHeld) // ERASE tenu : le parametre revient au neutre
        raw = param::neutral (index);
    else
        raw = std::clamp (raw + steps, 0, param::course);

    ParamValues values;
    for (int i = 0; i < param::count; ++i)
        values[(std::size_t) i] = param::value (i, rawParams[(std::size_t) i]);
    fx.setTargets (values);
    for (auto& v : voices) // vitesse et retrig se jouent dans le lecteur, pas dans les effets
    {
        v.player.setSpeed (values[param::spd]);
        v.player.setRetrig (values[param::rtrg]);
    }
}

void Engine::pressSelect (bool down) noexcept
{
    if (! down)
    {
        selectHeld = false;
        return;
    }
    if (! shiftHeld) // sans SHIFT l'encodeur maitre est le crossfader, son appui ne fait rien
        return;
    menu.press(); // l'appui agit aussitot ; tenu `longPressSeconds`, il referme tout (cf. process)
    selectHeld = true;
    selectSince = written;
}

void Engine::applySettings() noexcept
{
    const auto& v = menu.values();
    fx.setDelayTicks (menu::delayTicks[(std::size_t) v[menu::delayTime]]);
    fx.setDelayFeedback ((float) v[menu::delayFeedback] / 100.0f);
    fx.setResonance ((double) v[menu::resonance] / 100.0);
    for (auto& voice : voices)
        voice.player.setRetrigTicks (menu::retrigTicks[(std::size_t) v[menu::retrigDivision]]);
}

void Engine::moveFader (int steps) noexcept
{
    const int before = fader;
    fader = std::clamp (fader + steps, 0, faderSteps);
    if (fader == before)
        return;
    barsSinceFade = 0;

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

    // Apercu pour la fenetre : crete de chaque case.
    for (int b = 0; b < overviewBins; ++b)
    {
        float peak = 0.0f;
        for (std::int64_t i = b * length / overviewBins; i < (b + 1) * length / overviewBins; ++i)
            peak = std::max ({ peak, std::abs (v.left[(std::size_t) i]), std::abs (v.right[(std::size_t) i]) });
        peaks[(std::size_t) b] = peak;
    }
    ++overviewGeneration;

    v.length = (int) length;
    v.player.begin ((int) length, bars, (int) ((written - end) % length), barPos, clock); // en phase avec la mesure en cours
    v.active = true;

    switchLeft = voices[(std::size_t) current].active ? splice : 0;
    if (switchLeft == 0)
        voices[(std::size_t) current].active = false;
    current = 1 - current;

    hasLoop = true;
    loopBars = bars;
    loopBpm = clock.bpm();
    recapturePending = false;
    return true;
}

void Engine::release() noexcept
{
    hasLoop = false; // la voix s'eteint quand le gain de la boucle est retombe
    recapturePending = false;
}

void Engine::render (Voice& v, float gain, float& l, float& r) noexcept
{
    std::array<SlicePlayer::Tap, 2> taps;
    const int n = v.player.next (written - 1, clock, taps);
    for (int i = 0; i < n; ++i)
    {
        const auto& tap = taps[(std::size_t) i];
        const float g = gain * tap.gain;
        const auto at = (std::size_t) tap.pos;
        if (tap.frac == 0.0f) // vitesse d'origine : l'echantillon tel quel
        {
            l += g * v.left[at];
            r += g * v.right[at];
        }
        else // vitesse changee : interpolation lineaire vers l'echantillon suivant
        {
            const auto after = at + 1 < (std::size_t) v.length ? at + 1 : 0;
            l += g * (v.left[at] + tap.frac * (v.left[after] - v.left[at]));
            r += g * (v.right[at] + tap.frac * (v.right[after] - v.right[at]));
        }
    }
}

void Engine::process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept
{
    const auto ringSize = (std::int64_t) ringL.size();
    if (ringSize == 0)
        return;

    auto& now = voices[(std::size_t) current];
    auto& old = voices[(std::size_t) (1 - current)];
    if (clock.hasTempo())
        fx.setSamplesPerTick (clock.samplesPerTick());
    if (selectHeld && written - selectSince >= longPress) // appui long sur SELECT
    {
        menu.close();
        selectHeld = false;
    }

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
                render (old, 1.0f - in, loopL, loopR);
                if (--switchLeft == 0) old.active = false;
            }
            render (now, in, loopL, loopR);
            fx.process (loopL, loopR);

            if (! hasLoop && gainB == 0.0f && targetB == 0.0f) // relachee et inaudible
            {
                now.active = false;
                old.active = false;
                switchLeft = 0;
                fx.clearTails();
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
    const auto& v = voices[(std::size_t) current];
    s.loopBpm = hasLoop ? loopBpm : 0.0;
    s.loopPhase = hasLoop && v.length > 0 ? (float) v.player.position() / (float) v.length : 0.0f;
    s.overviewGeneration = overviewGeneration;
    s.barsSinceFade = barsSinceFade;
    s.program = program;
    for (int i = 0; i < param::count; ++i)
        s.params[(std::size_t) i] = param::value (i, rawParams[(std::size_t) i]);
    s.menu = menu.view();
    return s;
}

} // namespace mrtrackz

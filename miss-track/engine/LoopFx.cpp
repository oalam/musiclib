#include "engine/LoopFx.h"

#include <algorithm>
#include <cmath>

namespace misstrack
{

namespace
{
    constexpr float snap = 1.0e-4f;
    constexpr float halfPi = 1.57079632679f;
}

void LoopFx::prepare (double sampleRate)
{
    *this = LoopFx();
    rate = sampleRate;
    smoothing = 1.0f - (float) std::exp (-(double) controlInterval / (smoothingSeconds * sampleRate));

    lofi.prepare (sampleRate);
    filter.prepare (sampleRate);
    kill.prepare (sampleRate);
    gate.prepare (sampleRate);
    duck.prepare (sampleRate);
    drop.prepare (sampleRate);
    comb.prepare (sampleRate);
    noise.prepare (sampleRate);
    flanger.prepare (sampleRate);
    chorus.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate, reverbSeconds);
    limiter.prepare (sampleRate);
}

void LoopFx::setTailLowCut (double hz) noexcept
{
    if (hz == lowCutHz)
        return;
    lowCutHz = hz;
    for (auto& f : lowCut)
    {
        f.reset();
        if (hz > 0.0)
            f.set (hz, 0.707, rate);
    }
}

void LoopFx::clearTails() noexcept
{
    delay.clear();
    if (reverb.on())
        reverb.clear();
}

void LoopFx::update() noexcept
{
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        values[i] += smoothing * (targets[i] - values[i]);
        if (std::abs (targets[i] - values[i]) < snap)
            values[i] = targets[i];
    }

    // Les seconds a crans lisent leur cible, pas la valeur lissee : un cran ne glisse pas.
    const bool timed = samplesPerTick > 0.0; // GATE, DROP et FLNG suivent la clock : sans tempo, hors circuit
    lofi.update (values[param::lofi]);
    filter.update (values[param::filt], resonance);
    kill.update (values[param::kill]);
    gate.update (timed, values[param::gate], param::gateTicks[(std::size_t) param::notch (targets[param::gate2], param::gateDivisions)]);
    drop.update (timed, values[param::drop]);
    duck.update (values[param::duck], values[param::duck2]);
    delay.updateRise (delay.running() ? param::riseSteps (values[param::rise]) : 0);

    // GAIN : de - 12 a + 12 dB, avant le limiteur.
    const float gain = values[param::gain];
    gainOn = gain != 0.0f;
    gainLevel = (float) std::pow (10.0, param::gainDb * gain / 20.0);

    noise.update (values[param::noise], param::notch (targets[param::noise2], param::noiseTypes), timed, samplesPerTick, controlInterval);
    flanger.update (timed, values[param::flng], param::flngTicks[(std::size_t) param::notch (targets[param::flng2], param::flngRates)]);
    chorus.update (values[param::chor], values[param::chor2]);
    comb.update (values[param::comb], param::notch (targets[param::comb2], param::combNotes));
}

void LoopFx::process (float& left, float& right, float direct) noexcept
{
    duckIn = direct;
    if (--countdown <= 0)
    {
        countdown = controlInterval;
        update();
    }

    for (const int insert : order)
    {
        switch (insert)
        {
            case param::lofi: lofi.process (left, right); break;
            case param::filt: filter.process (left, right); break;
            case param::kill: kill.process (left, right); break;
            case param::gate: gate.process (left, right, clockTick); break;
            case param::duck: duck.process (left, right, duckIn); break;
            case param::drop: drop.process (left, right, clockTick); break;
            case param::comb: comb.process (left, right); break;
            case param::noise: noise.process (left, right); break;
            case param::flng: flanger.process (left, right, clockTick); break;
            case param::chor: chorus.process (left, right); break;
            default: break;
        }
    }

    // Delay, apres la chaine. DLY : niveau du retour. FRZ : le retour monte a plein niveau et
    // la boucle seche s'efface, a puissance constante ; a fond on n'entend que le fragment gele.
    constexpr float silence = 1.0e-5f;
    const float reverbSend = values[param::rev];
    bool engaged = lofi.on() || filter.mode() != 0 || kill.on() || gate.on() || duck.on() || drop.on() || comb.on() || noise.on() || flanger.on() || chorus.on() || values[param::grain] > 0.0f; // un effet est en circuit : le limiteur aussi
    if (samplesPerTick > 0.0)
        clockTick += 1.0 / samplesPerTick;
    const bool cut = lowCutHz > 0.0; // coupe-bas a l'entree du delay et de la reverb

    if (! delay.running() && samplesPerTick > 0.0)
        delay.start (delayTicks * samplesPerTick);
    if (delay.running())
    {
        float l = 0.0f, r = 0.0f;
        const float freeze = values[param::frz], level = values[param::dly];
        if (cut)
            delay.process (lowCut[0].highPass (left), lowCut[1].highPass (right), l, r, delayTicks * samplesPerTick, freeze, delayFeedback);
        else
            delay.process (left, right, l, r, delayTicks * samplesPerTick, freeze, delayFeedback);
        engaged = engaged || freeze > 0.0f || level > 0.0f;
        if (freeze > 0.0f)
        {
            const float dry = std::cos (freeze * halfPi);
            const float wet = level + (1.0f - level) * std::sin (freeze * halfPi);
            left = dry * left + wet * l;
            right = dry * right + wet * r;
        }
        else if (level > 0.0f)
        {
            left += level * l;
            right += level * r;
        }
    }

    if (! reverb.on() && reverbSend > 0.0f)
        reverb.start();
    if (reverb.on())
    {
        float l = 0.0f, r = 0.0f;
        const float send = reverbSend * 0.5f * (left + right);
        reverb.process (cut ? lowCut[2].highPass (send) : send, l, r);
        if (reverbSend == 0.0f && targets[param::rev] == 0.0f && reverb.level() < silence)
            reverb.clear();
        left += l;
        right += r;
        engaged = true;
    }

    if (gainOn)
    {
        left *= gainLevel;
        right *= gainLevel;
        engaged = true;
    }
    limiter.process (left, right, engaged);
}

} // namespace misstrack

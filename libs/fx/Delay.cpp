#include "fx/Delay.h"

#include <algorithm>

namespace fx
{

void Delay::prepare (double sampleRate, double maxSeconds)
{
    *this = Delay();
    rate = sampleRate;
    const auto second = (std::size_t) std::ceil (sampleRate * maxSeconds) + 4;
    delayL.assign (second, 0.0f);
    delayR.assign (second, 0.0f);
    riseWindow = (int) std::lround (riseWindowSeconds * sampleRate);
    riseL.assign ((std::size_t) riseWindow + 4, 0.0f);
    riseR.assign ((std::size_t) riseWindow + 4, 0.0f);
    dampLowCoeff = 1.0f - (float) std::exp (-2.0 * pi * 6000.0 / sampleRate);
    dampHighCoeff = 1.0f - (float) std::exp (-2.0 * pi * 120.0 / sampleRate);
}

void Delay::clear() noexcept
{
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
    dampLowL = dampLowR = dampHighL = dampHighR = 0.0f;
    std::fill (riseL.begin(), riseL.end(), 0.0f);
    std::fill (riseR.begin(), riseR.end(), 0.0f);
    for (auto& f : riseFilter) f.reset();
    for (auto& f : loopHigh) f.reset();
    for (auto& f : loopLow) f.reset();
}

void Delay::setLoopFilters (double highPassHz, double lowPassHz) noexcept
{
    const double high = std::max (0.0, highPassHz);
    const double low = std::min (lowPassHz, loopLowPassOff);
    if (high != loopHighHz)
    {
        if (loopHighHz <= 0.0 || high <= 0.0)
            for (auto& f : loopHigh) f.reset();
        if (high > 0.0)
            for (auto& f : loopHigh) f.set (high, 0.707, rate);
        loopHighHz = high;
    }
    if (low != loopLowHz)
    {
        if (loopLowHz >= loopLowPassOff || low >= loopLowPassOff)
            for (auto& f : loopLow) f.reset();
        if (low < loopLowPassOff)
            for (auto& f : loopLow) f.set (low, 0.707, rate);
        loopLowHz = low;
    }
}

void Delay::updateRise (int steps) noexcept
{
    // Le retard des tetes glisse de `ratio - 1` echantillon par echantillon : la ligne courte est
    // relue `ratio` fois plus vite.
    if (steps != 0 && ! riseOn && riseMix == 0.0f)
    {
        std::fill (riseL.begin(), riseL.end(), 0.0f);
        std::fill (riseR.begin(), riseR.end(), 0.0f);
        for (auto& f : riseFilter) f.reset();
        risePhase = 0.0;
    }
    riseOn = steps != 0;
    if (riseOn && steps != riseSteps)
    {
        const double ratio = std::pow (2.0, steps / 12.0);
        riseStep = (ratio - 1.0) / (double) riseWindow;
        riseUp = steps > 0;
        for (auto& f : riseFilter)
            f.set (riseUp ? 0.45 * rate / ratio : riseLowHz, 0.707, rate);
    }
    riseSteps = steps;
}

void Delay::process (float inL, float inR, float& outL, float& outR, double length, float freeze, float delayFeedback) noexcept
{
    const auto size = (int) delayL.size();
    const double target = std::clamp (length, 1.0, (double) size - 2.0);
    delayLength += 0.0005 * (target - delayLength); // le temps glisse quand le tempo change, sans clic

    double at = (double) delayWrite - delayLength;
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    outL = delayL[(std::size_t) i0] + frac * (delayL[(std::size_t) i1] - delayL[(std::size_t) i0]);
    outR = delayR[(std::size_t) i0] + frac * (delayR[(std::size_t) i1] - delayR[(std::size_t) i0]);

    // Le signal entre a plein niveau. Gel : l'entree se ferme, la reinjection monte a 100 %,
    // la couleur du retour s'efface.
    const float open = 1.0f - freeze;
    const float feedback = delayFeedback + (1.0f - delayFeedback) * freeze;

    auto colour = [this, open] (float x, float& low, float& high) noexcept
    {
        low += dampLowCoeff * (x - low);     // aigu adouci
        high += dampHighCoeff * (low - high); // grave allege
        return x + open * (low - high - x);
    };
    // Garde-fou du retour : transparent jusqu'a la pleine echelle, borne a 2 au-dela, pour
    // qu'une reinjection proche de 100 % ne s'emballe pas sous un signal qui entre a plein niveau.
    auto bound = [] (float x) noexcept
    {
        const float a = std::abs (x);
        return a <= 1.0f ? x : std::copysign (1.0f + std::tanh (a - 1.0f), x);
    };
    float fbL = outL, fbR = outR;
    if (riseOn || riseMix > 0.0f)
        riseShift (fbL, fbR);
    if (pingPong)
    {
        // L'entree en mono dans la ligne gauche ; chaque ligne reinjecte dans l'autre.
        inL = 0.5f * (inL + inR);
        inR = 0.0f;
        std::swap (fbL, fbR);
    }
    float writeL = open * inL + bound (feedback * colour (fbL, dampLowL, dampHighL));
    float writeR = open * inR + bound (feedback * colour (fbR, dampLowR, dampHighR));
    if (loopHighHz > 0.0)
    {
        writeL = loopHigh[0].highPass (writeL);
        writeR = loopHigh[1].highPass (writeR);
    }
    if (loopLowHz < loopLowPassOff)
    {
        writeL = loopLow[0].lowPass (writeL);
        writeR = loopLow[1].lowPass (writeR);
    }
    delayL[(std::size_t) delayWrite] = writeL;
    delayR[(std::size_t) delayWrite] = writeR;
    if (++delayWrite >= size)
        delayWrite = 0;
}

void Delay::riseShift (float& fbL, float& fbR) noexcept
{
    riseMix += riseGlide * ((riseOn ? 1.0f : 0.0f) - riseMix);
    if (! riseOn && riseMix < 1.0e-4f)
    {
        riseMix = 0.0f;
        return;
    }

    // Prise en avance d'une demi-fenetre sur celle qu'on entend.
    const auto size = (int) delayL.size();
    const double half = 0.5 * (double) riseWindow;
    double at = (double) delayWrite - std::max (1.0, delayLength - half);
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    float inL = delayL[(std::size_t) i0] + frac * (delayL[(std::size_t) i1] - delayL[(std::size_t) i0]);
    float inR = delayR[(std::size_t) i0] + frac * (delayR[(std::size_t) i1] - delayR[(std::size_t) i0]);
    inL = riseUp ? riseFilter[0].lowPass (inL) : riseFilter[0].highPass (inL);
    inR = riseUp ? riseFilter[1].lowPass (inR) : riseFilter[1].highPass (inR);

    const auto length = (int) riseL.size();
    riseL[(std::size_t) riseWrite] = inL;
    riseR[(std::size_t) riseWrite] = inR;

    // Deux tetes : le retard de chacune glisse de la fenetre a 0 (vers le haut) ou de 0 a la
    // fenetre (vers le bas), et son gain s'annule au saut.
    float shiftedL = 0.0f, shiftedR = 0.0f;
    for (int head = 0; head < 2; ++head)
    {
        double p = risePhase + 0.5 * head;
        if (p >= 1.0)
            p -= 1.0;
        const float s = std::sin ((float) (pi * p));
        const float gain = s * s;
        double from = (double) riseWrite - (double) riseWindow * (1.0 - p);
        if (from < 0.0)
            from += length;
        const int j0 = (int) from;
        const int j1 = j0 + 1 < length ? j0 + 1 : 0;
        const auto f = (float) (from - j0);
        shiftedL += gain * (riseL[(std::size_t) j0] + f * (riseL[(std::size_t) j1] - riseL[(std::size_t) j0]));
        shiftedR += gain * (riseR[(std::size_t) j0] + f * (riseR[(std::size_t) j1] - riseR[(std::size_t) j0]));
    }
    risePhase += riseStep;
    risePhase -= std::floor (risePhase);
    if (++riseWrite >= length)
        riseWrite = 0;

    fbL += riseMix * (shiftedL - fbL);
    fbR += riseMix * (shiftedR - fbR);
}

} // namespace fx

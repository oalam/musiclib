#include "engine/AudioClock.h"

#include <algorithm>
#include <cmath>

namespace misstrack
{

namespace
{
    constexpr double envelopeRate = 500.0;   // pas de la courbe d'attaques par seconde
    constexpr double lowCutHz = 150.0;       // le grave ecoute a part : le kick porte le temps
    constexpr double energyFloor = 1.0e-7;   // -70 dB : sous ce niveau, rien ne compte comme une attaque
    constexpr float fullWeight = 0.5f;       // poids de la bande entiere a cote du grave
    constexpr int lagsPerHop = 2;            // autocorrelations calculees par pas : le calcul s'etale
    constexpr int refineSpan = 6;            // pas explores de part et d'autre de 4 temps
    constexpr double minCorrelation = 0.15;  // autocorrelation au temps, rapportee a la puissance
    constexpr double minContrast = 1.4;      // pic de la courbe repliee, rapporte a sa moyenne (autour de 2 sur un vrai morceau)
    constexpr double periodTolerance = 0.01; // ecart de periode admis entre deux mesures
    constexpr double phaseTolerance = 0.06;  // ecart de place admis, en fraction de temps
    constexpr double follow = 0.25;          // part de l'ecart corrigee a chaque mesure
    constexpr int accentHops = 24;           // pas ecoutes apres chaque temps pour deviner le « 1 » (environ 50 ms)
    constexpr int lockAfter = 6;             // mesures de suite qui s'accordent avant d'accrocher (environ 1 s)
    constexpr int relockAfter = 60;          // mesures de suite en desaccord avant de repartir (environ 10 s : plus que la fenetre)
    constexpr double pi = 3.14159265358979323846;

    /** Sommet d'une parabole par trois points voisins, en fraction de pas autour du milieu. */
    double peakOffset (double before, double middle, double after) noexcept
    {
        const double bend = before - 2.0 * middle + after;
        return bend < 0.0 ? std::clamp (0.5 * (before - after) / bend, -0.5, 0.5) : 0.0;
    }
}

void AudioClock::prepare (double sampleRate) noexcept
{
    *this = AudioClock();
    rate = sampleRate;
    hop_ = std::max (1, (int) std::lround (sampleRate / envelopeRate));
    const double perSecond = sampleRate / hop_;
    lagMin = (int) std::floor (perSecond * 60.0 / maxBpm) + 1; // maxBpm exclu
    lagMax = std::min ((int) std::floor (perSecond * 60.0 / minBpm), lagMin + maxLags - 1);
    lowCoeff = 1.0f - (float) std::exp (-2.0 * pi * lowCutHz / sampleRate);
}

void AudioClock::reset() noexcept
{
    const double r = rate;
    prepare (r);
}

double AudioClock::bpm() const noexcept
{
    return isLocked && beatSamples > 0.0 ? rate * 60.0 / beatSamples : 0.0;
}

bool AudioClock::takeStart() noexcept
{
    const bool pending = startPending;
    startPending = false;
    return pending;
}

bool AudioClock::nextTick (double before, double& time) noexcept
{
    if (! isLocked || next >= before)
        return false;
    time = next;
    next += beatSamples / ticksPerBeat;
    ++ticksOut;
    return true;
}

void AudioClock::process (const float* left, const float* right, int numSamples, std::int64_t startPos) noexcept
{
    if (hops == 0 && inHop == 0)
        base = startPos;
    for (int i = 0; i < numSamples; ++i)
    {
        const float mono = 0.5f * (left[i] + right[i]);
        low += lowCoeff * (mono - low);
        low2 += lowCoeff * (low - low2);
        sumLow += (double) low2 * low2;
        sumFull += (double) mono * mono;
        if (++inHop == hop_)
            finishHop();
    }
}

void AudioClock::finishHop() noexcept
{
    // Attaque : hausse du niveau d'un pas au suivant, en log, dans le grave et sur la bande entiere.
    const auto levelLow = (float) std::log (sumLow / hop_ + energyFloor);
    const auto levelFull = (float) std::log (sumFull / hop_ + energyFloor);
    float rise = 0.0f, lowRise = 0.0f;
    if (hops > 0)
    {
        lowRise = std::max (0.0f, levelLow - lastLow);
        rise = lowRise + fullWeight * std::max (0.0f, levelFull - lastFull);
    }
    lastLow = levelLow;
    lastFull = levelFull;

    ring[(std::size_t) (hops & (ringSize - 1))] = rise;
    kick[(std::size_t) (hops & (ringSize - 1))] = lowRise;
    loud[(std::size_t) (hops & (ringSize - 1))] = (float) (sumFull / hop_);
    sumLow = sumFull = 0.0;
    inHop = 0;
    ++hops;

    if (stage == 0)
        beginAnalysis();
    else
        stepAnalysis();
}

void AudioClock::beginAnalysis() noexcept
{
    length = (int) std::min<std::int64_t> (hops, windowMax);
    if (length < windowMin)
        return;
    first = hops - length;

    double sum = 0.0;
    for (int j = 0; j < length; ++j)
        sum += at (j);
    mean = (float) (sum / length);
    power = correlation (0);
    if (power <= 0.0) // silence : rien a mesurer
    {
        conclude (false, {});
        return;
    }
    stage = 1;
    lagOrigin = lag = lagMin;
    lagEnd = lagMax;
}

double AudioClock::correlation (int shift) const noexcept
{
    double sum = 0.0;
    for (int j = shift; j < length; ++j)
        sum += (double) (at (j) - mean) * (double) (at (j - shift) - mean);
    return sum / (length - shift);
}

void AudioClock::stepAnalysis() noexcept
{
    for (int i = 0; i < lagsPerHop && lag <= lagEnd; ++i, ++lag)
        corr[(std::size_t) (lag - lagOrigin)] = correlation (lag);
    if (lag <= lagEnd)
        return;

    // Le decalage le mieux correle de la plage, affine entre deux pas.
    const int count = lagEnd - lagOrigin + 1;
    int best = 0;
    for (int i = 1; i < count; ++i)
        if (corr[(std::size_t) i] > corr[(std::size_t) best])
            best = i;
    double peak = lagOrigin + best;
    if (best > 0 && best < count - 1)
        peak += peakOffset (corr[(std::size_t) (best - 1)], corr[(std::size_t) best], corr[(std::size_t) (best + 1)]);

    if (stage == 1)
    {
        if (corr[(std::size_t) best] < minCorrelation * power)
        {
            stage = 0;
            conclude (false, {});
            return;
        }
        // Meme recherche autour de 4 temps : quatre fois plus fine sur la periode.
        coarse = peak;
        stage = 2;
        const int center = (int) std::lround (4.0 * coarse);
        lagOrigin = lag = center - refineSpan;
        lagEnd = center + refineSpan;
        return;
    }

    Fit fit;
    const bool inside = best > 0 && best < count - 1;
    fit.period = inside ? peak / 4.0 : coarse;
    stage = 0;
    conclude (foldPhase (fit), fit);
}

bool AudioClock::foldPhase (Fit& fit) const noexcept
{
    // La courbe repliee sur la periode : les attaques qui reviennent a chaque temps s'empilent.
    std::array<double, bins> folded {};
    double total = 0.0;
    for (int j = 0; j < length; ++j)
    {
        const double t = (double) (first + j);
        const double turn = t / fit.period;
        const double place = (turn - std::floor (turn)) * bins;
        const int bin = (int) place % bins;
        const double part = place - std::floor (place);
        const double value = kick[(std::size_t) ((first + j) & (ringSize - 1))]; // le grave seul : le kick, pas le charley
        folded[(std::size_t) bin] += value * (1.0 - part);
        folded[(std::size_t) ((bin + 1) % bins)] += value * part;
        total += value;
    }
    if (total <= 0.0)
        return false;

    auto smooth = [&folded] (int i)
    {
        return 0.25 * folded[(std::size_t) ((i + bins - 1) % bins)] + 0.5 * folded[(std::size_t) ((i + bins) % bins)]
             + 0.25 * folded[(std::size_t) ((i + 1) % bins)];
    };
    int best = 0;
    double top = smooth (0);
    for (int i = 1; i < bins; ++i)
        if (const double v = smooth (i); v > top)
        {
            top = v;
            best = i;
        }
    if (top < minContrast * total / bins)
        return false;

    const double phase = (best + peakOffset (smooth (best - 1), top, smooth (best + 1))) / bins * fit.period;
    const double center = (double) first + 0.5 * length;
    const auto middle = (std::int64_t) std::llround ((center - phase) / fit.period);
    fit.beat = phase + (double) middle * fit.period;

    // Le « 1 » : des 4 temps, celui qui sonne le plus fort sur la fenetre (un accent, une cymbale).
    std::array<double, 4> strength {};
    std::array<int, 4> seen {};
    const auto from = (std::int64_t) std::ceil (((double) first + 2.0 - phase) / fit.period);
    for (std::int64_t k = from;; ++k)
    {
        const auto hop = (std::int64_t) std::llround (phase + (double) k * fit.period);
        if (hop + accentHops >= first + length)
            break;
        double hit = 0.0;
        for (std::int64_t h = hop; h < hop + accentHops; ++h)
            hit += loud[(std::size_t) (h & (ringSize - 1))];
        const auto which = (std::size_t) (((k % 4) + 4) % 4);
        strength[which] += hit;
        ++seen[which];
    }
    std::size_t one = 0;
    double strongest = -1.0;
    for (std::size_t c = 0; c < 4; ++c)
        if (const double v = seen[c] > 0 ? strength[c] / seen[c] : 0.0; v > strongest)
        {
            strongest = v;
            one = c;
        }
    // Premiere barre de la fenetre : le premier temps de ce rang.
    std::int64_t k = from;
    while ((std::size_t) (((k % 4) + 4) % 4) != one)
        ++k;
    fit.downbeat = phase + (double) k * fit.period;
    return true;
}

bool AudioClock::agree (const Fit& a, const Fit& b) const noexcept
{
    if (std::abs (a.period - b.period) > periodTolerance * a.period)
        return false;
    const double turns = (b.beat - a.beat) / a.period;
    return std::abs (turns - std::round (turns)) < phaseTolerance;
}

void AudioClock::conclude (bool confident, const Fit& fit) noexcept
{
    if (! confident)
    {
        havePrevious = false; // accroche : la grille continue seule
        agreements = 0;
        return;
    }
    agreements = havePrevious && agree (previous, fit) ? agreements + 1 : 0;

    if (isLocked)
    {
        // La grille en cours, vue comme une mesure : un temps de la grille et sa periode, en pas.
        const double tickSpan = beatSamples / ticksPerBeat;
        const double toBeat = (double) ((ticksPerBeat - ticksOut % ticksPerBeat) % ticksPerBeat);
        Fit grid;
        grid.period = beatSamples / hop_;
        grid.beat = (next + toBeat * tickSpan - (double) base) / hop_;
        if (agree (grid, fit))
        {
            const double turns = (fit.beat - grid.beat) / grid.period;
            const double error = (turns - std::round (turns)) * beatSamples;
            beatSamples += follow * (fit.period * hop_ - beatSamples);
            next += follow * error;
            disagreements = 0;
        }
        else if (++disagreements >= relockAfter && agreements >= lockAfter)
            lock (fit); // un autre morceau : la grille repart
    }
    else if (agreements >= lockAfter)
        lock (fit);

    previous = fit;
    havePrevious = true;
}

void AudioClock::lock (const Fit& fit) noexcept
{
    isLocked = true;
    startPending = true;
    disagreements = 0;
    agreements = 0;
    beatSamples = fit.period * hop_;
    next = toSamples (fit.downbeat);
    ticksOut = 0;
}

} // namespace misstrack

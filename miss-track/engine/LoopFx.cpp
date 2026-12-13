#include "engine/LoopFx.h"

#include <algorithm>
#include <cmath>

namespace misstrack
{

namespace
{
    constexpr double pi = 3.14159265358979323846;
    constexpr float snap = 1.0e-4f;
    constexpr float halfPi = 1.57079632679f;

    double sweep (double from, double to, double x) noexcept { return from * std::pow (to / from, x); }
}

void Svf::set (double cutoffHz, double q, double sampleRate) noexcept
{
    const double g = std::tan (pi * std::min (cutoffHz, 0.45 * sampleRate) / sampleRate);
    const double kk = 1.0 / q;
    const double d = 1.0 / (1.0 + g * (g + kk));
    k = (float) kk;
    a1 = (float) d;
    a2 = (float) (g * d);
    a3 = (float) (g * g * d);
}

void LoopFx::prepare (double sampleRate)
{
    *this = LoopFx();
    rate = sampleRate;
    smoothing = 1.0f - (float) std::exp (-(double) controlInterval / (smoothingSeconds * sampleRate));

    const auto second = (std::size_t) std::ceil (sampleRate) + 4; // une noire a 60 BPM, bien au-dela du 1/4 a 120
    delayL.assign (second, 0.0f);
    delayR.assign (second, 0.0f);
    riseWindow = (int) std::lround (riseWindowSeconds * sampleRate);
    riseL.assign ((std::size_t) riseWindow + 4, 0.0f);
    riseR.assign ((std::size_t) riseWindow + 4, 0.0f);
    dampLowCoeff = 1.0f - (float) std::exp (-2.0 * pi * 6000.0 / sampleRate);
    dampHighCoeff = 1.0f - (float) std::exp (-2.0 * pi * 120.0 / sampleRate);

    // Longueurs premieres entre elles, de 30 a 62 ms, pour une queue dense sans battement.
    constexpr std::array<int, reverbLines> lengths { 1423, 1637, 1871, 2083, 2311, 2539, 2749, 2971 };
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const auto n = (std::size_t) std::lround (lengths[i] * sampleRate / 48000.0);
        lines[i].buffer.assign (n, 0.0f);
        lines[i].gain = (float) std::pow (10.0, -3.0 * (double) n / (reverbSeconds * sampleRate));
    }
    constexpr std::array<int, 2> diffusion { 225, 341 };
    for (std::size_t i = 0; i < diffusers.size(); ++i)
        diffusers[i].buffer.assign ((std::size_t) std::lround (diffusion[i] * sampleRate / 48000.0), 0.0f);
    reverbDamp = 1.0f - (float) std::exp (-2.0 * pi * 5000.0 / sampleRate);
    limiterStep = (float) (1.0 / (limiterRecovery * sampleRate));

    edge = 1.0f - (float) std::exp (-1.0 / (edgeSeconds * sampleRate));
    reseedDrop();
    duckBand.set (duckBandHz, 0.707, sampleRate);
    duckAttack = 1.0f - (float) std::exp (-1.0 / (duckAttackSeconds * sampleRate));
    const auto longest = (std::size_t) std::ceil (sampleRate / param::combLowHz) + 4; // la note la plus grave
    combL.assign (longest, 0.0f);
    combR.assign (longest, 0.0f);
    combDamp = 1.0f - (float) std::exp (-2.0 * pi * 5000.0 / sampleRate);
    const auto flanger = (std::size_t) std::lround (512.0 * sampleRate / 48000.0); // 6 ms a 48 kHz = 288 echantillons
    flngL.assign (flanger, 0.0f);
    flngR.assign (flanger, 0.0f);
    flngLowCoeff = 1.0f - (float) std::exp (-2.0 * pi * flngFeedbackHz / sampleRate);
    const auto chorus = (std::size_t) std::lround (1024.0 * sampleRate / 48000.0); // 12 + 4 ms a 48 kHz = 768 echantillons
    chorL.assign (chorus, 0.0f);
    chorR.assign (chorus, 0.0f);
    chorCenter = (float) (0.001 * param::chorCenterMs * sampleRate);
    chorHigh[0].set (param::chorLowHz, 0.5412, sampleRate); // Butterworth 24 dB, comme KILL
    chorHigh[1].set (param::chorLowHz, 0.5412, sampleRate);
    chorHigh[2].set (param::chorLowHz, 1.3066, sampleRate);
    chorHigh[3].set (param::chorLowHz, 1.3066, sampleRate);
}

void LoopFx::reseedDrop() noexcept
{
    for (auto& draw : dropDraws) // xorshift : pas d'allocation, meme suite a chaque lancement
    {
        dropState ^= dropState << 13;
        dropState ^= dropState >> 17;
        dropState ^= dropState << 5;
        draw = (float) (dropState >> 8) / 16777216.0f;
    }
}

void LoopFx::restartNoise() noexcept
{
    noiseVoices[0] = NoiseVoice { noiseSeedL };
    noiseVoices[1] = NoiseVoice { noiseSeedR };
    noisePos = 0.0f; // la montee repart du bas
    for (auto& v : noiseVoices) // les coefficients du filtre repartent avec la voix : reposes au prochain `update`
        v.sweep.set (param::noiseLowHz, noiseQ, rate);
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
    clearDelay();
    if (reverbOn)
        clearReverb();
}

void LoopFx::clearDelay() noexcept
{
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
    dampLowL = dampLowR = dampHighL = dampHighR = 0.0f;
    std::fill (riseL.begin(), riseL.end(), 0.0f);
    std::fill (riseR.begin(), riseR.end(), 0.0f);
    for (auto& f : riseFilter) f.reset();
}

void LoopFx::clearReverb() noexcept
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

void LoopFx::delay (float inL, float inR, float& outL, float& outR) noexcept
{
    const auto size = (int) delayL.size();
    const double target = std::clamp (delayTicks * samplesPerTick, 1.0, (double) size - 2.0);
    delayLength += 0.0005 * (target - delayLength); // le temps glisse quand le tempo change, sans clic

    double at = (double) delayWrite - delayLength;
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    outL = delayL[(std::size_t) i0] + frac * (delayL[(std::size_t) i1] - delayL[(std::size_t) i0]);
    outR = delayR[(std::size_t) i0] + frac * (delayR[(std::size_t) i1] - delayR[(std::size_t) i0]);

    // La boucle entre a plein niveau. FRZ : l'entree se ferme, le feedback monte a 100 %,
    // la couleur du retour s'efface : le fragment qui vient de passer tourne sans s'user.
    const float freeze = values[param::frz];
    const float open = 1.0f - freeze;
    const float feedback = delayFeedback + (1.0f - delayFeedback) * freeze;

    auto colour = [this, open] (float x, float& low, float& high) noexcept
    {
        low += dampLowCoeff * (x - low);     // aigu adouci
        high += dampHighCoeff * (low - high); // grave allege
        return x + open * (low - high - x);
    };
    // Garde-fou du retour : transparent jusqu'a la pleine echelle, borne a 2 au-dela, pour
    // qu'un feedback proche de 100 % ne s'emballe pas sous une boucle qui entre a plein niveau.
    auto bound = [] (float x) noexcept
    {
        const float a = std::abs (x);
        return a <= 1.0f ? x : std::copysign (1.0f + std::tanh (a - 1.0f), x);
    };
    float fbL = outL, fbR = outR;
    if (riseOn || riseMix > 0.0f)
        riseShift (fbL, fbR);
    delayL[(std::size_t) delayWrite] = open * inL + bound (feedback * colour (fbL, dampLowL, dampHighL));
    delayR[(std::size_t) delayWrite] = open * inR + bound (feedback * colour (fbR, dampLowR, dampHighR));
    if (++delayWrite >= size)
        delayWrite = 0;
}

void LoopFx::riseShift (float& fbL, float& fbR) noexcept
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

void LoopFx::reverb (float in, float& outL, float& outR) noexcept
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

    std::array<float, reverbLines> out;
    float sum = 0.0f;
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        auto& line = lines[i];
        line.low += reverbDamp * (line.buffer[(std::size_t) line.index] - line.low);
        out[i] = line.gain * line.low;
        sum += out[i];
    }
    sum *= 2.0f / (float) reverbLines;
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        auto& line = lines[i];
        line.buffer[(std::size_t) line.index] = out[i] - sum + in;
        if (++line.index >= (int) line.buffer.size())
            line.index = 0;
    }

    outL = reverbReturn * (out[0] - out[2] + out[4] - out[6]);
    outR = reverbReturn * (out[1] - out[3] + out[5] - out[7]);
    reverbLevel = std::max ({ std::abs (outL), std::abs (outR), std::abs (in), reverbLevel * 0.99995f });
}

void LoopFx::update() noexcept
{
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        values[i] += smoothing * (targets[i] - values[i]);
        if (std::abs (targets[i] - values[i]) < snap)
            values[i] = targets[i];
    }

    // LOFI. Premiere moitie de la course : saturation chaude, de plus en plus poussee, aigu
    // adouci. Seconde moitie : la saturation vire a l'ecretage, les bits tombent de 12 a 4 et
    // la frequence d'echantillonnage de celle du moteur a 4 kHz, filtree avant et apres pour
    // que le repliement ne sonne pas aigre. Niveau de sortie compense.
    const float lofi = values[param::lofi];
    if (lofi > 0.0f && ! lofiOn)
    {
        holdPhase = 1.0f;
        for (auto& f : lofiPre)  f.reset();
        for (auto& f : lofiPost) f.reset();
    }
    lofiOn = lofi > 0.0f;
    if (lofiOn)
    {
        const double crush = std::max (0.0, (lofi - 0.5) / 0.5);
        drive = (float) (0.01 + 24.0 * std::pow (lofi, 1.3)); // mord des le debut de la course
        driveNorm = 1.0f / std::tanh (drive);
        clipMix = (float) crush;
        // Compensation ajustee sur une mesure (motif techno synthetique, 2026-12-08) : niveau
        // total tenu a 1 dB pres sur toute la course.
        makeup = 0.24f + 0.76f / (1.0f + std::pow (drive / 1.9f, 1.5f));
        crushOn = crush > 0.0;
        levels = (float) std::pow (2.0, 11.0 - 8.0 * crush);
        const double reduced = sweep (rate, 4000.0, crush);
        holdStep = (float) (reduced / rate);
        const double tone = std::min (sweep (18000.0, 7000.0, std::min (1.0, lofi / 0.5)), 0.8 * reduced); // 3,2 kHz en butee : un peu de repliement, pour le mordant
        for (auto& f : lofiPre)  f.set (tone, 0.707, rate);
        for (auto& f : lofiPost) f.set (tone, 0.707, rate);
    }

    // FILT : 12 dB, passe-bas de 20 kHz a 80 Hz a gauche, passe-haut de 20 Hz a 8 kHz a droite.
    const float filt = values[param::filt];
    const int mode = filt < 0.0f ? -1 : (filt > 0.0f ? 1 : 0);
    if (mode != filterMode)
    {
        for (auto& f : filter)
            f.reset();
        filterMode = mode;
    }
    if (mode != 0)
    {
        const double cutoff = mode < 0 ? sweep (20000.0, 80.0, -filt) : sweep (20.0, 8000.0, filt);
        const double q = 0.707 * std::pow (4.0, resonance);
        for (auto& f : filter)
            f.set (cutoff, q, rate);
    }

    // KILL : passe-haut 24 dB (Butterworth), de 20 a 250 Hz.
    const float amount = values[param::kill];
    if (amount > 0.0f && ! killOn)
        for (auto& f : kill)
            f.reset();
    killOn = amount > 0.0f;
    if (killOn)
    {
        const double cutoff = sweep (20.0, 250.0, amount);
        kill[0].set (cutoff, 0.5412, rate);
        kill[1].set (cutoff, 0.5412, rate);
        kill[2].set (cutoff, 1.3066, rate);
        kill[3].set (cutoff, 1.3066, rate);
    }

    // Lot 1. GATE et DROP suivent la clock : sans tempo, hors circuit.
    const bool timed = samplesPerTick > 0.0;
    gateOn = timed && values[param::gate] > 0.0f;
    gateFloor = 1.0f - values[param::gate];
    gateDivision = param::gateTicks[(std::size_t) param::notch (targets[param::gate2], param::gateDivisions)];
    if (! gateOn)
        gateGain = 1.0f;
    dropOn = timed && values[param::drop] > 0.0f;
    dropDensity = dropMax * values[param::drop];
    if (! dropOn)
        dropGain = 1.0f;

    // DUCK : retour de 60 a 600 ms, compte a 95 % (3 constantes de temps).
    const float duck = values[param::duck];
    if (duck > 0.0f && ! duckOn)
    {
        duckBand.reset();
        duckEnv = 0.0f;
    }
    duckOn = duck > 0.0f;
    duckAmount = duckDepth * duck;
    const double back = 0.001 * sweep (param::duckFastMs, param::duckSlowMs, values[param::duck2]);
    duckRelease = 1.0f - (float) std::exp (-3.0 / (back * rate));

    // RISE : demi-tons par tour de la reinjection. Le retard des tetes glisse de `ratio - 1`
    // echantillon par echantillon : la ligne courte est relue `ratio` fois plus vite.
    const int steps = delayOn ? param::riseSteps (values[param::rise]) : 0;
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

    // GAIN : de - 12 a + 12 dB, avant le limiteur.
    const float gain = values[param::gain];
    gainOn = gain != 0.0f;
    gainLevel = (float) std::pow (10.0, param::gainDb * gain / 20.0);

    // NOISE : sa valeur est la position de la variation, NOISE2 la forme. WHT et PNK : le niveau
    // seul. UP, DOWN, HP, BP : un filtre qui se deplace en parts egales d'octave, niveau de - 18 dB a
    // 0 dB. CRSH : des paliers de plus en plus courts. DUST : des claquements de plus en plus serres.
    // La position ne monte pas plus vite que toute la course en `noiseTicks` : un fader pousse d'un
    // coup lance une montee, au lieu de poser le souffle deja ouvert. Elle redescend aussitot.
    const float wanted = values[param::noise];
    if (wanted > noisePos && noiseTicks > 0 && timed)
        noisePos = std::min (wanted, noisePos + (float) (controlInterval / (noiseTicks * samplesPerTick)));
    else
        noisePos = wanted;
    const float noise = noisePos;
    noiseType = param::notch (targets[param::noise2], param::noiseTypes);
    noiseOn = noise > 0.0f;
    if (noiseOn)
    {
        const double x = noise;
        const float full = param::noisePeak * noiseAmount;
        const float entry = std::min (1.0f, noise / param::noiseFadeIn);
        const float rise = entry * (float) std::pow (10.0, -param::noiseRiseDb * (1.0 - x) / 20.0);
        double cutoff = 0.0;
        switch (noiseType)
        {
            case param::noiseUp:   cutoff = sweep (param::noiseLowHz, param::noiseHighHz, x); noiseLevel = full * rise; break;
            case param::noiseDown: cutoff = sweep (param::noiseHighHz, param::noiseLowHz, x); noiseLevel = full * rise; break;
            case param::noiseHigh: cutoff = sweep (param::noiseHighHz, param::noiseLowHz, x); noiseLevel = full * rise; break;
            case param::noiseBand: cutoff = sweep (param::noiseLowHz, param::noiseBandHighHz, x); noiseLevel = 2.0f * full * rise; break; // bande etroite : 6 dB de rattrapage
            case param::noiseCrush:
                noiseStep = (float) std::min (1.0, sweep (param::noiseCrushLowHz, rate, x) / rate);
                noiseLevel = full * rise;
                break;
            case param::noiseDust:
                noiseDensity = (float) sweep (param::noiseDustLow, 1.0, x);
                noiseLevel = full * entry;
                break;
            default: noiseLevel = full * noise; break;
        }
        if (cutoff > 0.0)
            for (auto& v : noiseVoices)
                v.sweep.set (cutoff, noiseQ, rate);
    }

    // FLNG : suit la clock, hors circuit sans tempo. Sa valeur dose la part du signal retarde (de 0 a
    // 50 %) et la reinjection (de 0 a FLNG FBK). La reinjection passe par un passe-haut a 150 Hz :
    // sans lui, le grave sous la premiere dent monterait de 1 / (1 - reinjection), + 15 dB a 90 %.
    const float flng = values[param::flng];
    flngPeriod = param::flngTicks[(std::size_t) param::notch (targets[param::flng2], param::flngRates)];
    const bool flanging = timed && flng > 0.0f;
    if (flanging && ! flngOn)
    {
        std::fill (flngL.begin(), flngL.end(), 0.0f);
        std::fill (flngR.begin(), flngR.end(), 0.0f);
        flngLowL = flngLowR = 0.0f;
        flngLength = 0.0; // pose sur sa cible au premier echantillon
    }
    flngOn = flanging;
    flngWet = param::flngMix * flng;
    flngFeedback = flngFeedbackMax * flng;

    // CHOR : sa valeur dose la part des voix (de 0 a 50 %) et la profondeur (de 0 a 4 ms de part et
    // d'autre de 12 ms) ; CHOR2 la vitesse, de 0,1 a 5 Hz. Libre : il joue aussi sans tempo.
    const float chor = values[param::chor];
    if (chor > 0.0f && ! chorOn)
    {
        std::fill (chorL.begin(), chorL.end(), 0.0f);
        std::fill (chorR.begin(), chorR.end(), 0.0f);
        for (auto& f : chorHigh)
            f.reset();
        chorWet = chorDepth = 0.0f;
    }
    chorOn = chor > 0.0f;
    chorWetTarget = param::chorMix * chor;
    chorDepthTarget = (float) (0.001 * param::chorDepthMs * rate) * chor;
    const double turn = 2.0 * pi * param::chorHz (values[param::chor2]) / rate; // angle par echantillon
    chorTurnCos = (float) std::cos (turn);
    chorTurnSin = (float) std::sin (turn);
    const float radius = std::sqrt (chorSin * chorSin + chorCos * chorCos); // le point reste sur le cercle
    chorSin /= radius;
    chorCos /= radius;

    // COMB : la reinjection monte vite en debut de course ; niveau compense (bruit blanc).
    const float comb = values[param::comb];
    combTarget = rate / (param::combLowHz * std::pow (2.0, param::notch (targets[param::comb2], param::combNotes) / 12.0));
    if (comb > 0.0f && ! combOn)
    {
        std::fill (combL.begin(), combL.end(), 0.0f);
        std::fill (combR.begin(), combR.end(), 0.0f);
        combLowL = combLowR = 0.0f;
        combLength = combTarget;
    }
    combOn = comb > 0.0f;
    combFeedback = combMaxFeedback * std::sqrt (comb);
    combLevel = std::sqrt (1.0f - combFeedback * combFeedback);
}

void LoopFx::gateStage (float& left, float& right) noexcept
{
    if (! gateOn)
        return;
    double phase = std::fmod (clockTick, (double) gateDivision);
    if (phase < 0.0)
        phase += gateDivision;
    // Ouvert sur la premiere moitie de la division, ferme sur la seconde.
    gateGain += edge * ((phase < param::gateOpen * gateDivision ? 1.0f : gateFloor) - gateGain);
    left *= gateGain;
    right *= gateGain;
}

void LoopFx::dropStage (float& left, float& right) noexcept
{
    if (! dropOn)
        return;
    constexpr double bar = 96.0, slotTicks = bar / dropSlots;
    double phase = std::fmod (clockTick, bar);
    if (phase < 0.0)
        phase += bar;
    const auto slot = (std::size_t) std::min (dropSlots - 1, (int) (phase / slotTicks));
    // Un tirage par double croche : monter la densite ajoute des trous sans deplacer les autres.
    dropGain += edge * ((dropDraws[slot] < dropDensity ? 0.0f : 1.0f) - dropGain);
    left *= dropGain;
    right *= dropGain;
}

std::uint16_t LoopFx::dropHoles() const noexcept
{
    unsigned holes = 0;
    if (dropOn)
        for (std::size_t i = 0; i < dropDraws.size(); ++i)
            if (dropDraws[i] < dropDensity)
                holes |= 1u << i;
    return (std::uint16_t) holes;
}

float LoopFx::duckGain() const noexcept
{
    return duckOn ? std::exp (-duckAmount * duckEnv) : 1.0f;
}

void LoopFx::duckStage (float& left, float& right) noexcept
{
    if (! duckOn)
        return;
    const float level = std::min (1.0f, std::abs (duckBand.lowPass (duckIn)) / duckReference);
    duckEnv += (level > duckEnv ? duckAttack : duckRelease) * (level - duckEnv);
    const float gain = std::exp (-duckAmount * duckEnv);
    left *= gain;
    right *= gain;
}

void LoopFx::combStage (float& left, float& right) noexcept
{
    if (! combOn)
        return;
    const auto size = (int) combL.size();
    combLength += 0.002 * (combTarget - combLength); // la note glisse, sans clic
    double at = (double) combWrite - combLength;
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    const float backL = combL[(std::size_t) i0] + frac * (combL[(std::size_t) i1] - combL[(std::size_t) i0]);
    const float backR = combR[(std::size_t) i0] + frac * (combR[(std::size_t) i1] - combR[(std::size_t) i0]);
    combLowL += combDamp * (backL - combLowL);
    combLowR += combDamp * (backR - combLowR);
    const float l = left + combFeedback * combLowL, r = right + combFeedback * combLowR;
    combL[(std::size_t) combWrite] = l;
    combR[(std::size_t) combWrite] = r;
    if (++combWrite >= size)
        combWrite = 0;
    left = combLevel * l;
    right = combLevel * r;
}

void LoopFx::flngStage (float& left, float& right) noexcept
{
    if (! flngOn)
        return;
    const auto size = (int) flngL.size();
    const double target = 0.001 * rate * param::flngDelayMs (param::flngSweep (clockTick - motionOrigin, flngPeriod));
    flngLength = flngLength > 0.0 ? flngLength + flngGlide * (target - flngLength) : target;
    double at = (double) flngWrite - flngLength;
    if (at < 0.0)
        at += size;
    const int i0 = (int) at;
    const int i1 = i0 + 1 < size ? i0 + 1 : 0;
    const auto frac = (float) (at - i0);
    const float backL = flngL[(std::size_t) i0] + frac * (flngL[(std::size_t) i1] - flngL[(std::size_t) i0]);
    const float backR = flngR[(std::size_t) i0] + frac * (flngR[(std::size_t) i1] - flngR[(std::size_t) i0]);
    flngLowL += flngLowCoeff * (backL - flngLowL);
    flngLowR += flngLowCoeff * (backR - flngLowR);
    flngL[(std::size_t) flngWrite] = left + flngFeedback * (backL - flngLowL);
    flngR[(std::size_t) flngWrite] = right + flngFeedback * (backR - flngLowR);
    if (++flngWrite >= size)
        flngWrite = 0;
    left = (1.0f - flngWet) * left + flngWet * backL;
    right = (1.0f - flngWet) * right + flngWet * backR;
}

float LoopFx::chorusPhase() const noexcept
{
    const float turns = std::atan2 (chorSin, chorCos) / (float) (2.0 * pi);
    return turns < 0.0f ? turns + 1.0f : turns;
}

void LoopFx::chorStage (float& left, float& right) noexcept
{
    if (! chorOn)
        return;
    const auto size = (int) chorL.size();
    const float highL = chorHigh[2].highPass (chorHigh[0].highPass (left));
    const float highR = chorHigh[3].highPass (chorHigh[1].highPass (right));
    chorL[(std::size_t) chorWrite] = highL;
    chorR[(std::size_t) chorWrite] = highR;

    const float s = chorSin * chorTurnCos + chorCos * chorTurnSin;
    chorCos = chorCos * chorTurnCos - chorSin * chorTurnSin;
    chorSin = s;
    chorWet += chorGlide * (chorWetTarget - chorWet);
    chorDepth += chorGlide * (chorDepthTarget - chorDepth);

    auto read = [this, size] (const std::vector<float>& line, float delay) noexcept
    {
        float at = (float) chorWrite - delay;
        if (at < 0.0f)
            at += (float) size;
        const int i0 = (int) at;
        const int i1 = i0 + 1 < size ? i0 + 1 : 0;
        const float frac = at - (float) i0;
        return line[(std::size_t) i0] + frac * (line[(std::size_t) i1] - line[(std::size_t) i0]);
    };
    const float voicesL = 0.5f * (read (chorL, chorCenter + chorDepth * chorSin) + read (chorL, chorCenter + chorDepth * chorCos));
    const float voicesR = 0.5f * (read (chorR, chorCenter + chorDepth * chorCos) + read (chorR, chorCenter - chorDepth * chorSin));
    if (++chorWrite >= size)
        chorWrite = 0;
    // Le grave (sous 150 Hz) n'est pas touche : seule la part haute est echangee contre les voix.
    left += chorWet * (voicesL - highL);
    right += chorWet * (voicesR - highR);
}

void LoopFx::noiseStage (float& left, float& right) noexcept
{
    if (! noiseOn)
        return;
    std::array<float, 2> out {};
    for (std::size_t c = 0; c < 2; ++c)
    {
        auto& v = noiseVoices[c];
        auto draw = [&v]() noexcept // xorshift : meme suite a chaque depart de la butee A ; 24 bits, de 0 a 1
        {
            v.state ^= v.state << 13;
            v.state ^= v.state >> 17;
            v.state ^= v.state << 5;
            return (float) (v.state >> 8) / 16777216.0f;
        };
        const float white = 2.0f * draw() - 1.0f;
        switch (noiseType)
        {
            case param::noisePink: // filtre de Kellet, version courte : - 3 dB par octave
                v.b0 = 0.99765f * v.b0 + white * 0.0990460f;
                v.b1 = 0.96300f * v.b1 + white * 0.2965164f;
                v.b2 = 0.57000f * v.b2 + white * 1.0526913f;
                out[c] = std::clamp (pinkScale * (v.b0 + v.b1 + v.b2 + white * 0.1848f), -1.0f, 1.0f);
                break;
            case param::noiseUp:
            case param::noiseDown: out[c] = v.sweep.lowPass (white); break;
            case param::noiseHigh: out[c] = v.sweep.highPass (white); break;
            case param::noiseBand: out[c] = v.sweep.bandPass (white); break;
            case param::noiseCrush:
                v.phase += noiseStep;
                if (v.phase >= 1.0f)
                {
                    v.phase -= 1.0f;
                    v.held = white;
                }
                out[c] = v.held;
                break;
            case param::noiseDust: out[c] = draw() < noiseDensity ? white : 0.0f; break;
            default: out[c] = white; break;
        }
    }
    left += noiseLevel * out[0];
    right += noiseLevel * out[1];
}

void LoopFx::lofiStage (float& left, float& right) noexcept
{
    if (lofiOn)
    {
        auto saturate = [this] (float x) noexcept
        {
            const float d = drive * x;
            const float soft = std::tanh (d) * driveNorm;
            return soft + clipMix * (std::clamp (d, -1.0f, 1.0f) - soft);
        };
        left = saturate (left);
        right = saturate (right);

        if (crushOn)
        {
            left = lofiPre[0].lowPass (left);
            right = lofiPre[1].lowPass (right);
            holdPhase += holdStep;
            if (holdPhase >= 1.0f)
            {
                holdPhase -= 1.0f;
                heldL = std::round (left * levels) / levels;
                heldR = std::round (right * levels) / levels;
            }
            left = heldL;
            right = heldR;
        }
        left = makeup * lofiPost[0].lowPass (left);
        right = makeup * lofiPost[1].lowPass (right);
    }
}

void LoopFx::filterStage (float& left, float& right) noexcept
{
    if (filterMode < 0)
    {
        left = filter[0].lowPass (left);
        right = filter[1].lowPass (right);
    }
    else if (filterMode > 0)
    {
        left = filter[0].highPass (left);
        right = filter[1].highPass (right);
    }
}

void LoopFx::killStage (float& left, float& right) noexcept
{
    if (killOn)
    {
        left = kill[2].highPass (kill[0].highPass (left));
        right = kill[3].highPass (kill[1].highPass (right));
    }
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
            case param::lofi: lofiStage (left, right); break;
            case param::filt: filterStage (left, right); break;
            case param::kill: killStage (left, right); break;
            case param::gate: gateStage (left, right); break;
            case param::duck: duckStage (left, right); break;
            case param::drop: dropStage (left, right); break;
            case param::comb: combStage (left, right); break;
            case param::noise: noiseStage (left, right); break;
            case param::flng: flngStage (left, right); break;
            case param::chor: chorStage (left, right); break;
            default: break;
        }
    }

    // Delay, apres la chaine. DLY : niveau du retour. FRZ : le retour monte a plein niveau et
    // la boucle seche s'efface, a puissance constante ; a fond on n'entend que le fragment gele.
    constexpr float silence = 1.0e-5f;
    const float reverbSend = values[param::rev];
    bool engaged = lofiOn || filterMode != 0 || killOn || gateOn || duckOn || dropOn || combOn || noiseOn || flngOn || chorOn || values[param::grain] > 0.0f; // un effet est en circuit : le limiteur aussi
    if (samplesPerTick > 0.0)
        clockTick += 1.0 / samplesPerTick;
    const bool cut = lowCutHz > 0.0; // coupe-bas a l'entree du delay et de la reverb

    if (! delayOn && samplesPerTick > 0.0)
    {
        delayOn = true;
        delayLength = delayTicks * samplesPerTick;
    }
    if (delayOn)
    {
        float l = 0.0f, r = 0.0f;
        if (cut)
            delay (lowCut[0].highPass (left), lowCut[1].highPass (right), l, r);
        else
            delay (left, right, l, r);
        const float freeze = values[param::frz], level = values[param::dly];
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

    if (! reverbOn && reverbSend > 0.0f)
        reverbOn = true;
    if (reverbOn)
    {
        float l = 0.0f, r = 0.0f;
        const float send = reverbSend * 0.5f * (left + right);
        reverb (cut ? lowCut[2].highPass (send) : send, l, r);
        if (reverbSend == 0.0f && targets[param::rev] == 0.0f && reverbLevel < silence)
            clearReverb();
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
    limit (left, right, engaged);
}

void LoopFx::limit (float& left, float& right, bool engaged) noexcept
{
    if (! engaged && limiterGain >= 1.0f)
        return; // tout au neutre : la boucle sort intacte

    limiterGain = std::min (1.0f, limiterGain + limiterStep);
    if (engaged)
    {
        const float peak = std::max (std::abs (left), std::abs (right));
        if (peak * limiterGain > limiterCeiling)
            limiterGain = limiterCeiling / peak; // attaque immediate : jamais au-dessus du plafond
    }
    left *= limiterGain;
    right *= limiterGain;
}

} // namespace misstrack

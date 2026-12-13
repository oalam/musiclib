#include "engine/SlicePlayer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace misstrack
{

namespace
{
    constexpr double tickEpsilon = 1.0e-6;
    constexpr double speedSnap = 1.0e-4;
    constexpr int noGap = std::numeric_limits<int>::max() / 2;

    std::int64_t floorDiv (std::int64_t a, std::int64_t b) noexcept
    {
        return a / b - ((a % b != 0 && (a < 0) != (b < 0)) ? 1 : 0);
    }

    double timeOfTick (const ClockFollower& clock, double tick) noexcept
    {
        const double whole = std::floor (tick);
        return clock.timeOf ((std::int64_t) whole) + (tick - whole) * clock.samplesPerTick();
    }
}

double SlicePlayer::speedOf (float value) noexcept
{
    return value >= 0.0f ? 1.0 + (double) value : 1.0 + 2.0 * (double) value;
}

int SlicePlayer::retrigCountOf (float value) noexcept
{
    if (value <= 0.0f)
        return 1;
    for (std::size_t i = 0; i < retrigCounts.size(); ++i)
        if (value <= retrigUpTo[i])
            return retrigCounts[i];
    return retrigCounts.back();
}

SlicePlayer::Scatter SlicePlayer::drawScatter (std::uint32_t& state) noexcept
{
    auto draw = [&state]() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state >> 8; // 24 bits
    };
    Scatter drawn;
    for (int slot = 0; slot < slicesPerBar; ++slot)
    {
        drawn.move[(std::size_t) slot] = (float) draw() / 16777216.0f;
        drawn.flip[(std::size_t) slot] = (float) draw() / 16777216.0f;
        // Un ecart de 1 a 15 rangs : jamais la double croche elle-meme.
        drawn.source[(std::size_t) slot] = (std::uint8_t) ((slot + 1 + (int) (draw() % (std::uint32_t) (slicesPerBar - 1))) % slicesPerBar);
    }
    return drawn;
}

void SlicePlayer::prepare (double sampleRate) noexcept
{
    *this = SlicePlayer();
    xfade = std::max (2, (int) std::lround (crossfadeSeconds * sampleRate));
    tolerance = std::max (1, (int) std::lround (toleranceSeconds * sampleRate));
    tail = std::max (2, (int) std::lround (tailSeconds * sampleRate));
    speedCoeff = 1.0 - std::exp (-1.0 / (speedSeconds * sampleRate));
}

double SlicePlayer::wrap (double p) const noexcept
{
    p = std::fmod (p, (double) length);
    return p < 0.0 ? p + length : p;
}

std::int64_t SlicePlayer::tickAfter (std::int64_t position) const noexcept
{
    return anchor + (floorDiv (position - anchor, ticksPerSlice) + 1) * ticksPerSlice;
}

SlicePlayer::Event SlicePlayer::eventAt (double tick) const noexcept
{
    const double loopTicks = (double) slices * ticksPerSlice;
    const auto whole = (std::int64_t) std::floor (tick + tickEpsilon);

    int count = retrig, division = retrigTicks;
    if (rollTicks > 0) // mode ROLL : la noire, repetee 1, 2, 4 puis 8 fois selon le quart du cycle, compte depuis `rollOrigin`
    {
        division = rollTicksPerDivision;
        const std::int64_t start = anchor + floorDiv (whole - anchor, division) * division;
        const std::int64_t sinceOrigin = start - rollOrigin;
        const std::int64_t inCycle = sinceOrigin - floorDiv (sinceOrigin, rollTicks) * rollTicks;
        count = 1 << (int) (inCycle * rollStages / rollTicks);
    }

    double from = tick;      // tic dont le contenu est lu
    double step = ticksPerSlice;
    double origin = (double) (anchor + floorDiv (whole - anchor, ticksPerSlice) * ticksPerSlice);
    if (count > 1) // le debut de la division, repete `count` fois
    {
        origin = (double) (anchor + floorDiv (whole - anchor, division) * division);
        from = origin;
        step = (double) division / count;
    }

    // Prochain instant de la grille ; un reste trop court (grille changee en route) est saute.
    const int rank = (int) std::floor ((tick - origin) / step + tickEpsilon); // repetition qui part
    int j = rank + 1;
    if (origin + j * step - tick < 0.5 * step)
        ++j;
    Event e;
    e.following = origin + j * step;
    e.count = count;
    if (count > 1 && retrigDrop > 0.0f) // RTRG2 : la baisse s'etage en parts egales de la premiere repetition a la derniere
    {
        const double semitones = param::retrigDropSemitones * (double) retrigDrop * std::clamp (rank, 0, count - 1) / (count - 1);
        e.rate = std::pow (2.0, -semitones / 12.0);
    }
    if (scatter > 0.0f) // SCAT : la double croche ou tombe ce depart est prise ailleurs dans sa mesure
    {
        const std::int64_t sliceRank = floorDiv ((std::int64_t) std::floor (from + tickEpsilon) - anchor, ticksPerSlice);
        const auto slot = (std::size_t) (sliceRank - floorDiv (sliceRank, slicesPerBar) * slicesPerBar);
        if (pattern.move[slot] < scatter)
        {
            from += (double) (((int) pattern.source[slot] - (int) slot) * ticksPerSlice);
            e.moved = true;
            e.reverse = pattern.flip[slot] < scatterFlip;
        }
    }

    const double ticksIn = std::fmod (std::fmod (from - (double) anchor, loopTicks) + loopTicks, loopTicks);
    const double perTick = (double) length / loopTicks;
    e.start = (int) std::floor (ticksIn * perTick + tickEpsilon);
    const int end = (int) std::floor ((ticksIn + (e.following - tick)) * perTick + tickEpsilon);
    e.length = std::max (2, end - e.start);
    return e;
}

void SlicePlayer::begin (int newLength, int bars, int startPos, std::int64_t anchorTick, const ClockFollower& clock) noexcept
{
    length = newLength;
    slices = std::max (1, bars * slicesPerBar);
    anchor = anchorTick;
    head = { wrap ((double) startPos), 1.0, 1.0f, 0.0f };
    old = {};
    inGap = false;
    speed = speedTarget;
    wasVarispeed = false;

    const auto at = (std::int64_t) head.pos;
    const auto k = std::min<std::int64_t> (slices - 1, at * slices / length);
    remaining = (int) ((k + 1) * length / slices - at);
    if (remaining <= 0)
        remaining += length / slices;

    nextTick = (double) tickAfter (clock.position());
    boundary = clock.timeOf ((std::int64_t) nextTick);
}

void SlicePlayer::resync (const ClockFollower& clock, bool fromStart) noexcept
{
    if (fromStart)
        anchor = 0;
    nextTick = (double) tickAfter (clock.position());
    boundary = clock.timeOf ((std::int64_t) nextTick);
}

void SlicePlayer::advance (Head& h) const noexcept
{
    h.pos += h.rate;
    if (h.pos >= length)  h.pos -= length;
    else if (h.pos < 0.0) h.pos += length;

    h.gain += h.step;
    if (h.step > 0.0f && h.gain >= 1.0f)      { h.gain = 1.0f; h.step = 0.0f; }
    else if (h.step < 0.0f && h.gain <= 0.0f) { h.gain = 0.0f; h.step = 0.0f; }
}

SlicePlayer::Tap SlicePlayer::tapOf (const Head& h, float gain) const noexcept
{
    const double whole = std::floor (h.pos);
    return { std::min ((int) whole, length - 1), h.gain * gain, (float) (h.pos - whole) };
}

int SlicePlayer::next (std::int64_t now, const ClockFollower& clock, std::array<Tap, 2>& taps) noexcept
{
    if (length <= 0)
        return 0;

    if (speed != speedTarget)
    {
        speed += speedCoeff * (speedTarget - speed);
        if (std::abs (speedTarget - speed) < speedSnap)
            speed = speedTarget;
    }
    const bool varispeed = speed != 1.0;

    if (clock.running()) // a l'arret, `boundary` avance seul au dernier tempo connu
        boundary = timeOfTick (clock, nextTick);

    const std::int64_t checkTime = (std::int64_t) std::llround (boundary) - xfade;
    if (now >= checkTime) // le depart suivant s'arme, un fondu avant son tic
    {
        const Event e = eventAt (nextTick);
        std::int64_t late = now - checkTime;
        if (late > xfade + e.length / 2) // instant sans valeur (Start, reprise) : la tranche part maintenant
            late = xfade;

        const double expected = wrap ((double) (e.start - xfade + late));
        double drift = wrap (head.pos - expected);
        if (drift > length / 2)
            drift -= length;

        const double grain = e.reverse ? -e.rate : e.rate; // vitesse et sens propres a ce depart (RTRG2, SCAT2)
        const bool continuous = ! inGap && ! varispeed && head.rate == 1.0 && head.gain == 1.0f && grain == 1.0
                                && head.pos == std::floor (head.pos) && std::abs (drift) <= tolerance;
        // Bande libre : hors du centre, sans retrig ni tranche deplacee, la lecture ne repart pas a chaque tranche.
        const bool freeRun = varispeed && e.count == 1 && ! e.moved && ! inGap && (head.gain == 1.0f || head.step > 0.0f);
        if (freeRun)
        {
            grainRate = 1.0;
        }
        else if (continuous)
        {
            remaining = e.length + xfade - (int) late - (int) drift; // en place : la lecture reste continue
            grainRate = 1.0;
        }
        else
        {
            old = head;
            old.step = -old.gain / (float) xfade;
            const float gain = std::min (1.0f, (float) late / (float) xfade);
            // A l'envers la tranche part de sa fin ; dans les deux sens le point de depart sort sur le tic.
            const double play = speed * grain;
            const double origin = play >= 0.0 ? (double) e.start : (double) (e.start + e.length - 1);
            head = { wrap (origin - play * (double) (xfade - late)), play, gain, gain < 1.0f ? 1.0f / (float) xfade : 0.0f };
            grainRate = grain;
            remaining = e.length + xfade - (int) late;
            inGap = false;
        }

        boundary += (e.following - nextTick) * clock.samplesPerTick();
        nextTick = e.following;
    }

    // Vers l'arret de la bande le niveau descend, pour ne pas tenir une valeur continue.
    const float level = varispeed ? (float) std::min (1.0, std::abs (speed) / quietSpeed) : 1.0f;

    int n = 0;
    if (old.gain > 0.0f)
    {
        taps[(std::size_t) n++] = tapOf (old, level);
        advance (old);
    }
    if ((varispeed || wasVarispeed) && ! inGap)
        head.rate = speed * grainRate;
    wasVarispeed = varispeed;
    if (head.gain > 0.0f || head.step > 0.0f)
        taps[(std::size_t) n++] = tapOf (head, level);
    advance (head);

    if (varispeed || remaining >= noGap)
    {
        remaining = noGap; // vitesse changee : pas de comblement, la tranche suivante prend le relais
    }
    else if (! inGap && --remaining <= 0) // fin de tranche avant le tic suivant : tempo plus lent, trou a combler
    {
        inGap = true;
        const auto gap = (int) std::clamp<std::int64_t> ((std::int64_t) std::llround (boundary) - now, tail, std::max (tail, length / slices));
        const double back = head.rate < 0.0 ? 1.0 : -1.0; // la fin de la tranche relue dans l'autre sens, en fondu sur la duree du trou
        head.rate = back;
        head.pos = wrap (head.pos + back);
        head.step = -head.gain / (float) gap;
    }
    return n;
}

} // namespace misstrack

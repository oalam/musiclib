#include "engine/SlicePlayer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace mrtrackz
{

namespace
{
    std::int64_t floorDiv (std::int64_t a, std::int64_t b) noexcept
    {
        return a / b - ((a % b != 0 && (a < 0) != (b < 0)) ? 1 : 0);
    }
}

void SlicePlayer::prepare (double sampleRate) noexcept
{
    *this = SlicePlayer();
    xfade = std::max (2, (int) std::lround (crossfadeSeconds * sampleRate));
    tolerance = std::max (1, (int) std::lround (toleranceSeconds * sampleRate));
    tail = std::max (2, (int) std::lround (tailSeconds * sampleRate));
}

int SlicePlayer::wrap (std::int64_t p) const noexcept
{
    return (int) ((p % length + length) % length);
}

int SlicePlayer::sliceOf (std::int64_t tick) const noexcept
{
    const std::int64_t k = floorDiv (tick - anchor, ticksPerSlice);
    return (int) ((k % slices + slices) % slices);
}

std::int64_t SlicePlayer::tickAfter (std::int64_t position) const noexcept
{
    return anchor + (floorDiv (position - anchor, ticksPerSlice) + 1) * ticksPerSlice;
}

void SlicePlayer::begin (int newLength, int bars, int startPos, std::int64_t anchorTick, const ClockFollower& clock) noexcept
{
    length = newLength;
    slices = std::max (1, bars * slicesPerBar);
    anchor = anchorTick;
    head = { wrap (startPos), 1, 1.0f, 0.0f };
    old = {};
    inGap = false;

    const int k = std::min (slices - 1, (int) ((std::int64_t) head.pos * slices / length));
    remaining = sliceStart (k + 1) - head.pos;
    if (remaining <= 0)
        remaining += length / slices;

    nextTick = tickAfter (clock.position());
    boundary = clock.timeOf (nextTick);
}

void SlicePlayer::resync (const ClockFollower& clock, bool fromStart) noexcept
{
    if (fromStart)
        anchor = 0;
    nextTick = tickAfter (clock.position());
    boundary = clock.timeOf (nextTick);
}

void SlicePlayer::advance (Head& h) const noexcept
{
    h.pos += h.dir;
    if (h.pos >= length) h.pos = 0;
    else if (h.pos < 0)  h.pos = length - 1;

    h.gain += h.step;
    if (h.step > 0.0f && h.gain >= 1.0f)      { h.gain = 1.0f; h.step = 0.0f; }
    else if (h.step < 0.0f && h.gain <= 0.0f) { h.gain = 0.0f; h.step = 0.0f; }
}

int SlicePlayer::next (std::int64_t now, const ClockFollower& clock, std::array<Tap, 2>& taps) noexcept
{
    if (length <= 0)
        return 0;

    if (clock.running()) // a l'arret, `boundary` avance seul au dernier tempo connu
        boundary = clock.timeOf (nextTick);

    const std::int64_t checkTime = (std::int64_t) std::llround (boundary) - xfade;
    if (now >= checkTime) // la tranche suivante s'arme, un fondu avant son tic
    {
        const int k = sliceOf (nextTick);
        const int sliceLength = sliceStart (k + 1) - sliceStart (k);
        std::int64_t late = now - checkTime;
        if (late > xfade + sliceLength / 2) // instant sans valeur (Start, reprise) : la tranche part maintenant
            late = xfade;

        const int expected = wrap (sliceStart (k) - xfade + late);
        int drift = wrap ((std::int64_t) head.pos - expected);
        if (drift > length / 2)
            drift -= length;

        if (! inGap && head.dir > 0 && head.gain == 1.0f && std::abs (drift) <= tolerance)
        {
            remaining = sliceLength + xfade - (int) late - drift; // en place : la lecture reste continue
        }
        else
        {
            old = head;
            old.step = -old.gain / (float) xfade;
            const float gain = std::min (1.0f, (float) late / (float) xfade);
            head = { expected, 1, gain, gain < 1.0f ? 1.0f / (float) xfade : 0.0f };
            remaining = sliceLength + xfade - (int) late;
            inGap = false;
        }

        nextTick += ticksPerSlice;
        boundary += ticksPerSlice * clock.samplesPerTick();
    }

    int n = 0;
    if (old.gain > 0.0f)
    {
        taps[(std::size_t) n++] = { old.pos, old.gain };
        advance (old);
    }
    if (head.gain > 0.0f || head.step > 0.0f)
        taps[(std::size_t) n++] = { head.pos, head.gain };
    advance (head);

    if (! inGap && --remaining <= 0) // fin de tranche avant le tic suivant : tempo plus lent, trou a combler
    {
        inGap = true;
        const auto gap = (int) std::clamp<std::int64_t> ((std::int64_t) std::llround (boundary) - now, tail, std::max (tail, length / slices));
        head.dir = -1; // la fin de la tranche relue a l'envers, en fondu sur la duree du trou
        head.pos = wrap ((std::int64_t) head.pos - 1);
        head.step = -head.gain / (float) gap;
    }
    return n;
}

} // namespace mrtrackz

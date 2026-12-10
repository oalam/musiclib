#include "engine/ClockFollower.h"

#include <cmath>

namespace misstrack
{

namespace
{
    constexpr double jumpRatio = 0.25; // ecart a la droite, en fraction de tic, qui vaut changement de tempo
    constexpr int keepAfterJump = 2;
}

void ClockFollower::prepare (double sampleRate) noexcept
{
    *this = ClockFollower();
    rate = sampleRate;
}

void ClockFollower::start() noexcept
{
    count = 0;
    pos = -1;
    isRunning = true;
    transportKnown = true;
    fromStart = true;
}

void ClockFollower::stop() noexcept
{
    isRunning = false;
    transportKnown = true;
}

void ClockFollower::resume() noexcept
{
    count = 0;
    isRunning = true;
    transportKnown = true;
}

void ClockFollower::tick (double samplePos) noexcept
{
    if (! transportKnown) // app lancee pendant que la machine joue
    {
        isRunning = true;
        transportKnown = true;
    }

    if (count >= 2 && std::abs (samplePos - (lastTime + slope)) > jumpRatio * slope)
        count = keepAfterJump - 1; // ne garde que le tic precedent, plus celui-ci

    times[(std::size_t) head] = samplePos;
    head = (head + 1) % window;
    if (count < window)
        ++count;
    if (isRunning)
        ++pos;
    refit();
}

void ClockFollower::refit() noexcept
{
    if (count < 2)
    {
        lastTime = times[(std::size_t) ((head + window - 1) % window)];
        return;
    }

    // Regression de l'instant sur le rang, rangs centres : x = i - (n - 1) / 2.
    const int n = count;
    const int first = (head + window - n) % window;
    const double origin = times[(std::size_t) first];
    double sumY = 0.0, sumXY = 0.0;
    const double mid = 0.5 * (n - 1);
    for (int i = 0; i < n; ++i)
    {
        const double y = times[(std::size_t) ((first + i) % window)] - origin;
        sumY += y;
        sumXY += (i - mid) * y;
    }
    const double sumXX = n * (static_cast<double> (n) * n - 1.0) / 12.0;
    slope = sumXY / sumXX;
    lastTime = origin + sumY / n + slope * mid;
}

double ClockFollower::bpm() const noexcept
{
    return hasTempo() && slope > 0.0 ? rate * 60.0 / (ticksPerBeat * slope) : 0.0;
}

double ClockFollower::timeOf (std::int64_t p) const noexcept
{
    return lastTime + slope * static_cast<double> (p - pos);
}

} // namespace misstrack

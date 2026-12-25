#pragma once

#include <array>
#include <cmath>
#include <cstdint>

// Suivi de la clock MIDI, commun a miss-track (d'ou il vient) et a miss-tables.
namespace host
{

/** Suivi de la clock MIDI : tempo, position en tics, barres de mesure.

    Les tics arrivent dates en echantillons (temps du moteur, fractionnaire,
    eventuellement dans le passe). Le tempo est la pente d'une droite de
    regression sur les derniers tics, pour lisser la gigue de l'USB ; un tic
    trop loin de la droite (changement de tempo) repart d'une fenetre courte.

    La position compte les tics depuis le Start (le premier tic qui suit est
    la position 0) ; une barre de mesure tombe tous les 96 tics. Sans Start
    vu, la position part du premier tic recu et `countedFromStart` est faux. */
class ClockFollower final
{
public:
    static constexpr int ticksPerBeat = 24;
    static constexpr int ticksPerBar = 96;
    static constexpr int window = 384; // 4 mesures

    void prepare (double sampleRate) noexcept;

    void start() noexcept;
    void stop() noexcept;
    void resume() noexcept; // Continue
    /** La clock change de source : les mesures ne sont plus comptees depuis un Start. */
    void loseStart() noexcept { fromStart = false; }
    void tick (double samplePos) noexcept;

    bool running() const noexcept { return isRunning; }
    bool hasTempo() const noexcept { return count >= 2; }
    bool countedFromStart() const noexcept { return fromStart; }

    double samplesPerTick() const noexcept { return slope; }
    double bpm() const noexcept;

    /** Position du dernier tic compte, -1 avant le premier. */
    std::int64_t position() const noexcept { return pos; }
    /** Position de la derniere barre de mesure passee, -1 s'il n'y en a pas. */
    std::int64_t lastBar() const noexcept { return pos < 0 ? -1 : pos - pos % ticksPerBar; }
    /** Vrai si le dernier tic compte tombe sur une barre de mesure. */
    bool onBar() const noexcept { return pos >= 0 && pos % ticksPerBar == 0; }

    /** Instant estime (en echantillons) de la position `p`, lu sur la droite. */
    double timeOf (std::int64_t p) const noexcept;

private:
    void refit() noexcept;

    double rate = 48000.0;
    std::array<double, window> times {};
    int head = 0;   // prochaine case a ecrire
    int count = 0;  // tics dans la fenetre
    std::int64_t pos = -1;
    double slope = 0.0;     // echantillons par tic
    double lastTime = 0.0;  // instant du dernier tic sur la droite
    bool isRunning = false;
    bool transportKnown = false;
    bool fromStart = false;
};

namespace clockdetail
{
    inline constexpr double jumpRatio = 0.25; // ecart a la droite, en fraction de tic, qui vaut changement de tempo
    inline constexpr int keepAfterJump = 2;
}

inline void ClockFollower::prepare (double sampleRate) noexcept
{
    *this = ClockFollower();
    rate = sampleRate;
}

inline void ClockFollower::start() noexcept
{
    count = 0;
    pos = -1;
    isRunning = true;
    transportKnown = true;
    fromStart = true;
}

inline void ClockFollower::stop() noexcept
{
    isRunning = false;
    transportKnown = true;
}

inline void ClockFollower::resume() noexcept
{
    count = 0;
    isRunning = true;
    transportKnown = true;
}

inline void ClockFollower::tick (double samplePos) noexcept
{
    if (! transportKnown) // app lancee pendant que la machine joue
    {
        isRunning = true;
        transportKnown = true;
    }

    if (count >= 2 && std::abs (samplePos - (lastTime + slope)) > clockdetail::jumpRatio * slope)
        count = clockdetail::keepAfterJump - 1; // ne garde que le tic precedent, plus celui-ci

    times[(std::size_t) head] = samplePos;
    head = (head + 1) % window;
    if (count < window)
        ++count;
    if (isRunning)
        ++pos;
    refit();
}

inline void ClockFollower::refit() noexcept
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

inline double ClockFollower::bpm() const noexcept
{
    return hasTempo() && slope > 0.0 ? rate * 60.0 / (ticksPerBeat * slope) : 0.0;
}

inline double ClockFollower::timeOf (std::int64_t p) const noexcept
{
    return lastTime + slope * static_cast<double> (p - pos);
}

} // namespace host

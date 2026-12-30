#include "fx/Ceiling.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace fx
{

namespace
{
    constexpr double pi = 3.14159265358979323846;

    // Les 3 phases entre deux echantillons d'un passe-bas a 4 fois la cadence : sinus cardinal de
    // 4 x 12 + 1 points, fenetre de Blackman. La phase 0 est l'echantillon lui-meme.
    void design (std::array<std::array<float, Ceiling::taps>, Ceiling::phases - 1>& kernel) noexcept
    {
        constexpr int length = Ceiling::phases * Ceiling::taps + 1, centre = (length - 1) / 2;
        for (int p = 1; p < Ceiling::phases; ++p)
        {
            double total = 0.0;
            std::array<double, Ceiling::taps> h {};
            for (int k = 0; k < Ceiling::taps; ++k)
            {
                const int n = Ceiling::phases * k + p;
                const double t = (double) (n - centre) / Ceiling::phases;
                const double window = 0.42 - 0.5 * std::cos (2.0 * pi * n / (length - 1)) + 0.08 * std::cos (4.0 * pi * n / (length - 1));
                h[(std::size_t) k] = std::sin (pi * t) / (pi * t) * window;
                total += h[(std::size_t) k];
            }
            for (int k = 0; k < Ceiling::taps; ++k)
                kernel[(std::size_t) (p - 1)][(std::size_t) k] = (float) (h[(std::size_t) k] / total);
        }
    }
}

void Ceiling::prepare (double sampleRate)
{
    *this = Ceiling();
    design (kernel);
    wanted.fill (1.0f);
    held.fill (1.0f);
    sum = (double) lookahead;
    step = (float) (1.0 / (recovery * sampleRate));
}

void Ceiling::process (float& left, float& right, float ceiling) noexcept
{
    constexpr int mask = size - 1;
    at = (at + 1) & mask;
    line[0][(std::size_t) at] = left;
    line[1][(std::size_t) at] = right;

    // Crete de l'intervalle qui part de l'echantillon entre il y a `detectorDelay` : lui, et les
    // 3 points interpoles qui le suivent.
    float peak = 0.0f;
    for (const auto& channel : line)
    {
        peak = std::max (peak, std::abs (channel[(std::size_t) ((at - detectorDelay) & mask)]));
        for (const auto& phase : kernel)
        {
            float y = 0.0f;
            for (int k = 0; k < taps; ++k)
                y += phase[(std::size_t) k] * channel[(std::size_t) ((at - k) & mask)];
            peak = std::max (peak, std::abs (y));
        }
    }

    // Gain demande, puis son minimum sur la fenetre `hold`.
    const float leaving = wanted[(std::size_t) ((at - hold) & mask)];
    const float want = peak > ceiling ? ceiling / peak : 1.0f;
    wanted[(std::size_t) at] = want;
    wantedBelow += (want < 1.0f ? 1 : 0) - (leaving < 1.0f ? 1 : 0);
    float lowest = 1.0f;
    if (wantedBelow > 0)
        for (int k = 0; k < hold; ++k)
            lowest = std::min (lowest, wanted[(std::size_t) ((at - k) & mask)]);

    // Remontee lente, puis moyenne sur `lookahead` : la descente en ligne droite.
    last = std::min (lowest, last + step);
    const float out = held[(std::size_t) ((at - lookahead) & mask)];
    held[(std::size_t) at] = last;
    heldBelow += (last < 1.0f ? 1 : 0) - (out < 1.0f ? 1 : 0);
    sum += (double) last - (double) out;
    if (heldBelow == 0)
        sum = (double) lookahead; // gain 1 exact, et la somme ne derive pas
    applied = heldBelow == 0 ? 1.0f : (float) (sum / lookahead);

    left = applied * line[0][(std::size_t) ((at - latency()) & mask)];
    right = applied * line[1][(std::size_t) ((at - latency()) & mask)];
}

float Ceiling::truePeak (const float* samples, int count)
{
    std::array<std::array<float, taps>, phases - 1> kernel {};
    design (kernel);
    float peak = 0.0f;
    for (int n = 0; n < count; ++n)
    {
        peak = std::max (peak, std::abs (samples[n]));
        for (const auto& phase : kernel)
        {
            float y = 0.0f;
            for (int k = 0; k < taps && k <= n; ++k)
                y += phase[(std::size_t) k] * samples[n - k];
            peak = std::max (peak, std::abs (y));
        }
    }
    return peak;
}

} // namespace fx

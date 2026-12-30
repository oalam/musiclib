#include "fx/Eq.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace fx
{

namespace
{
    constexpr double pi = 3.14159265358979323846;
    enum class Band { lowShelf, peak, highShelf };

    // Formules du « Audio EQ Cookbook » (R. Bristow-Johnson), normalisees par a0.
    Eq::Biquad design (Band band, double hz, double db, double q, double rate) noexcept
    {
        const double a = std::pow (10.0, db / 40.0);
        const double w = 2.0 * pi * std::clamp (hz, 10.0, 0.45 * rate) / rate;
        const double cs = std::cos (w), alpha = std::sin (w) / (2.0 * std::max (q, 0.05));
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a0 = 1.0, a1 = 0.0, a2 = 0.0;
        if (band == Band::peak)
        {
            b0 = 1.0 + alpha * a;
            b1 = -2.0 * cs;
            b2 = 1.0 - alpha * a;
            a0 = 1.0 + alpha / a;
            a1 = -2.0 * cs;
            a2 = 1.0 - alpha / a;
        }
        else
        {
            const double root = 2.0 * std::sqrt (a) * alpha;
            const double sign = band == Band::lowShelf ? 1.0 : -1.0;
            b0 = a * ((a + 1.0) - sign * (a - 1.0) * cs + root);
            b1 = sign * 2.0 * a * ((a - 1.0) - sign * (a + 1.0) * cs);
            b2 = a * ((a + 1.0) - sign * (a - 1.0) * cs - root);
            a0 = (a + 1.0) + sign * (a - 1.0) * cs + root;
            a1 = -sign * 2.0 * ((a - 1.0) + sign * (a + 1.0) * cs);
            a2 = (a + 1.0) + sign * (a - 1.0) * cs - root;
        }
        return { (float) (b0 / a0), (float) (b1 / a0), (float) (b2 / a0), (float) (a1 / a0), (float) (a2 / a0) };
    }

    std::array<Eq::Biquad, 3> designAll (const Eq::Settings& s, double rate) noexcept
    {
        const double amount = (double) std::clamp (s.amount, 0.0f, 1.0f);
        const auto db = [amount] (float value) { return amount * std::clamp ((double) value, -eq::gainDb, eq::gainDb); };
        return { design (Band::lowShelf, (double) s.lowHz, db (s.lowDb), eq::shelfQ, rate),
                 design (Band::peak, (double) s.midHz, db (s.midDb), (double) s.midQ, rate),
                 design (Band::highShelf, (double) s.highHz, db (s.highDb), eq::shelfQ, rate) };
    }

    double outputDb (const Eq::Settings& s) noexcept
    {
        return (double) std::clamp (s.amount, 0.0f, 1.0f) * std::clamp ((double) s.gainDb, -eq::gainDb, eq::gainDb);
    }
}

void Eq::prepare (double sampleRate) noexcept
{
    *this = Eq();
    rate = sampleRate;
}

void Eq::update (const Settings& settings) noexcept
{
    const bool wasOn = eqOn;
    eqOn = settings.amount > 0.0f;
    if (! eqOn)
        return;
    if (! wasOn)
        states = {};
    else if (settings == set)
        return;
    set = settings;
    bands = designAll (settings, rate);
    gain = (float) std::pow (10.0, outputDb (settings) / 20.0);
}

void Eq::process (float& left, float& right) noexcept
{
    if (! eqOn)
        return;
    const auto run = [this] (std::array<State, 3>& channel, float x)
    {
        for (std::size_t b = 0; b < bands.size(); ++b)
        {
            const Biquad& k = bands[b];
            State& s = channel[b];
            const float y = k.b0 * x + s.z1; // forme directe II transposee
            s.z1 = k.b1 * x - k.a1 * y + s.z2;
            s.z2 = k.b2 * x - k.a2 * y;
            x = y;
        }
        return gain * x;
    };
    left = run (states[0], left);
    right = run (states[1], right);
}

double Eq::responseDb (const Settings& settings, double hz, double sampleRate) noexcept
{
    const std::complex<double> z = std::polar (1.0, -2.0 * pi * hz / sampleRate);
    double total = outputDb (settings);
    for (const Biquad& k : designAll (settings, sampleRate))
    {
        const std::complex<double> h = ((double) k.b0 + (double) k.b1 * z + (double) k.b2 * z * z)
                                       / (1.0 + (double) k.a1 * z + (double) k.a2 * z * z);
        total += 20.0 * std::log10 (std::max (std::abs (h), 1.0e-9));
    }
    return total;
}

} // namespace fx

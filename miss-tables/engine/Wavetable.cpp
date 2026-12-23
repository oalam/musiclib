#include "engine/Wavetable.h"

#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace misstables
{
    namespace
    {
        constexpr float pi = std::numbers::pi_v<float>;
        constexpr std::array<std::string_view, 6> names{"sine", "triangle", "saw", "square", "sinesaw", "skewsine"};

        using Spectrum = std::vector<std::complex<float>>;

        // x[n] = somme a_k sin(2 pi k n / N)  <=>  X[k] = -i a_k N / 2
        template <typename F>
        Spectrum fromSines(F amplitude)
        {
            Spectrum s(Wavetable::bins);
            const float half = static_cast<float>(Wavetable::size) * 0.5f;
            for (int k = 1; k < Wavetable::bins - 1; ++k)
                s[static_cast<std::size_t>(k)] = {0.0f, -amplitude(k) * half};
            return s;
        }

        float sawAmp(int k) { return 2.0f / (pi * static_cast<float>(k)); }

        Wavetable build(int index)
        {
            switch (index)
            {
                case 0: return Wavetable::fromSpectrum(fromSines([](int k) { return k == 1 ? 1.0f : 0.0f; }), 1);
                case 1:
                    return Wavetable::fromSpectrum(fromSines([](int k) {
                        if (k % 2 == 0)
                            return 0.0f;
                        const float sign = ((k - 1) / 2) % 2 == 0 ? 1.0f : -1.0f;
                        return sign * 8.0f / (pi * pi * static_cast<float>(k) * static_cast<float>(k));
                    }), 1);
                case 2: return Wavetable::fromSpectrum(fromSines(sawAmp), 1);
                case 3:
                    return Wavetable::fromSpectrum(
                        fromSines([](int k) { return k % 2 == 0 ? 0.0f : 4.0f / (pi * static_cast<float>(k)); }), 1);
                case 4: // DUAL-VCO.md 3.1 : moitie sinus, moitie scie, en phase
                    return Wavetable::fromSpectrum(
                        fromSines([](int k) { return 0.5f * sawAmp(k) + (k == 1 ? 0.5f : 0.0f); }), 1);
                default:
                {
                    // DUAL-VCO.md 3.1 : sinus a phase deformee, sin(2 pi phi^1,6)
                    std::vector<float> x(Wavetable::size);
                    for (int n = 0; n < Wavetable::size; ++n)
                    {
                        const float phi = static_cast<float>(n) / static_cast<float>(Wavetable::size);
                        x[static_cast<std::size_t>(n)] = std::sin(2.0f * pi * std::pow(phi, 1.6f));
                    }
                    return Wavetable::fromCycles(x, 1);
                }
            }
        }
    }

    void fft(std::vector<std::complex<float>>& a, bool inverse)
    {
        const std::size_t n = a.size();
        for (std::size_t i = 1, j = 0; i < n; ++i)
        {
            std::size_t bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(a[i], a[j]);
        }
        for (std::size_t len = 2; len <= n; len <<= 1)
        {
            const double angle = 2.0 * std::numbers::pi / static_cast<double>(len) * (inverse ? 1.0 : -1.0);
            const std::complex<double> wl(std::cos(angle), std::sin(angle));
            for (std::size_t i = 0; i < n; i += len)
            {
                std::complex<double> w(1.0, 0.0);
                for (std::size_t k = 0; k < len / 2; ++k)
                {
                    const std::complex<float> wf(static_cast<float>(w.real()), static_cast<float>(w.imag()));
                    const auto u = a[i + k];
                    const auto v = a[i + k + len / 2] * wf;
                    a[i + k] = u + v;
                    a[i + k + len / 2] = u - v;
                    w *= wl;
                }
            }
        }
        if (inverse)
            for (auto& x : a)
                x /= static_cast<float>(n);
    }

    int Wavetable::levelFor(double frequency, double rate)
    {
        const double maxHarmonics = rate * 0.5 / frequency;
        int level = 0;
        while (level < levels - 1 && static_cast<double>(harmonicsAt(level)) > maxHarmonics)
            ++level;
        return level;
    }

    Wavetable Wavetable::fromCycles(const std::vector<float>& samples, int frames)
    {
        Spectrum all;
        all.reserve(static_cast<std::size_t>(frames * bins));
        Spectrum work(size);
        for (int f = 0; f < frames; ++f)
        {
            for (int n = 0; n < size; ++n)
                work[static_cast<std::size_t>(n)] = samples[static_cast<std::size_t>(f * size + n)];
            fft(work, false);
            work[0] = 0.0f; // pas de composante continue
            all.insert(all.end(), work.begin(), work.begin() + bins);
        }
        return fromSpectrum(std::move(all), frames);
    }

    Wavetable Wavetable::fromSpectrum(std::vector<std::complex<float>> spectrum, int frames)
    {
        Wavetable t;
        t.frames_ = frames;
        t.spectrum_ = std::move(spectrum);
        t.buildLevels();
        return t;
    }

    void Wavetable::buildLevels()
    {
        data_.assign(static_cast<std::size_t>(frames_ * levels) * (size + 1), 0.0f);
        Spectrum work(size);
        for (int f = 0; f < frames_; ++f)
        {
            const auto* x = spectrum_.data() + static_cast<std::size_t>(f * bins);
            for (int level = 0; level < levels; ++level)
            {
                std::fill(work.begin(), work.end(), std::complex<float>{});
                for (int k = 1; k <= harmonicsAt(level); ++k)
                {
                    work[static_cast<std::size_t>(k)] = x[k];
                    work[static_cast<std::size_t>(size - k)] = std::conj(x[k]);
                }
                fft(work, true);
                auto* d = data_.data() + static_cast<std::size_t>(f * levels + level) * (size + 1);
                for (int n = 0; n < size; ++n)
                    d[n] = work[static_cast<std::size_t>(n)].real();
                d[size] = d[0];
            }
        }
    }

    int factoryTableCount() { return static_cast<int>(names.size()); }

    std::string_view factoryTableName(int index) { return names[static_cast<std::size_t>(index)]; }

    int findFactoryTable(std::string_view name)
    {
        for (std::size_t i = 0; i < names.size(); ++i)
            if (names[i] == name)
                return static_cast<int>(i);
        return -1;
    }

    const Wavetable& factoryTable(int index)
    {
        static const std::array<Wavetable, 6> tables{build(0), build(1), build(2), build(3), build(4), build(5)};
        return tables[static_cast<std::size_t>(index)];
    }
}

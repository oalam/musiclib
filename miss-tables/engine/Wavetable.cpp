#include "engine/Wavetable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>

#include <pffft.h>

namespace misstables
{
    namespace
    {
        constexpr float pi = std::numbers::pi_v<float>;
        constexpr std::array<std::string_view, 10> names{"sine", "triangle", "saw", "square", "sinesaw",
                                                         "skewsine", "harmo", "pwm", "fold", "formant"};
        constexpr int sweepFrames = 64; // cycles des tables d'usine a balayer (SPEC.md, slice 5)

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

        // Spectres de cycles mis bout a bout, sans composante continue.
        Spectrum analyse(const std::vector<float>& samples, int frames)
        {
            Spectrum all;
            all.reserve(static_cast<std::size_t>(frames * Wavetable::bins));
            Spectrum work(Wavetable::size);
            for (int f = 0; f < frames; ++f)
            {
                for (int n = 0; n < Wavetable::size; ++n)
                    work[static_cast<std::size_t>(n)] = samples[static_cast<std::size_t>(f * Wavetable::size + n)];
                fft(work, false);
                work[0] = 0.0f;
                all.insert(all.end(), work.begin(), work.begin() + Wavetable::bins);
            }
            return all;
        }

        // Ramene chaque cycle a une crete de 1.
        void normalise(Spectrum& all, int frames)
        {
            Spectrum work(Wavetable::size);
            for (int f = 0; f < frames; ++f)
            {
                auto* x = all.data() + static_cast<std::size_t>(f * Wavetable::bins);
                std::fill(work.begin(), work.end(), std::complex<float>{});
                for (int k = 1; k < Wavetable::bins - 1; ++k)
                {
                    work[static_cast<std::size_t>(k)] = x[k];
                    work[static_cast<std::size_t>(Wavetable::size - k)] = std::conj(x[k]);
                }
                fft(work, true);
                float peak = 0.0f;
                for (const auto& v : work)
                    peak = std::max(peak, std::abs(v.real()));
                if (peak > 0.0f)
                    for (int k = 0; k < Wavetable::bins; ++k)
                        x[k] /= peak;
            }
        }

        // Table a balayer : le spectre du cycle f (de 0 a 63) vient de cycleAt.
        template <typename F>
        Wavetable sweep(F cycleAt)
        {
            Spectrum all;
            all.reserve(static_cast<std::size_t>(sweepFrames * Wavetable::bins));
            for (int f = 0; f < sweepFrames; ++f)
            {
                const Spectrum one = cycleAt(f, static_cast<float>(f) / static_cast<float>(sweepFrames - 1));
                all.insert(all.end(), one.begin(), one.end());
            }
            normalise(all, sweepFrames);
            return Wavetable::fromSpectrum(std::move(all), sweepFrames);
        }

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
                case 6: // harmo : du sinus vers la scie, un harmonique de plus par cycle
                    return sweep([](int f, float) { return fromSines([f](int k) { return k <= f + 1 ? sawAmp(k) : 0.0f; }); });
                case 7: // pwm : +1 sur [0, w[, -1 ensuite ; w de 50 % a 3 %
                    return sweep([](int, float t) {
                        const float w = 0.5f - 0.47f * t;
                        Spectrum s(Wavetable::bins);
                        for (int k = 1; k < Wavetable::bins - 1; ++k)
                        {
                            // X[k] = N (1 - e^(-i 2 pi k w)) / (i pi k)
                            const std::complex<float> edge = 1.0f - std::polar(1.0f, -2.0f * pi * static_cast<float>(k) * w);
                            s[static_cast<std::size_t>(k)] = edge * static_cast<float>(Wavetable::size)
                                                             / std::complex<float>(0.0f, pi * static_cast<float>(k));
                        }
                        return s;
                    });
                case 8: // fold : sin(g sin), g de pi / 2 (presque un sinus) a 4 pi
                    return sweep([](int, float t) {
                        const float g = pi * (0.5f + 3.5f * t);
                        std::vector<float> x(Wavetable::size);
                        for (int n = 0; n < Wavetable::size; ++n)
                            x[static_cast<std::size_t>(n)] = std::sin(g * std::sin(2.0f * pi * static_cast<float>(n) / static_cast<float>(Wavetable::size)));
                        return analyse(x, 1);
                    });
                case 9: // formant : une bosse d'harmoniques qui monte de 1 a 40, le fondamental reste
                    return sweep([](int, float t) {
                        const float centre = 1.0f + 39.0f * t;
                        const float width = 1.0f + centre / 8.0f;
                        return fromSines([centre, width](int k) {
                            const float d = (static_cast<float>(k) - centre) / width;
                            const float bump = k <= 128 ? std::exp(-0.5f * d * d) : 0.0f;
                            return k == 1 ? std::max(bump, 0.3f) : bump;
                        });
                    });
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
        return fromSpectrum(analyse(samples, frames), frames);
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
        magnitude_.assign(spectrum_.size(), 0.0f);
        unitRe_.assign(spectrum_.size(), 0.0f);
        unitIm_.assign(spectrum_.size(), 0.0f);
        for (std::size_t i = 0; i < spectrum_.size(); ++i)
        {
            if (i % bins == 0 || i % bins == bins - 1)
                continue;
            const float m = std::abs(spectrum_[i]);
            magnitude_[i] = m / static_cast<float>(size);
            if (m > 1.0e-6f)
            {
                const std::complex<float> u = spectrum_[i] / m;
                unitRe_[i] = u.real();
                unitIm_[i] = u.imag();
            }
        }
    }

    namespace
    {
        // Transformees inverses reelles de pffft (slice 27.B), une par taille
        // de cycle calcule : 64, 128 ... 2 048 points.
        constexpr int smallestBits = 6;
        constexpr int largestBits = 11;

        struct MorphTables
        {
            std::array<PFFFT_Setup*, largestBits - smallestBits + 1> setups{};
            MorphTables()
            {
                for (int bits = smallestBits; bits <= largestBits; ++bits)
                {
                    PFFFT_Setup* setup = pffft_new_setup(1 << bits, PFFFT_REAL);
                    if (setup == nullptr)
                        throw TransformError("pffft refuse la taille " + std::to_string(1 << bits));
                    setups[static_cast<std::size_t>(bits - smallestBits)] = setup;
                }
            }
            ~MorphTables()
            {
                for (PFFFT_Setup* setup : setups)
                    pffft_destroy_setup(setup);
            }
            MorphTables(const MorphTables&) = delete;
            MorphTables& operator=(const MorphTables&) = delete;

            // n : puissance de 2 de 64 a 2 048 (Wavetable::morphSize).
            const PFFFT_Setup* setup(int n) const
            {
                int bits = smallestBits;
                while ((1 << bits) < n)
                    ++bits;
                return setups[static_cast<std::size_t>(bits - smallestBits)];
            }
        };

        const MorphTables& morphTables()
        {
            static const MorphTables tables;
            return tables;
        }
    }

    void Wavetable::prepareMorph() { morphTables(); }

    MorphWork::MorphWork()
        : transform(static_cast<std::size_t>(parts * Wavetable::size) + alignment / sizeof(float), 0.0f), values(6 * (Wavetable::size / 2), 0.0f)
    {
    }

    float* MorphWork::part(int index)
    {
        const auto address = reinterpret_cast<std::uintptr_t>(transform.data());
        const std::uintptr_t skip = (alignment - address % alignment) % alignment;
        return transform.data() + skip / sizeof(float) + static_cast<std::size_t>(index * Wavetable::size);
    }

    namespace
    {
        constexpr int half = Wavetable::size / 2; // harmoniques 1 a 1 023, indice = rang

        using proc::Bins;

        // Applique le traitement d'un etage aux harmoniques 1 a count de `in`.
        // Rend vrai si le resultat est dans `out`. `limit` : rang du dernier
        // harmonique valide de `in`.
        bool applyStage(const MorphOptions::Stage& stage, const Bins& in, const Bins& out, int count, int limit)
        {
            const float amount = std::clamp(stage.amount, -1.0f, 1.0f);
            const ProcessorEntry* entry = processorAt(stage.type);
            if (amount == 0.0f || entry == nullptr || entry->spectrum == nullptr)
                return false;
            return entry->spectrum(amount, in, out, count, limit);
        }
    }

    void Wavetable::morph(float position, int level, float* out, MorphWork& work, const MorphOptions& options) const
    {
        const auto& tables = morphTables();
        const int n = morphSize(level);
        const int harmonics = std::min(harmonicsAt(level), n / 2 - 1);
        const bool staged = options.anyStage();
        // Un traitement peut lire plus haut que la bande gardee : en remontant
        // la chaine, le nombre d'harmoniques que chaque etage doit recevoir.
        int needed[proc::perOp + 1];
        needed[proc::perOp] = harmonics;
        for (int s = proc::perOp - 1; s >= 0; --s)
        {
            const auto& stage = options.stages[s];
            const float amount = std::clamp(stage.amount, -1.0f, 1.0f);
            const auto wanted = static_cast<float>(needed[s + 1]);
            const ProcessorEntry* entry = processorAt(stage.type);
            const float highest = entry != nullptr && entry->reach != nullptr ? entry->reach(amount, wanted) : wanted;
            needed[s] = std::max(needed[s + 1], std::min(half - 1, static_cast<int>(highest) + 2));
        }
        const int sources = staged ? needed[0] : harmonics;

        const float p = std::clamp(position, 0.0f, 1.0f) * static_cast<float>(frames_ - 1);
        const int first = std::min(static_cast<int>(p), frames_ - 1);
        const int second = std::min(first + 1, frames_ - 1);
        const float t = p - static_cast<float>(first);
        const float* ma = magnitude_.data() + static_cast<std::size_t>(first * bins);
        const float* mb = magnitude_.data() + static_cast<std::size_t>(second * bins);
        const float* uaRe = unitRe_.data() + static_cast<std::size_t>(first * bins);
        const float* uaIm = unitIm_.data() + static_cast<std::size_t>(first * bins);
        const float* ubRe = unitRe_.data() + static_cast<std::size_t>(second * bins);
        const float* ubIm = unitIm_.data() + static_cast<std::size_t>(second * bins);

        float* v = work.values.data();
        Bins now{v, v + half, v + 2 * half};
        Bins other{v + 3 * half, v + 4 * half, v + 5 * half};
        if (staged)
        {
            now.m[half - 1] = 0.0f;
            other.m[0] = 0.0f;
        }
        // Fondu des deux cycles (slice 27.C) : boucles sans test ni appel,
        // sur des plans de flottants, pour que le compilateur en traite 4 a
        // la fois. Les memes operations qu'avant, harmonique par harmonique.
        float* __restrict dm = now.m;
        float* __restrict dre = now.re;
        float* __restrict dim = now.im;
        if (options.mix) // melange simple : fondu des deux spectres complexes
        {
            for (int k = 1; k <= sources; ++k)
            {
                const float re = ma[k] * uaRe[k] + (mb[k] * ubRe[k] - ma[k] * uaRe[k]) * t;
                const float im = ma[k] * uaIm[k] + (mb[k] * ubIm[k] - ma[k] * uaIm[k]) * t;
                const float m = std::sqrt(re * re + im * im);
                const float scale = m > 1.0e-12f ? 1.0f / m : 0.0f;
                dm[k] = m;
                dre[k] = re * scale;
                dim[k] = im * scale;
            }
        }
        else
        {
            // Phases opposees a mi-chemin : celle du cycle le plus proche.
            const float* nearRe = t < 0.5f ? uaRe : ubRe;
            const float* nearIm = t < 0.5f ? uaIm : ubIm;
            for (int k = 1; k <= sources; ++k)
            {
                const float re = uaRe[k] + (ubRe[k] - uaRe[k]) * t;
                const float im = uaIm[k] + (ubIm[k] - uaIm[k]) * t;
                const float norm = re * re + im * im;
                const bool opposed = norm < 1.0e-9f;
                const float scale = 1.0f / std::sqrt(opposed ? 1.0f : norm);
                dm[k] = ma[k] + (mb[k] - ma[k]) * t;
                dre[k] = opposed ? nearRe[k] : re * scale;
                dim[k] = opposed ? nearIm[k] : im * scale;
            }
        }
        if (staged)
            for (int s = 0; s < proc::perOp; ++s)
                if (options.stages[s].type != proc::off && applyStage(options.stages[s], now, other, needed[s + 1], needed[s]))
                    std::swap(now, other);

        // Transformee inverse reelle : le cycle est reel, donc la moitie du
        // spectre suffit. Ordre de pffft : partie reelle et imaginaire de
        // chaque harmonique a la suite ; les deux premieres cases tiennent le
        // continu et la demi-cadence, vides ici.
        float* spectrum = work.part(0);
        float* cycle = work.part(1);
        std::fill(spectrum, spectrum + n, 0.0f);
        for (int k = 1; k <= harmonics; ++k)
        {
            spectrum[2 * k] = now.m[k] * now.re[k];
            spectrum[2 * k + 1] = now.m[k] * now.im[k];
        }
        pffft_transform_ordered(tables.setup(n), spectrum, cycle, work.part(2), PFFFT_BACKWARD);
        std::copy(cycle, cycle + n, out);
        out[n] = out[0];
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
        static const std::array<Wavetable, 10> tables{build(0), build(1), build(2), build(3), build(4),
                                                       build(5), build(6), build(7), build(8), build(9)};
        return tables[static_cast<std::size_t>(index)];
    }
}

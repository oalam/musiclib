#include "engine/Wavetable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>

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
        unit_.assign(spectrum_.size(), std::complex<float>{});
        for (std::size_t i = 0; i < spectrum_.size(); ++i)
        {
            if (i % bins == 0 || i % bins == bins - 1)
                continue;
            const float m = std::abs(spectrum_[i]);
            magnitude_[i] = m / static_cast<float>(size);
            if (m > 1.0e-6f)
                unit_[i] = spectrum_[i] / m;
        }
    }

    namespace
    {
        constexpr int fftBits = 11; // 2 048 points

        struct MorphTables
        {
            std::array<std::complex<float>, Wavetable::size / 2> twiddle; // e^(+i 2 pi j / 2048)
            std::array<std::uint16_t, Wavetable::size> reversed;          // indices aux bits retournes
            MorphTables()
            {
                for (std::size_t j = 0; j < twiddle.size(); ++j)
                {
                    const double a = 2.0 * std::numbers::pi * static_cast<double>(j) / Wavetable::size;
                    twiddle[j] = {static_cast<float>(std::cos(a)), static_cast<float>(std::sin(a))};
                }
                for (std::size_t i = 0; i < reversed.size(); ++i)
                {
                    std::size_t r = 0;
                    for (int b = 0; b < fftBits; ++b)
                        r |= ((i >> b) & 1u) << (fftBits - 1 - b);
                    reversed[i] = static_cast<std::uint16_t>(r);
                }
            }
        };

        const MorphTables& morphTables()
        {
            static const MorphTables tables;
            return tables;
        }
    }

    void Wavetable::prepareMorph() { morphTables(); }

    MorphWork::MorphWork() : fft(Wavetable::size), values(6 * (Wavetable::size / 2), 0.0f) {}

    namespace
    {
        constexpr int half = Wavetable::size / 2; // harmoniques 1 a 1 023, indice = rang

        // Un jeu de spectre : amplitude et phase (vecteur unite) par harmonique.
        struct Bins
        {
            float* m;
            float* re;
            float* im;
        };

        // Amplitude lue entre deux harmoniques de `in`, a la position q ; la
        // phase est celle du plus fort des deux voisins.
        inline void pull(const Bins& in, float q, int limit, float& m, int& from)
        {
            if (q < 1.0f || q >= static_cast<float>(limit))
            {
                m = 0.0f;
                from = 0;
                return;
            }
            const int k = static_cast<int>(q);
            const float f = q - static_cast<float>(k);
            m = in.m[k] + (in.m[k + 1] - in.m[k]) * f;
            from = in.m[k] >= in.m[k + 1] ? k : k + 1;
        }

        // Applique un traitement aux harmoniques 1 a count de `in`, resultat
        // dans `out` (ou sur place pour SMEAR). Rend vrai si `out` est ecrit.
        // Ramene l'energie des harmoniques 1 a count de `out` a celle de `in` :
        // un spectre deplace ne doit pas sonner plus fort (gain borne a 4).
        void keepEnergy(const Bins& in, const Bins& out, int count)
        {
            float before = 0.0f;
            float after = 0.0f;
            for (int k = 1; k <= count; ++k)
            {
                before += in.m[k] * in.m[k];
                after += out.m[k] * out.m[k];
            }
            if (after <= 0.0f)
                return;
            const float gain = std::min(4.0f, std::sqrt(before / after));
            for (int k = 1; k <= count; ++k)
                out.m[k] *= gain;
        }

        // `limit` : rang du dernier harmonique valide de `in`.
        bool applyStage(const MorphOptions::Stage& stage, const Bins& in, const Bins& out, int count, int limit)
        {
            const float amount = std::clamp(stage.amount, -1.0f, 1.0f);
            if (amount == 0.0f)
                return false;
            if (stage.type == proc::smear)
            {
                // Rotation de c (k - 1)^2 : differences secondes constantes,
                // donc deux produits complexes par harmonique.
                const float c = amount * 2.0f * pi / 256.0f;
                std::complex<float> rotation(1.0f, 0.0f);
                std::complex<float> step = std::polar(1.0f, c);
                const std::complex<float> stepStep = std::polar(1.0f, 2.0f * c);
                for (int k = 2; k <= count; ++k)
                {
                    rotation *= step;
                    step *= stepStep;
                    const float re = in.re[k] * rotation.real() - in.im[k] * rotation.imag();
                    in.im[k] = in.re[k] * rotation.imag() + in.im[k] * rotation.real();
                    in.re[k] = re;
                }
                return false;
            }
            if (stage.type == proc::stretch)
            {
                // L'harmonique k va en k^e : la cible j lit la source j^(1 / e).
                const float inverse = std::exp2(-amount);
                for (int j = 1; j <= count; ++j)
                {
                    int from = 0;
                    pull(in, std::pow(static_cast<float>(j), inverse), limit, out.m[j], from);
                    out.re[j] = in.re[from];
                    out.im[j] = in.im[from];
                }
                keepEnergy(in, out, count);
                return true;
            }
            if (stage.type == proc::formant)
            {
                // L'enveloppe glisse de 2^amount ; chaque harmonique garde sa phase.
                const float inverse = std::exp2(-amount);
                for (int j = 1; j <= count; ++j)
                {
                    int from = 0;
                    pull(in, static_cast<float>(j) * inverse, limit, out.m[j], from);
                    const bool own = in.m[j] > 0.0f;
                    out.re[j] = in.re[own ? j : from];
                    out.im[j] = in.im[own ? j : from];
                }
                keepEnergy(in, out, count);
                if (amount > 0.0f)
                {
                    const float trim = std::pow(10.0f, -proc::formantTrimDb * amount / 20.0f);
                    for (int j = 1; j <= count; ++j)
                        out.m[j] *= trim;
                }
                return true;
            }
            return false;
        }
    }

    void Wavetable::morph(float position, int level, float* out, MorphWork& work, const MorphOptions& options) const
    {
        const auto& tables = morphTables();
        const int n = morphSize(level);
        int shift = 0; // 2 048 / n = 2^shift
        while ((n << shift) < size)
            ++shift;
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
            float highest = wanted;
            if (stage.type == proc::stretch)
                highest = std::pow(wanted, std::exp2(-amount));
            else if (stage.type == proc::formant)
                highest = wanted * std::exp2(-amount);
            needed[s] = std::max(needed[s + 1], std::min(half - 1, static_cast<int>(highest) + 2));
        }
        const int sources = staged ? needed[0] : harmonics;

        const float p = std::clamp(position, 0.0f, 1.0f) * static_cast<float>(frames_ - 1);
        const int first = std::min(static_cast<int>(p), frames_ - 1);
        const int second = std::min(first + 1, frames_ - 1);
        const float t = p - static_cast<float>(first);
        const float* ma = magnitude_.data() + static_cast<std::size_t>(first * bins);
        const float* mb = magnitude_.data() + static_cast<std::size_t>(second * bins);
        const std::complex<float>* ua = unit_.data() + static_cast<std::size_t>(first * bins);
        const std::complex<float>* ub = unit_.data() + static_cast<std::size_t>(second * bins);

        float* v = work.values.data();
        Bins now{v, v + half, v + 2 * half};
        Bins other{v + 3 * half, v + 4 * half, v + 5 * half};
        if (staged)
        {
            now.m[half - 1] = 0.0f;
            other.m[0] = 0.0f;
        }
        for (int k = 1; k <= sources; ++k)
        {
            float m;
            float re;
            float im;
            if (options.mix) // melange simple : fondu des deux spectres complexes
            {
                re = ma[k] * ua[k].real() + (mb[k] * ub[k].real() - ma[k] * ua[k].real()) * t;
                im = ma[k] * ua[k].imag() + (mb[k] * ub[k].imag() - ma[k] * ua[k].imag()) * t;
                m = std::sqrt(re * re + im * im);
                const float scale = m > 1.0e-12f ? 1.0f / m : 0.0f;
                re *= scale;
                im *= scale;
            }
            else
            {
                m = ma[k] + (mb[k] - ma[k]) * t;
                re = ua[k].real() + (ub[k].real() - ua[k].real()) * t;
                im = ua[k].imag() + (ub[k].imag() - ua[k].imag()) * t;
                const float norm = re * re + im * im;
                if (norm < 1.0e-9f) // phases opposees a mi-chemin : celle du cycle le plus proche
                {
                    const auto& u = t < 0.5f ? ua[k] : ub[k];
                    re = u.real();
                    im = u.imag();
                }
                else
                {
                    const float scale = 1.0f / std::sqrt(norm);
                    re *= scale;
                    im *= scale;
                }
            }
            now.m[k] = m;
            now.re[k] = re;
            now.im[k] = im;
        }
        if (staged)
            for (int s = 0; s < proc::perOp; ++s)
                if (options.stages[s].type != proc::off && applyStage(options.stages[s], now, other, needed[s + 1], needed[s]))
                    std::swap(now, other);

        std::complex<float>* a = work.fft.data();
        std::fill(a, a + n, std::complex<float>{});
        for (int k = 1; k <= harmonics; ++k)
        {
            // Places aux indices retournes : la transformee part de la.
            const float re = now.m[k] * now.re[k];
            const float im = now.m[k] * now.im[k];
            a[tables.reversed[static_cast<std::size_t>(k)] >> shift] = {re, im};
            a[tables.reversed[static_cast<std::size_t>(n - k)] >> shift] = {re, -im};
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const int halfLen = len / 2;
            const int stride = size / len;
            for (int i = 0; i < n; i += len)
                for (int j = 0; j < halfLen; ++j)
                {
                    const auto w = tables.twiddle[static_cast<std::size_t>(j * stride)];
                    const auto u = a[i + j];
                    const auto& x = a[i + j + halfLen];
                    const std::complex<float> y(x.real() * w.real() - x.imag() * w.imag(), x.real() * w.imag() + x.imag() * w.real());
                    a[i + j] = u + y;
                    a[i + j + halfLen] = u - y;
                }
        }
        for (int i = 0; i < n; ++i)
            out[i] = a[i].real();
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

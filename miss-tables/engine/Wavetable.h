#pragma once

#include <complex>
#include <string_view>
#include <vector>

// Table d'onde : N cycles de 2048 echantillons. Chaque cycle est garde en
// spectre (SPEC.md, « le format de table garde le spectre de chaque cycle ») ;
// la lecture se fait dans des copies limitees en bande tirees de ce spectre,
// une par octave, pour que la note ne replie pas.
namespace misstables
{
    class Wavetable
    {
    public:
        static constexpr int size = 2048;
        static constexpr int levels = 11; // 1023, 512, 256 ... 1 harmoniques
        static constexpr int bins = size / 2 + 1;

        // Harmoniques gardes dans la copie d'un niveau.
        static constexpr int harmonicsAt(int level) { return level == 0 ? size / 2 - 1 : (size / 2) >> level; }

        // Niveau le plus riche dont aucun harmonique ne depasse rate / 2.
        static int levelFor(double frequency, double rate);

        // Depuis des cycles mis bout a bout (frames * size echantillons).
        static Wavetable fromCycles(const std::vector<float>& samples, int frames);

        // Depuis des spectres mis bout a bout (frames * bins valeurs, bin 0 = continu).
        static Wavetable fromSpectrum(std::vector<std::complex<float>> spectrum, int frames);

        int frames() const { return frames_; }
        const std::vector<std::complex<float>>& spectrum() const { return spectrum_; }

        // phase dans [0, 1[, position dans [0, 1] le long des cycles.
        float read(int level, float position, float phase) const
        {
            const float x = phase * static_cast<float>(size);
            const int i = static_cast<int>(x);
            const float f = x - static_cast<float>(i);
            if (frames_ == 1)
                return lerp(cycle(0, level), i, f);
            const float p = position * static_cast<float>(frames_ - 1);
            const int a = static_cast<int>(p);
            if (a >= frames_ - 1)
                return lerp(cycle(frames_ - 1, level), i, f);
            const float t = p - static_cast<float>(a);
            const float va = lerp(cycle(a, level), i, f);
            return va + (lerp(cycle(a + 1, level), i, f) - va) * t;
        }

    private:
        static float lerp(const float* d, int i, float f) { return d[i] + (d[i + 1] - d[i]) * f; }
        const float* cycle(int frame, int level) const
        {
            return data_.data() + static_cast<std::size_t>(frame * levels + level) * (size + 1);
        }
        void buildLevels();

        int frames_ = 0;
        std::vector<std::complex<float>> spectrum_; // frames * bins
        std::vector<float> data_; // frames * levels * (size + 1), dernier = premier
    };

    // Transformee de Fourier en place, taille puissance de 2. Hors temps reel.
    void fft(std::vector<std::complex<float>>& a, bool inverse);

    // Tables d'usine : sine, triangle, saw, square, sinesaw, skewsine.
    int factoryTableCount();
    std::string_view factoryTableName(int index);
    int findFactoryTable(std::string_view name); // -1 si inconnue
    const Wavetable& factoryTable(int index);
}

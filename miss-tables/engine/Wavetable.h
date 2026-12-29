#pragma once

#include "engine/Processor.h"

#include <complex>
#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <vector>

// Table d'onde : N cycles de 2048 echantillons. Chaque cycle est garde en
// spectre (SPEC.md, « le format de table garde le spectre de chaque cycle ») ;
// la lecture se fait dans des copies limitees en bande tirees de ce spectre,
// une par octave, pour que la note ne replie pas.
namespace misstables
{
    // La transformee du calcul de cycle n'a pas pu etre preparee.
    class TransformError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    // Ce que demande un calcul de cycle, en plus de la position.
    struct MorphOptions
    {
        bool mix = false; // fondu entre deux cycles : melange simple au lieu du morphing spectral
        struct Stage { int type = proc::off; float amount = 0.0f; };
        Stage stages[proc::perOp]{};
        bool anyStage() const
        {
            for (const auto& s : stages)
                if (s.type != proc::off && s.amount != 0.0f)
                    return true;
            return false;
        }
    };

    // Espace de travail d'un calcul de cycle ; alloue a la construction.
    struct MorphWork
    {
        MorphWork();
        // Transformee inverse (pffft, slice 27.B) : spectre pose, cycle rendu
        // et espace de travail, 2 048 flottants chacun. pffft les veut
        // alignes : part(i) rend le debut aligne de la tranche i (0 a 2),
        // recalcule a l'usage pour que la copie de l'objet reste valide.
        static constexpr int parts = 3;
        static constexpr std::size_t alignment = 64;
        float* part(int index);
        std::vector<float> transform;
        std::vector<float> values; // 6 x 1 024 : amplitude et phase, deux jeux
    };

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

        // Morphing spectral (SPEC.md, slice 5.B). Taille du cycle calcule pour
        // un niveau : 4 points au moins par periode de l'harmonique le plus
        // haut, de 64 a 2 048 points (niveau 0 : 2 points, comme la copie lue
        // en melange).
        static constexpr int morphSize(int level)
        {
            const int wanted = 4 * ((size / 2) >> level);
            return wanted > size ? size : (wanted < 64 ? 64 : wanted);
        }

        // Le cycle entendu a cette position, limite aux harmoniques du niveau :
        // amplitude de chaque harmonique interpolee en ligne droite entre les
        // deux cycles voisins, phase par le plus court chemin. Ecrit
        // morphSize(level) + 1 valeurs dans out (la derniere = la premiere).
        // Les traitements spectraux des options passent sur le spectre avant
        // la transformee. Sans allocation, pour le fil audio.
        void morph(float position, int level, float* out, MorphWork& work, const MorphOptions& options = {}) const;

        // Calcule les tables de la transformee ; a appeler hors du fil audio.
        static void prepareMorph();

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
        // Pour le calcul de cycle : amplitude de
        // chaque harmonique (x[n] = 2 Re somme m_k u_k e^(i 2 pi k n / N)) et
        // sa phase en vecteur unite (nul si l'amplitude est nulle).
        std::vector<float> magnitude_;          // frames * bins
        // Phase de chaque harmonique en vecteur unite, parties reelle et
        // imaginaire dans deux plans : le fondu du calcul de cycle en lit 4 a
        // la fois (slice 27.C).
        std::vector<float> unitRe_; // frames * bins
        std::vector<float> unitIm_; // frames * bins
    };

    // Transformee de Fourier en place, taille puissance de 2. Hors temps reel.
    void fft(std::vector<std::complex<float>>& a, bool inverse);

    // Tables d'usine. Un cycle : sine, triangle, saw, square, sinesaw, skewsine.
    // 64 cycles a balayer : harmo, pwm, fold, formant.
    int factoryTableCount();
    std::string_view factoryTableName(int index);
    int findFactoryTable(std::string_view name); // -1 si inconnue
    const Wavetable& factoryTable(int index);
}

// Machine SWARMER (ARBITRAGES.md, slice 13.C) : un oscillateur principal et
// un essaim de six oscillateurs desaccordes par paires, d'apres la machine
// du Digitone II (DIGITONE.md, « SWARMER »). Premiere machine de la prise
// (slice 13.A) : une page de 8 places, TUNE (source.pitch) en A, 7 cases de
// B a H.

#include "engine/Source.h"
#include "engine/Wavetable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace misstables
{
    namespace
    {
        constexpr float rate = 48000.0f;
        constexpr float twoPi = 6.2831853f;

        // Places des cases : page 1, encodeurs B a H, soit les cases 2 a 8.
        enum Case { swrm = 1, det, mix, moct, mainWave, anim, nmod };

        class SwarmerModel final : public SourceModel
        {
        public:
            static constexpr int pairs = 3;
            static constexpr int swarm = 2 * pairs;
            // Ecart de chaque paire, en part de l'ecart de la plus large : inegaux.
            static constexpr std::array<float, pairs> spread{1.0f, 0.62f, 0.27f};
            // Vitesse du LFO cache de chaque paire, en Hz : non multiples l'une de l'autre.
            static constexpr std::array<float, pairs> animHz{0.31f, 0.53f, 0.83f};
            static constexpr float mainGain = 0.4f;
            // Six oscillateurs sans lien de phase : a MIX a fond, l'essaim a la puissance du principal.
            static constexpr float swarmGain = 0.4f / 2.4494897f;

            SwarmerModel()
                : waves_{&factoryTable(findFactoryTable("sine")), &factoryTable(findFactoryTable("triangle")),
                         &factoryTable(findFactoryTable("saw")), &factoryTable(findFactoryTable("square"))}
            {
                reset();
            }

            void reset() override
            {
                mainPhase_ = 0.0f;
                for (int i = 0; i < swarm; ++i)
                {
                    phase_[static_cast<std::size_t>(i)] = random();
                    drift_[static_cast<std::size_t>(i)] = 0.0f;
                }
                for (int k = 0; k < pairs; ++k)
                    animPhase_[static_cast<std::size_t>(k)] = random();
                mix_ = -1.0f;
            }

            void render(const Frame& frame, float* out, float* aux, int n) override
            {
                const float* c = frame.cases;
                if (frame.strike)
                {
                    // Le principal repart de zero, l'essaim au hasard.
                    mainPhase_ = 0.0f;
                    for (float& p : phase_)
                        p = random();
                }
                const float count = static_cast<float>(n);

                // Hauteurs, relues a chaque tranche.
                const float hz = 440.0f * std::exp2((frame.note - 69.0f) / 12.0f);
                const int octave = caseStep(c[moct], 3); // 0, -1, -2
                const float mainHz = hz * std::exp2(-static_cast<float>(octave));
                const float mainStep = mainHz / rate;
                // DET : course douce jusqu'au milieu (0,3 demi-ton pour la paire la
                // plus large), franche au-dela (0,8 demi-ton a fond). Sous le la 2
                // (note 45, 110 Hz) l'essaim se resserre de moitie par octave, jusqu'au
                // quart : dans le grave, le meme ecart en demi-tons fait battre les
                // harmoniques aigus si vite qu'on n'entend plus que du bruit (ecoute
                // du 2026-12-26).
                const float d = c[det];
                const float tight = std::clamp(std::exp2((frame.note - 45.0f) / 12.0f), 0.25f, 1.0f);
                const float wide = tight * (d <= 0.5f ? 1.2f * d * d : 0.3f + 1.0f * (d - 0.5f));
                // N.MOD : un bruit passe-bas (30 Hz) par oscillateur, jusqu'a 2 demi-tons.
                const float noiseCoef = 1.0f - std::exp(-twoPi * 30.0f * count / rate);
                const float noiseDepth = 2.0f * c[nmod] * c[nmod] * 5.5f; // 5,5 : rend au bruit filtre son amplitude
                std::array<float, swarm> step;
                float top = hz;
                for (int k = 0; k < pairs; ++k)
                {
                    const auto pk = static_cast<std::size_t>(k);
                    // ANIM : le LFO de la paire l'ecarte et la resserre.
                    float& a = animPhase_[pk];
                    a += animHz[pk] * count / rate;
                    a -= std::floor(a);
                    const float base = wide * spread[pk];
                    const float gap = base + c[anim] * (0.5f * base + 0.08f * tight) * std::sin(twoPi * a);
                    for (int side = 0; side < 2; ++side)
                    {
                        const auto i = static_cast<std::size_t>(2 * k + side);
                        drift_[i] += (2.0f * random() - 1.0f - drift_[i]) * noiseCoef;
                        const float semis = (side == 0 ? gap : -gap) + noiseDepth * drift_[i];
                        const float f = hz * std::exp2(semis / 12.0f);
                        top = std::max(top, f);
                        step[i] = f / rate;
                    }
                }

                // Formes : sinus 0, triangle 40, scie 80, carre 120 sur 127, fondus entre eux.
                const Shape swarmShape = shapeOf(c[swrm]);
                const Shape mainShape = shapeOf(c[mainWave]);
                const int swarmLevel = Wavetable::levelFor(static_cast<double>(top), static_cast<double>(rate));
                const int mainLevel = Wavetable::levelFor(static_cast<double>(mainHz), static_cast<double>(rate));

                // MIX : niveau de l'essaim, 0 = principal seul ; glisse sur la tranche.
                const float target = c[mix] * swarmGain;
                if (mix_ < 0.0f)
                    mix_ = target;
                const float mixStep = (target - mix_) / count;
                for (int s = 0; s < n; ++s)
                {
                    float sum = 0.0f;
                    for (std::size_t i = 0; i < swarm; ++i)
                    {
                        sum += read(swarmShape, swarmLevel, phase_[i]);
                        phase_[i] += step[i];
                        if (phase_[i] >= 1.0f)
                            phase_[i] -= 1.0f;
                    }
                    mix_ += mixStep;
                    out[s] = mainGain * read(mainShape, mainLevel, mainPhase_) + mix_ * sum;
                    aux[s] = out[s];
                    mainPhase_ += mainStep;
                    if (mainPhase_ >= 1.0f)
                        mainPhase_ -= 1.0f;
                }
            }

            static std::unique_ptr<SourceModel> make() { return std::make_unique<SwarmerModel>(); }

        private:
            struct Shape
            {
                int first;   // rang de la premiere des deux ondes fondues, de 0 a 2
                float blend; // part de la suivante, de 0 a 1
            };

            // Case de 0 a 1, affichee de 0 a 127 : un pas de 40 par onde, le carre tenu de 120 a 127.
            static Shape shapeOf(float value)
            {
                const float at = std::min(value * 127.0f, 120.0f) / 40.0f;
                const int first = std::min(static_cast<int>(at), 2);
                return {first, at - static_cast<float>(first)};
            }

            float read(const Shape& shape, int level, float phase) const
            {
                const auto i = static_cast<std::size_t>(shape.first);
                const float a = waves_[i]->read(level, 0.0f, phase);
                if (shape.blend <= 0.0f)
                    return a;
                return a + (waves_[i + 1]->read(level, 0.0f, phase) - a) * shape.blend;
            }

            // Tirage de 0 a 1, propre a l'instance : les rendus se rejouent a l'identique.
            float random()
            {
                seed_ = seed_ * 1664525u + 1013904223u;
                return static_cast<float>(seed_ >> 8) / 16777216.0f;
            }

            std::array<const Wavetable*, 4> waves_;
            std::array<float, swarm> phase_{};
            std::array<float, swarm> drift_{};
            std::array<float, pairs> animPhase_{};
            float mainPhase_ = 0.0f;
            float mix_ = -1.0f;
            std::uint32_t seed_ = 0x51a7e5u;
        };
    }

    SourceEntry swarmerEntry()
    {
        constexpr float d = 1.0f / 127.0f;
        BlockInfo info{"SWARMER", {}, {
            {"swrm", "SWRM", "Swarm Waveform", 0.0f, 127.0f, 80.0f * d, 0, 1, 1},
            {"det", "DET", "Swarm Detune", 0.0f, 127.0f, 64.0f * d, 0, 1, 2},
            {"mix", "MIX", "Swarm Mix", 0.0f, 127.0f, 100.0f * d, 0, 1, 3},
            {"moct", "M.OCT", "Main Octave", 0.0f, -2.0f, 0.0f, 3, 1, 4},
            {"main", "MAIN", "Main Waveform", 0.0f, 127.0f, 80.0f * d, 0, 1, 5},
            {"anim", "ANIM", "Swarm Animation", 0.0f, 127.0f, 0.0f, 0, 1, 6},
            {"nmod", "N.MOD", "Noise Modulation", 0.0f, 127.0f, 0.0f, 0, 1, 7},
        }};
        return {std::move(info), &SwarmerModel::make};
    }
}

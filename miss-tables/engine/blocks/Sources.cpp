// Table des sources (SPEC.md, slice 6.F.1) et modeles repris du module Plaits
// (Mutable Instruments, licence MIT, third_party/mutable), tels quels. Seul
// fichier du moteur a inclure le code de Plaits.

#include "engine/Source.h"

#include "plaits/dsp/engine/bass_drum_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/hi_hat_engine.h"
#include "plaits/dsp/engine/noise_engine.h"
#include "plaits/dsp/engine/particle_engine.h"
#include "plaits/dsp/engine/snare_drum_engine.h"
#include "plaits/dsp/engine/speech_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"

#include <cmath>
#include <cstdint>

namespace misstables
{
    namespace
    {
        // Un moteur de Plaits derriere l'interface des sources. outGain et
        // auxGain : gains de sortie du module (plaits/dsp/voice.cc) ; negatif :
        // le module y met un limiteur, ici un ecreteur doux.
        template <class Engine, int outMilli, int auxMilli>
        class PlaitsModel final : public SourceModel
        {
        public:
            static constexpr std::size_t arena = 16384; // memoire de travail d'un moteur, comme dans le module

            PlaitsModel() : memory_(arena)
            {
                stmlib::BufferAllocator allocator(memory_.data(), arena);
                engine_.Init(&allocator);
            }

            void reset() override { engine_.Reset(); }

            void render(const Frame& frame, float* out, float* aux, int n) override
            {
                plaits::EngineParameters p;
                p.note = frame.note;
                p.harmonics = frame.harmonics;
                p.timbre = frame.timbre;
                p.morph = frame.morph;
                p.accent = frame.accent;
                p.trigger = frame.strike ? plaits::TRIGGER_RISING_EDGE : plaits::TRIGGER_HIGH;
                bool enveloped = false;
                engine_.Render(p, out, aux, static_cast<std::size_t>(n), &enveloped);
                const float outGain = static_cast<float>(outMilli) / 1000.0f;
                const float auxGain = static_cast<float>(auxMilli) / 1000.0f;
                for (int i = 0; i < n; ++i)
                {
                    out[i] = shaped(out[i], outGain);
                    aux[i] = shaped(aux[i], auxGain);
                }
            }

            static std::unique_ptr<SourceModel> make() { return std::make_unique<PlaitsModel>(); }

        private:
            static float shaped(float x, float gain) { return gain < 0.0f ? std::tanh(-gain * x) : gain * x; }

            Engine engine_;
            std::vector<std::uint8_t> memory_;
        };

        // Une classe par modele ; gains en milliemes (800 = 0,8).
        using KickModel = PlaitsModel<plaits::BassDrumEngine, 800, 800>;
        using SnareModel = PlaitsModel<plaits::SnareDrumEngine, 800, 800>;
        using HatModel = PlaitsModel<plaits::HiHatEngine, 800, 800>;
        using GrainModel = PlaitsModel<plaits::GrainEngine, 700, 600>;
        using SwarmModel = PlaitsModel<plaits::SwarmEngine, -3000, 1000>;
        using SpeechModel = PlaitsModel<plaits::SpeechEngine, -700, 800>;
        using NoiseModel = PlaitsModel<plaits::NoiseEngine, -1000, -1000>;
        using ParticleModel = PlaitsModel<plaits::ParticleEngine, -2000, 1000>;
    }

    // Libelles : harmonics, timbre, morph, aux (d'apres le manuel de Plaits).
    const std::vector<SourceEntry>& sourceTable()
    {
        static const std::vector<SourceEntry> table{
            {{"KICK", {"ATTACK", "TONE", "DECAY", "VARIANT"}}, &KickModel::make},
            {{"SNARE", {"NOISE", "MODES", "DECAY", "VARIANT"}}, &SnareModel::make},
            {{"HAT", {"NOISE", "HPF", "DECAY", "VARIANT"}}, &HatModel::make},
            {{"GRAIN", {"RATIO", "FORMANT", "WIDTH", "FILTERED"}}, &GrainModel::make},
            {{"SWARM", {"SPREAD", "DENSITY", "LENGTH", "SINES"}}, &SwarmModel::make},
            {{"SPEECH", {"VOICE", "SPECIES", "PHONEME", "RAW"}}, &SpeechModel::make},
            {{"NOISE", {"FILTER", "CLOCK", "RES", "2 BANDS"}}, &NoiseModel::make},
            {{"PARTICLE", {"SPREAD", "DENSITY", "FILTER", "RAW"}}, &ParticleModel::make},
        };
        return table;
    }
}

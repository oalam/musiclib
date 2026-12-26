// Table des sources (SPEC.md, slice 6.F.1) et modeles repris du module Plaits
// (Mutable Instruments, licence MIT, third_party/mutable), tels quels. Seul
// fichier du moteur a inclure le code de Plaits.

#include "engine/Source.h"

#include "plaits/dsp/engine/additive_engine.h"
#include "plaits/dsp/engine/bass_drum_engine.h"
#include "plaits/dsp/engine/chord_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/hi_hat_engine.h"
#include "plaits/dsp/engine/modal_engine.h"
#include "plaits/dsp/engine/noise_engine.h"
#include "plaits/dsp/engine/particle_engine.h"
#include "plaits/dsp/engine/snare_drum_engine.h"
#include "plaits/dsp/engine/speech_engine.h"
#include "plaits/dsp/engine/string_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"
#include "plaits/dsp/engine2/chiptune_engine.h"
#include "plaits/dsp/engine2/six_op_engine.h"
#include "plaits/dsp/engine2/string_machine_engine.h"
#include "plaits/resources.h"

#include <array>
#include <cmath>
#include <cstdint>

namespace misstables
{
    namespace
    {
        // Un moteur de Plaits derriere l'interface des sources. outGain et
        // auxGain : gains de sortie du module (plaits/dsp/voice.cc) ; negatif :
        // le module y met un limiteur, ici un ecreteur doux.
        // held : le modele ne recoit pas de frappe, il tient son accord
        // (prise TRIG du module debranchee).
        // bank : banque de 32 patchs DX7 du module, pour le moteur FM a
        // 6 operateurs ; -1 pour les autres. Ce moteur calcule ses deux voix
        // une tranche sur deux et veut des tranches de taille fixe : il est
        // rendu par tranches entieres, lues ensuite au fil de la demande.
        template <class Engine, int outMilli, int auxMilli, bool held = false, int bank = -1>
        class PlaitsModel final : public SourceModel
        {
        public:
            static constexpr std::size_t arena = 16384; // memoire de travail d'un moteur, comme dans le module
            static constexpr int chunk = Sources::chunk;

            PlaitsModel() : memory_(arena)
            {
                stmlib::BufferAllocator allocator(memory_.data(), arena);
                engine_.Init(&allocator);
                if constexpr (bank >= 0)
                    engine_.LoadUserData(plaits::fm_patches_table[bank]);
            }

            void reset() override
            {
                engine_.Reset();
                at_ = chunk;
                strike_ = false;
            }

            void render(const Frame& frame, float* out, float* aux, int n) override
            {
                if constexpr (bank >= 0)
                {
                    strike_ = strike_ || frame.strike;
                    for (int i = 0; i < n; ++i)
                    {
                        if (at_ == chunk)
                        {
                            Frame whole = frame;
                            whole.strike = strike_;
                            strike_ = false;
                            renderEngine(whole, out_.data(), aux_.data(), chunk);
                            at_ = 0;
                        }
                        out[i] = out_[static_cast<std::size_t>(at_)];
                        aux[i] = aux_[static_cast<std::size_t>(at_)];
                        ++at_;
                    }
                }
                else
                    renderEngine(frame, out, aux, n);
            }

            static std::unique_ptr<SourceModel> make() { return std::make_unique<PlaitsModel>(); }

        private:
            void renderEngine(const Frame& frame, float* out, float* aux, int n)
            {
                plaits::EngineParameters p;
                p.note = frame.note;
                p.harmonics = frame.harmonics;
                p.timbre = frame.timbre;
                p.morph = frame.morph;
                p.accent = frame.accent;
                if constexpr (held)
                    p.trigger = plaits::TRIGGER_UNPATCHED;
                else if constexpr (bank >= 0) // la porte reste ouverte des la frappe
                    p.trigger = frame.strike ? static_cast<plaits::TriggerState>(plaits::TRIGGER_RISING_EDGE | plaits::TRIGGER_HIGH) : plaits::TRIGGER_HIGH;
                else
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

            static float shaped(float x, float gain) { return gain < 0.0f ? std::tanh(-gain * x) : gain * x; }

            Engine engine_;
            std::vector<std::uint8_t> memory_;
            std::array<float, chunk> out_{};
            std::array<float, chunk> aux_{};
            int at_ = chunk;
            bool strike_ = false;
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
        // Slice 6.G.
        using ChordModel = PlaitsModel<plaits::ChordEngine, 800, 800>;
        using AdditiveModel = PlaitsModel<plaits::AdditiveEngine, 800, 800>;
        using StringModel = PlaitsModel<plaits::StringEngine, -1000, 800>;
        using ModalModel = PlaitsModel<plaits::ModalEngine, -1000, 800>;
        using Fm6AModel = PlaitsModel<plaits::SixOpEngine, 1000, 1000, false, 0>;
        using Fm6BModel = PlaitsModel<plaits::SixOpEngine, 1000, 1000, false, 1>;
        using Fm6CModel = PlaitsModel<plaits::SixOpEngine, 1000, 1000, false, 2>;
        using ChiptuneModel = PlaitsModel<plaits::ChiptuneEngine, 500, 500, true>;
        using StringMachineModel = PlaitsModel<plaits::StringMachineEngine, 800, 800>;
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
            {{"CHORD", {"CHORD", "INVERSION", "WAVE", "ROOT"}}, &ChordModel::make},
            {{"ADDITIVE", {"BUMPS", "HARMONIC", "SHAPE", "ORGAN"}}, &AdditiveModel::make},
            {{"STRING", {"MATERIAL", "BRIGHT", "DECAY", "EXCITER"}}, &StringModel::make},
            {{"MODAL", {"MATERIAL", "BRIGHT", "DECAY", "EXCITER"}}, &ModalModel::make},
            {{"FM6 A", {"PATCH", "BRIGHT", "ENV", ""}}, &Fm6AModel::make},
            {{"FM6 B", {"PATCH", "BRIGHT", "ENV", ""}}, &Fm6BModel::make},
            {{"FM6 C", {"PATCH", "BRIGHT", "ENV", ""}}, &Fm6CModel::make},
            {{"CHIPTUNE", {"CHORD", "INVERSION", "SHAPE", "BASS"}}, &ChiptuneModel::make},
            {{"STRING MACHINE", {"CHORD", "CHORUS", "REGISTER", "RIGHT"}}, &StringMachineModel::make},
            // Machines (slice 13) : pages propres, cases declarees.
            swarmerEntry(),
            fmDrumEntry(),
        };
        return table;
    }
}

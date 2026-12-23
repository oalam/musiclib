#include "engine/Plaits.h"

#include "engine/Params.h"

#include "plaits/dsp/engine/bass_drum_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/hi_hat_engine.h"
#include "plaits/dsp/engine/noise_engine.h"
#include "plaits/dsp/engine/particle_engine.h"
#include "plaits/dsp/engine/snare_drum_engine.h"
#include "plaits/dsp/engine/speech_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace misstables
{
    namespace
    {
        constexpr int engineCount = src::modelCount - 1; // sans OFF
        constexpr std::size_t arena = 16384;             // memoire de travail d'un moteur, comme dans le module

        // Gains de sortie du module (plaits/dsp/voice.cc) ; negatif : le
        // module y met un limiteur, ici un ecreteur doux.
        struct Gain { float out; float aux; };
        constexpr std::array<Gain, engineCount> gains{{{0.8f, 0.8f},   // KICK
                                                       {0.8f, 0.8f},   // SNARE
                                                       {0.8f, 0.8f},   // HAT
                                                       {0.7f, 0.6f},   // GRAIN
                                                       {-3.0f, 1.0f},  // SWARM
                                                       {-0.7f, 0.8f},  // SPEECH
                                                       {-1.0f, -1.0f}, // NOISE
                                                       {-2.0f, 1.0f}}}; // PARTICLE

        inline float shaped(float x, float gain)
        {
            return gain < 0.0f ? std::tanh(-gain * x) : gain * x;
        }
    }

    struct PlaitsBank::Impl
    {
        struct Unit
        {
            plaits::BassDrumEngine kick;
            plaits::SnareDrumEngine snare;
            plaits::HiHatEngine hat;
            plaits::GrainEngine grain;
            plaits::SwarmEngine swarm;
            plaits::SpeechEngine speech;
            plaits::NoiseEngine noise;
            plaits::ParticleEngine particle;
            std::array<plaits::Engine*, engineCount> engines{};
            std::vector<std::uint8_t> memory;
            int model = src::off;
            float last = 0.0f;  // dernier echantillon rendu, pour le retour a la cadence du moteur
            float level = 0.0f; // niveau a la fin du bloc precedent
            bool wasActive = false;

            Unit() : memory(arena * engineCount)
            {
                engines = {&kick, &snare, &hat, &grain, &swarm, &speech, &noise, &particle};
                for (std::size_t e = 0; e < engines.size(); ++e)
                {
                    stmlib::BufferAllocator allocator(memory.data() + e * arena, arena);
                    engines[e]->Init(&allocator);
                }
            }
        };

        std::vector<Unit> units{static_cast<std::size_t>(numVoices)};
        std::array<float, blockSize> out{};
        std::array<float, blockSize> aux{};
    };

    PlaitsBank::PlaitsBank() : impl_(std::make_unique<Impl>()) {}
    PlaitsBank::~PlaitsBank() = default;

    void PlaitsBank::process(std::array<VoiceBus, numVoices>& buses, int n, int factor)
    {
        Impl& impl = *impl_;
        factor = std::max(1, factor);
        const int frames = std::min(n / factor, blockSize);
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            VoiceBus& bus = buses[v];
            Impl::Unit& u = impl.units[v];
            const int model = bus.active ? std::clamp(bus.source.model, 0, static_cast<int>(src::modelCount) - 1) : src::off;
            if (model == src::off || frames == 0)
            {
                u.wasActive = false;
                u.model = src::off;
                continue;
            }
            plaits::Engine& engine = *u.engines[static_cast<std::size_t>(model - 1)];
            const bool start = bus.fresh || !u.wasActive || model != u.model;
            if (model != u.model)
                engine.Reset();
            if (start)
            {
                u.level = bus.source.level;
                u.last = 0.0f;
            }
            u.model = model;
            u.wasActive = true;

            plaits::EngineParameters p;
            p.note = std::clamp(bus.source.note, 0.0f, 127.0f);
            p.harmonics = std::clamp(bus.source.harmonics, 0.0f, 1.0f);
            p.timbre = std::clamp(bus.source.timbre, 0.0f, 1.0f);
            p.morph = std::clamp(bus.source.morph, 0.0f, 1.0f);
            p.accent = std::clamp(bus.source.accent, 0.0f, 1.0f);
            for (int at = 0; at < frames; at += chunk)
            {
                // La note frappe le moteur a sa premiere tranche, puis le tient.
                p.trigger = start && at == 0 ? plaits::TRIGGER_RISING_EDGE : plaits::TRIGGER_HIGH;
                bool enveloped = false;
                engine.Render(p, impl.out.data() + at, impl.aux.data() + at, static_cast<std::size_t>(std::min(chunk, frames - at)),
                              &enveloped);
            }

            // Melange des deux sorties du moteur, gain du module, puis retour
            // a la cadence du moteur par interpolation lineaire.
            const Gain gain = gains[static_cast<std::size_t>(model - 1)];
            const float blend = std::clamp(bus.source.aux, 0.0f, 1.0f);
            const float levelStep = (bus.source.level - u.level) / static_cast<float>(frames * factor);
            const float inv = 1.0f / static_cast<float>(factor);
            int s = 0;
            for (int i = 0; i < frames; ++i)
            {
                const auto k = static_cast<std::size_t>(i);
                float now = shaped(impl.out[k], gain.out) * (1.0f - blend) + shaped(impl.aux[k], gain.aux) * blend;
                if (!std::isfinite(now))
                    now = 0.0f;
                for (int f = 1; f <= factor; ++f, ++s)
                {
                    const float x = (u.last + (now - u.last) * static_cast<float>(f) * inv) * u.level * 0.7071f; // au centre
                    bus.left[0][static_cast<std::size_t>(s)] += x;
                    bus.right[0][static_cast<std::size_t>(s)] += x;
                    u.level += levelStep;
                }
                u.last = now;
            }
        }
    }
}

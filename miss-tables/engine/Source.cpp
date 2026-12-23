#include "engine/Source.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace misstables
{
    struct Sources::Impl
    {
        struct Unit
        {
            std::vector<std::unique_ptr<SourceModel>> models; // un par classe de la table
            int model = 0;      // 0 : OFF
            float last = 0.0f;  // dernier echantillon rendu, pour le retour a la cadence du moteur
            float level = 0.0f; // niveau a la fin du bloc precedent
            bool wasActive = false;

            Unit()
            {
                for (const SourceEntry& entry : sourceTable())
                    models.push_back(entry.make());
            }
        };

        std::vector<Unit> units{static_cast<std::size_t>(numVoices)};
        std::array<float, blockSize> out{};
        std::array<float, blockSize> aux{};
    };

    Sources::Sources() : impl_(std::make_unique<Impl>()) {}
    Sources::~Sources() = default;

    void Sources::process(std::array<VoiceBus, numVoices>& buses, int n, int factor)
    {
        Impl& impl = *impl_;
        factor = std::max(1, factor);
        const int frames = std::min(n / factor, blockSize);
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            VoiceBus& bus = buses[v];
            Impl::Unit& u = impl.units[v];
            const int model = bus.active ? std::clamp(bus.source.model, 0, static_cast<int>(u.models.size())) : 0;
            if (model == 0 || frames == 0)
            {
                u.wasActive = false;
                u.model = 0;
                continue;
            }
            SourceModel& engine = *u.models[static_cast<std::size_t>(model - 1)];
            const bool start = bus.fresh || !u.wasActive || model != u.model;
            if (model != u.model)
                engine.reset();
            if (start)
            {
                u.level = bus.source.level;
                u.last = 0.0f;
            }
            u.model = model;
            u.wasActive = true;

            SourceModel::Frame p{};
            p.note = std::clamp(bus.source.note, 0.0f, 127.0f);
            p.harmonics = std::clamp(bus.source.harmonics, 0.0f, 1.0f);
            p.timbre = std::clamp(bus.source.timbre, 0.0f, 1.0f);
            p.morph = std::clamp(bus.source.morph, 0.0f, 1.0f);
            p.accent = std::clamp(bus.source.accent, 0.0f, 1.0f);
            for (int at = 0; at < frames; at += chunk)
            {
                // La note frappe le modele a sa premiere tranche, puis le tient.
                p.strike = start && at == 0;
                engine.render(p, impl.out.data() + at, impl.aux.data() + at, std::min(chunk, frames - at));
            }

            // Melange des deux sorties du modele, puis retour a la cadence du
            // moteur par interpolation lineaire.
            const float blend = std::clamp(bus.source.aux, 0.0f, 1.0f);
            const float levelStep = (bus.source.level - u.level) / static_cast<float>(frames * factor);
            const float inv = 1.0f / static_cast<float>(factor);
            int s = 0;
            for (int i = 0; i < frames; ++i)
            {
                const auto k = static_cast<std::size_t>(i);
                float now = impl.out[k] * (1.0f - blend) + impl.aux[k] * blend;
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

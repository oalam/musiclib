#include "engine/Resonator.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    struct Resonators::Impl
    {
        struct Unit
        {
            std::vector<std::unique_ptr<ResonatorModel>> models; // un par classe de la table
            int type = 0; // type qui sonne ; 0 : aucun
            VoiceBus::Resonance setting;
            float mix = 0.0f; // melange a la fin du bloc precedent
            bool ringing = false;
        };

        std::array<Unit, numVoices> units;
        std::array<float, VoiceBus::size> in{};
        std::array<float, VoiceBus::size> odd{};
        std::array<float, VoiceBus::size> even{};

        Impl()
        {
            for (auto& u : units)
                for (const ResonatorEntry& entry : resonatorTable())
                    u.models.push_back(entry.make());
        }
    };

    Resonators::Resonators() : impl_(std::make_unique<Impl>()) {}
    Resonators::~Resonators() = default;

    void Resonators::clear()
    {
        for (auto& u : impl_->units)
        {
            for (auto& model : u.models)
                model->reset();
            u.type = 0;
            u.ringing = false;
        }
    }

    int Resonators::ringing() const
    {
        return static_cast<int>(std::count_if(impl_->units.begin(), impl_->units.end(), [](const Impl::Unit& u) { return u.ringing; }));
    }

    void Resonators::process(const std::array<VoiceBus, numVoices>& buses, int type, double rate, int n, float* left, float* right)
    {
        Impl& impl = *impl_;
        n = std::clamp(n, 0, VoiceBus::size);
        type = std::clamp(type, 0, static_cast<int>(resonatorTable().size()));
        if (type == 0)
        {
            if (ringing() > 0)
                clear();
            return;
        }
        if (n == 0)
            return;
        const auto count = static_cast<std::size_t>(n);
        const float inv = 1.0f / static_cast<float>(n);
        const int factor = std::clamp(static_cast<int>(std::lround(rate / sampleRate)), 1, maxOversampling);
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            const VoiceBus& bus = buses[v];
            Impl::Unit& u = impl.units[v];
            if (!bus.active && !u.ringing)
                continue;
            ResonatorModel& model = *u.models[static_cast<std::size_t>(type - 1)];
            if (type != u.type) // autre type : il part du silence
            {
                model.reset();
                u.type = type;
                u.ringing = false;
                if (!bus.active)
                    continue;
            }
            if (bus.active)
            {
                if (!u.ringing) // reprise : le melange est pose d'un coup
                    u.mix = bus.resonance.mix;
                u.setting = bus.resonance;
                for (std::size_t s = 0; s < count; ++s)
                    impl.in[s] = 0.5f * (bus.outLeft[s] + bus.outRight[s]);
            }
            else
                std::fill_n(impl.in.begin(), count, 0.0f);

            const double hz = 440.0 * std::pow(2.0, static_cast<double>(u.setting.pitch) / 12.0);
            model.process({hz / rate, factor, u.setting.structure, u.setting.brightness, u.setting.damping, u.setting.position},
                          impl.in.data(), impl.odd.data(), impl.even.data(), n);

            const float mixStep = (u.setting.mix - u.mix) * inv;
            float peak = 0.0f;
            for (std::size_t s = 0; s < count; ++s)
            {
                const float rawLeft = impl.odd[s] * wetGain;
                const float rawRight = impl.even[s] * wetGain;
                // La crete d'avant l'ecretage : le garde-fou doit voir l'infini.
                peak = std::max({peak, std::abs(rawLeft), std::abs(rawRight)});
                const float wetLeft = softClip(rawLeft);
                const float wetRight = softClip(rawRight);
                const float dry = 1.0f - u.mix;
                left[s] += (bus.active ? bus.outLeft[s] * dry : 0.0f) + wetLeft * u.mix;
                right[s] += (bus.active ? bus.outRight[s] * dry : 0.0f) + wetRight * u.mix;
                u.mix += mixStep;
            }
            u.ringing = bus.active || (peak > silence && std::isfinite(peak));
            if (!std::isfinite(peak)) // garde-fou : un etat parti a l'infini repart de zero
                model.reset();
        }
    }
}

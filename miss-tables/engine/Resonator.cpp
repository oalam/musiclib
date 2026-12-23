#include "engine/Resonator.h"

#include "engine/Params.h"

#include "rings/dsp/resonator.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    struct Resonators::Impl
    {
        struct Unit
        {
            rings::Resonator resonator;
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
                u.resonator.Init();
        }
    };

    Resonators::Resonators() : impl_(std::make_unique<Impl>()) {}
    Resonators::~Resonators() = default;

    void Resonators::clear()
    {
        for (auto& u : impl_->units)
        {
            u.resonator.Init();
            u.ringing = false;
        }
    }

    int Resonators::ringing() const
    {
        return static_cast<int>(std::count_if(impl_->units.begin(), impl_->units.end(), [](const Impl::Unit& u) { return u.ringing; }));
    }

    void Resonators::process(const std::array<VoiceBus, numVoices>& buses, bool on, double rate, int n, float* left, float* right)
    {
        Impl& impl = *impl_;
        n = std::clamp(n, 0, VoiceBus::size);
        if (!on)
        {
            if (ringing() > 0)
                clear();
            return;
        }
        if (n == 0)
            return;
        const auto count = static_cast<std::size_t>(n);
        const float inv = 1.0f / static_cast<float>(n);
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            const VoiceBus& bus = buses[v];
            Impl::Unit& u = impl.units[v];
            if (!bus.active && !u.ringing)
                continue;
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
            u.resonator.set_frequency(static_cast<float>(std::clamp(hz / rate, 1.0e-4, 0.25)));
            u.resonator.set_structure(std::clamp(u.setting.structure, 0.0f, 0.9995f));
            u.resonator.set_brightness(std::clamp(u.setting.brightness, 0.0f, 1.0f));
            u.resonator.set_damping(std::clamp(u.setting.damping, 0.0f, 0.9995f));
            u.resonator.set_position(std::clamp(u.setting.position, 0.0f, 0.9995f));
            u.resonator.Process(impl.in.data(), impl.odd.data(), impl.even.data(), count);

            // Modes impairs a gauche, pairs a droite, comme la sortie stereo de Rings.
            const float mixStep = (u.setting.mix - u.mix) * inv;
            float peak = 0.0f;
            for (std::size_t s = 0; s < count; ++s)
            {
                const float wetLeft = impl.odd[s] * wetGain;
                const float wetRight = impl.even[s] * wetGain;
                peak = std::max({peak, std::abs(wetLeft), std::abs(wetRight)});
                const float dry = 1.0f - u.mix;
                left[s] += (bus.active ? bus.outLeft[s] * dry : 0.0f) + wetLeft * u.mix;
                right[s] += (bus.active ? bus.outRight[s] * dry : 0.0f) + wetRight * u.mix;
                u.mix += mixStep;
            }
            u.ringing = bus.active || (peak > silence && std::isfinite(peak));
            if (!std::isfinite(peak)) // garde-fou : un etat parti a l'infini repart de zero
                u.resonator.Init();
        }
    }
}

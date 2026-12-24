#include "engine/Effects.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    namespace
    {
        constexpr float snap = 1.0e-4f;

        // Cran d'une valeur de 0 a 1 dans une liste de n crans egaux.
        int notch(float value, int n)
        {
            return std::clamp(static_cast<int>(value * static_cast<float>(n)), 0, n - 1);
        }
    }

    void PartFx::prepare(double rate)
    {
        *this = PartFx();
        smoothing_ = 1.0f - static_cast<float>(std::exp(-static_cast<double>(controlInterval) / (smoothingSeconds * rate)));
        filter_.prepare(rate);
        kill_.prepare(rate);
        lofi_.prepare(rate);
        comb_.prepare(rate);
        chorus_.prepare(rate);
        noise_.prepare(rate);
        const auto& table = effectTable();
        for (int t = 1; t < efx::typeCount; ++t)
            targets_[static_cast<std::size_t>(t)] = values_[static_cast<std::size_t>(t)] = table[static_cast<std::size_t>(t - 1)].neutral;
    }

    void PartFx::update(const std::array<float, param::count>& params)
    {
        // Cible de chaque parametre : la valeur de la premiere case qui le
        // tient, son neutre s'il n'est dans aucune. Un second sans son
        // principal regle un effet hors circuit : sans effet.
        const auto& table = effectTable();
        std::array<bool, efx::typeCount> seen{};
        for (int t = 1; t < efx::typeCount; ++t)
            targets_[static_cast<std::size_t>(t)] = table[static_cast<std::size_t>(t - 1)].neutral;
        for (int c = 0; c < efx::cases; ++c)
        {
            const int type = std::clamp(static_cast<int>(params[static_cast<std::size_t>(param::ofFx(c, efx::type))]), 0, efx::typeCount - 1);
            order_[static_cast<std::size_t>(c)] = efx::off;
            if (type == efx::off || seen[static_cast<std::size_t>(type)])
                continue;
            seen[static_cast<std::size_t>(type)] = true;
            const auto& entry = table[static_cast<std::size_t>(type - 1)];
            const float v = params[static_cast<std::size_t>(param::ofFx(c, efx::value))];
            targets_[static_cast<std::size_t>(type)] = std::clamp(v, entry.bipolar ? -1.0f : 0.0f, 1.0f);
            if (entry.principal == efx::off)
                order_[static_cast<std::size_t>(c)] = type;
        }
        for (std::size_t i = 0; i < values_.size(); ++i)
        {
            values_[i] += smoothing_ * (targets_[i] - values_[i]);
            if (std::abs(targets_[i] - values_[i]) < snap)
                values_[i] = targets_[i];
        }

        // Les seconds a crans lisent leur cible, pas la valeur lissee : un
        // cran ne glisse pas.
        filter_.update(values_[efx::filt], static_cast<double>(params[param::fxFiltRes]));
        kill_.update(values_[efx::kill]);
        lofi_.update(values_[efx::lofi]);
        comb_.update(values_[efx::comb], notch(targets_[efx::comb2], fx::comb::notes));
        chorus_.update(values_[efx::chor], values_[efx::chor2]);
        noise_.setLevel(params[param::fxNoiseLevel]);
        noise_.setQ(static_cast<double>(params[param::fxNoiseRes]));
        noise_.update(values_[efx::noise], notch(targets_[efx::noise2], fx::noise::types), false, 0.0, controlInterval);

        const float gain = values_[efx::gain];
        gainOn_ = gain != 0.0f;
        gain_ = static_cast<float>(std::pow(10.0, gainDb * static_cast<double>(gain) / 20.0));
    }

    void PartFx::process(float* left, float* right, int frames, const std::array<float, param::count>& params,
                         float* delaySend, float* reverbSend)
    {
        for (int i = 0; i < frames; ++i)
        {
            if (--countdown_ <= 0)
            {
                countdown_ = controlInterval;
                update(params);
            }
            float& l = left[i];
            float& r = right[i];
            for (const int insert : order_)
            {
                switch (insert)
                {
                    case efx::filt: filter_.process(l, r); break;
                    case efx::kill: kill_.process(l, r); break;
                    case efx::lofi: lofi_.process(l, r); break;
                    case efx::comb: comb_.process(l, r); break;
                    case efx::chor: chorus_.process(l, r); break;
                    case efx::noise: noise_.process(l, r); break;
                    default: break; // GAIN, DLY, REV : apres les inserts, quelle que soit leur case
                }
            }
            if (gainOn_)
            {
                l *= gain_;
                r *= gain_;
            }
            if (delaySend != nullptr)
                delaySend[i] = values_[efx::dly];
            if (reverbSend != nullptr)
                reverbSend[i] = values_[efx::rev];
        }
    }
}

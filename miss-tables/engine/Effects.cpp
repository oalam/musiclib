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
        gate_.prepare(rate);
        drop_.prepare(rate);
        flanger_.prepare(rate);
        dist_.prepare(rate);
        rate_ = rate;
        const auto& table = effectTable();
        for (int t = 1; t < efx::typeCount; ++t)
            targets_[static_cast<std::size_t>(t)] = values_[static_cast<std::size_t>(t)] = table[static_cast<std::size_t>(t - 1)].neutral;
    }

    void PartFx::update(const std::array<float, param::count>& params, bool timed, double tick, const std::array<float, efx::cases>* shift)
    {
        // Cible de chaque parametre : la valeur de la premiere case qui le
        // tient, son neutre s'il n'est dans aucune. Un second sans son
        // principal regle un effet hors circuit : sans effet.
        const auto& table = effectTable();
        std::array<bool, efx::typeCount> seen{};
        std::array<int, efx::cases> held{}; // parametre que la case regle, efx::off si elle est libre ou en double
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
            held[static_cast<std::size_t>(c)] = type;
            const float v = params[static_cast<std::size_t>(param::ofFx(c, efx::value))]
                            + (shift != nullptr ? (*shift)[static_cast<std::size_t>(c)] : 0.0f);
            targets_[static_cast<std::size_t>(type)] = std::clamp(v, entry.bipolar ? -1.0f : 0.0f, 1.0f);
            if (entry.principal == efx::off)
                order_[static_cast<std::size_t>(c)] = type;
        }
        // Case LFO (slice 7.E) : elle deplace la cible de la case placee juste
        // avant elle, de la moitie de sa course de chaque cote a fond, au fil
        // de la position de la clock. Sans cible en case 1, apres une case
        // libre, en double ou tenant LFO2. Le lissage des valeurs passe apres,
        // comme dans miss-track.
        for (int c = 1; c < efx::cases && timed; ++c)
        {
            const int target = held[static_cast<std::size_t>(c - 1)];
            if (held[static_cast<std::size_t>(c)] != efx::lfo || target == efx::off || target == efx::lfo2)
                continue;
            const float depth = targets_[efx::lfo];
            if (depth == 0.0f)
                break;
            const auto& entry = table[static_cast<std::size_t>(target - 1)];
            const float low = entry.bipolar ? -1.0f : 0.0f;
            const int period = fx::lfo::ticks[static_cast<std::size_t>(notch(targets_[efx::lfo2], fx::lfo::rates))];
            const int wave = std::clamp(static_cast<int>(params[param::fxLfoWave]), 0, fx::lfo::waves - 1);
            float& aimed = targets_[static_cast<std::size_t>(target)];
            aimed = std::clamp(aimed + depth * fx::lfo::reach * (1.0f - low) * fx::lfo::shape(wave, tick, period), low, 1.0f);
            break;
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

        // Cales sur la clock : sans tempo, hors circuit. Le balayage de FLNG
        // part de la position 0 (le Start).
        gate_.update(timed, values_[efx::gate], fx::gate::ticks[static_cast<std::size_t>(notch(targets_[efx::gate2], fx::gate::divisions))]);
        drop_.update(timed, values_[efx::drop]);
        flanger_.setFeedback(params[param::fxFlngFeedback]);
        flanger_.update(timed, values_[efx::flng], fx::flanger::ticks[static_cast<std::size_t>(notch(targets_[efx::flng2], fx::flanger::rates))]);

        // DIST : le filtre n'est en circuit qu'avec la saturation. Il repart
        // d'un etat vide quand il entre dans le circuit ou change de forme.
        const bool distWasIdle = !dist_.on() && dist_.presence() <= 0.0f;
        // La compensation de niveau est recalculee a chaque reglage (64 points
        // de la forme) : on ne regle que ce qui a change.
        const std::array<float, 4> distSet{values_[efx::dist], static_cast<float>(notch(targets_[efx::dist2], fx::dist::types)),
                                           params[param::fxDistMix], params[param::fxDistBias]};
        if (distSet != distSet_)
        {
            distSet_ = distSet;
            dist_.update(distSet[0], static_cast<int>(distSet[1]), distSet[2], distSet[3]);
        }
        const int place = std::clamp(static_cast<int>(params[param::fxDistFilter]), 0, efx::distFilterCount - 1);
        const int shape = std::clamp(static_cast<int>(params[param::fxDistShape]), 0, efx::distShapeCount - 1);
        if (distWasIdle || (place != efx::filterOff && (distPlace_ == efx::filterOff || shape != distShape_)))
            for (auto& f : distSvf_)
                f.reset();
        distPlace_ = place;
        distShape_ = shape;
        if (place != efx::filterOff && dist_.on())
        {
            const double cutoff = std::clamp(static_cast<double>(params[param::fxDistFreq]), 20.0, 20000.0);
            const double q = 0.707 * std::pow(4.0, static_cast<double>(params[param::fxDistRes])); // comme FILT
            for (auto& f : distSvf_)
                f.set(cutoff, q, rate_);
        }

        const float gain = values_[efx::gain];
        gainOn_ = gain != 0.0f;
        gain_ = static_cast<float>(std::pow(10.0, gainDb * static_cast<double>(gain) / 20.0));
    }

    // Filtre de DIST, fondu avec la saturation a l'entree et a la sortie du
    // circuit : drive a 0, le son le traverse intact.
    void PartFx::distFilter(float& left, float& right)
    {
        const float presence = dist_.presence();
        if (presence <= 0.0f)
            return;
        const auto run = [this](fx::Svf& f, float x) {
            switch (distShape_)
            {
                case efx::shapeBand: return f.bandPass(x);
                case efx::shapeHigh: return f.highPass(x);
                default: return f.lowPass(x);
            }
        };
        left += presence * (run(distSvf_[0], left) - left);
        right += presence * (run(distSvf_[1], right) - right);
    }

    void PartFx::process(float* left, float* right, int frames, const std::array<float, param::count>& params,
                         float* delaySend, float* reverbSend, double tick, double ticksPerSample,
                         const std::array<float, efx::cases>* shift)
    {
        const bool timed = ticksPerSample > 0.0;
        for (int i = 0; i < frames; ++i)
        {
            const double at = tick + static_cast<double>(i) * ticksPerSample;
            if (--countdown_ <= 0)
            {
                countdown_ = controlInterval;
                update(params, timed, at, shift);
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
                    case efx::gate: gate_.process(l, r, at); break;
                    case efx::drop: drop_.process(l, r, at); break;
                    case efx::flng: flanger_.process(l, r, at); break;
                    case efx::dist:
                        if (distPlace_ == efx::filterPre)
                            distFilter(l, r);
                        dist_.process(l, r);
                        if (distPlace_ == efx::filterPost)
                            distFilter(l, r);
                        break;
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

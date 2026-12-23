#include "engine/Voice.h"

#include "engine/Params.h"

#include <cmath>
#include <numbers>

namespace misstables
{
    void Voice::start(int note, float velocity, const float* params, double rate, std::uint64_t age)
    {
        note_ = note;
        velocity_ = velocity;
        rate_ = rate;
        age_ = age;
        for (int o = 0; o < numOps; ++o)
        {
            auto& op = ops_[static_cast<std::size_t>(o)];
            // RESET : phase a zero a chaque note. FREE : l'oscillateur de la
            // voix repart d'ou il s'etait arrete.
            if (params[param::ofOp(o, op::phase)] < 0.5f)
                op.phase = 0.0;
            op.dcIn = 0.0f;
            op.dcOut = 0.0f;
            op.last = 0.0f;
            op.before = 0.0f;
            op.env.reset();
            op.env.set(params[param::ofOp(o, op::attack)], params[param::ofOp(o, op::decay)],
                       params[param::ofOp(o, op::sustain)], params[param::ofOp(o, op::release)], rate);
            op.env.gate(true);
        }
        amp_.reset();
        amp_.set(params[param::ampAttack], params[param::ampDecay], params[param::ampSustain],
                 params[param::ampRelease], rate);
        amp_.gate(true);
        dcCoef_ = static_cast<float>(1.0 - 2.0 * std::numbers::pi * dcCutoff / rate);
        update(params);
    }

    void Voice::release()
    {
        amp_.gate(false);
        for (auto& op : ops_)
            op.env.gate(false);
    }

    void Voice::kill()
    {
        amp_.reset();
        note_ = -1;
    }

    void Voice::update(const float* params)
    {
        const double base = 440.0 * std::pow(2.0, (static_cast<double>(note_) - 69.0) / 12.0);
        for (int o = 0; o < numOps; ++o)
        {
            auto& op = ops_[static_cast<std::size_t>(o)];
            const double frequency = base * static_cast<double>(params[param::ofOp(o, op::ratio)])
                                     * std::pow(2.0, static_cast<double>(params[param::ofOp(o, op::detune)]) / 1200.0);
            op.step = frequency / rate_;
            op.mip = Wavetable::levelFor(frequency, rate_);
            op.table = &factoryTable(static_cast<int>(params[param::ofOp(o, op::table)]));
            op.level = params[param::ofOp(o, op::level)];
            op.position = params[param::ofOp(o, op::position)];
            const float angle = (params[param::ofOp(o, op::pan)] + 1.0f) * std::numbers::pi_v<float> * 0.25f;
            op.left = std::cos(angle);
            op.right = std::sin(angle);
        }
        gain_ = velocity_ * params[param::ampLevel];
    }

    void Voice::render(float* left, float* right, int n, const MatrixState& from, const MatrixState& to)
    {
        // Cases actives, rangees par type. Le type d'une case est celui de
        // l'arrivee du bloc ; si le depart en a un autre (saut de position plus
        // large que le passage par zero), la profondeur repart de zero.
        struct Cell { int source; int target; float depth; float step; };
        std::array<Cell, numCells> phases;
        std::array<Cell, numCells> rings;
        std::array<Cell, numCells> syncs;
        int phaseCount = 0;
        int ringCount = 0;
        int syncCount = 0;
        const float inv = 1.0f / static_cast<float>(n);
        for (int c = 0; c < numCells; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const CellType type = to.depth[i] != 0.0f ? to.type[i] : from.type[i];
            const float d0 = from.type[i] == type ? from.depth[i] : 0.0f;
            const float d1 = to.type[i] == type ? to.depth[i] : 0.0f;
            if (d0 == 0.0f && d1 == 0.0f)
                continue;
            const int source = c / numOps;
            const int target = c % numOps;
            if (type == CellType::phase)
                phases[static_cast<std::size_t>(phaseCount++)] = {source, target, d0 * maxIndex, (d1 - d0) * maxIndex * inv};
            else if (type == CellType::ring)
                rings[static_cast<std::size_t>(ringCount++)] = {source, target, d0, (d1 - d0) * inv};
            else if (source != target) // le sync d'un operateur sur lui-meme est sans effet
                syncs[static_cast<std::size_t>(syncCount++)] = {source, target, d0, (d1 - d0) * inv};
        }
        std::array<float, numOps> out = from.out;
        std::array<float, numOps> outStep;
        for (std::size_t o = 0; o < numOps; ++o)
            outStep[o] = (to.out[o] - from.out[o]) * inv;

        for (int s = 0; s < n; ++s)
        {
            std::array<float, numOps> pm{};
            for (int c = 0; c < phaseCount; ++c)
            {
                auto& cell = phases[static_cast<std::size_t>(c)];
                const auto& src = ops_[static_cast<std::size_t>(cell.source)];
                // Reinjection : moyenne des deux dernieres sorties, pour qu'elle
                // ne parte pas en bruit a forte profondeur.
                const float signal = cell.source == cell.target ? 0.5f * (src.last + src.before) : src.last;
                pm[static_cast<std::size_t>(cell.target)] += cell.depth * signal;
                cell.depth += cell.step;
            }

            std::array<float, numOps> now;
            // Temps ecoule depuis le retour a zero de la phase, en fraction
            // d'echantillon ; negatif si l'operateur n'a pas boucle.
            std::array<float, numOps> wrapped;
            for (std::size_t o = 0; o < numOps; ++o)
            {
                auto& op = ops_[o];
                float phase = static_cast<float>(op.phase) + pm[o];
                phase -= std::floor(phase);
                if (phase >= 1.0f) // arrondi : 1 - epsilon + epsilon
                    phase = 0.0f;
                now[o] = op.table->read(op.mip, op.position, phase) * op.env.next() * op.level;
                op.phase += op.step;
                wrapped[o] = -1.0f;
                if (op.phase >= 1.0)
                {
                    op.phase -= std::floor(op.phase);
                    wrapped[o] = static_cast<float>(op.phase / op.step);
                }
            }

            // Anneau : fondu du direct vers cible x source. Sur la diagonale,
            // l'operateur est multiplie par lui-meme, au meme echantillon (sa
            // sortie precedente, deja passee par l'anneau, resterait a zero), et
            // la tension continue du carre est retiree par un passe-haut.
            for (int c = 0; c < ringCount; ++c)
            {
                auto& cell = rings[static_cast<std::size_t>(c)];
                auto& tgt = ops_[static_cast<std::size_t>(cell.target)];
                float& v = now[static_cast<std::size_t>(cell.target)];
                if (cell.source == cell.target)
                {
                    const float product = cell.depth * v * v;
                    tgt.dcOut = product - tgt.dcIn + dcCoef_ * tgt.dcOut;
                    tgt.dcIn = product;
                    v = v * (1.0f - cell.depth) + tgt.dcOut;
                }
                else
                    v *= 1.0f - cell.depth + cell.depth * ops_[static_cast<std::size_t>(cell.source)].last;
                cell.depth += cell.step;
            }

            // Sync : la phase de la cible, a l'instant ou la source a boucle,
            // est ramenee vers zero d'une fraction egale a la profondeur (1 :
            // hard sync), puis avance du temps ecoule depuis.
            for (int c = 0; c < syncCount; ++c)
            {
                auto& cell = syncs[static_cast<std::size_t>(c)];
                const float since = wrapped[static_cast<std::size_t>(cell.source)];
                if (since >= 0.0f)
                {
                    auto& tgt = ops_[static_cast<std::size_t>(cell.target)];
                    const double travelled = static_cast<double>(since) * tgt.step;
                    double atWrap = tgt.phase - travelled;
                    if (atWrap < 0.0)
                        atWrap += 1.0;
                    tgt.phase = atWrap * (1.0 - static_cast<double>(cell.depth)) + travelled;
                    tgt.phase -= std::floor(tgt.phase);
                }
                cell.depth += cell.step;
            }

            float l = 0.0f;
            float r = 0.0f;
            for (std::size_t o = 0; o < numOps; ++o)
            {
                auto& op = ops_[o];
                const float heard = now[o] * out[o];
                l += heard * op.left;
                r += heard * op.right;
                out[o] += outStep[o];
                op.before = op.last;
                op.last = now[o];
            }

            const float amp = amp_.next() * gain_;
            left[s] += l * amp;
            right[s] += r * amp;
        }
    }
}

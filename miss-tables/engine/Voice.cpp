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
            // Phase remise a zero a la note ; le reglage « phase libre » viendra
            // avec les apports DUAL-VCO.
            op.phase = 0.0;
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
        // Cases actives. Seule la modulation de phase est calculee dans la
        // slice 1.A : une case sync ou anneau vaut zero.
        struct Cell { int source; int target; float depth; float step; };
        std::array<Cell, numCells> cells;
        int count = 0;
        const float inv = 1.0f / static_cast<float>(n);
        for (int c = 0; c < numCells; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const float d0 = from.type[i] == CellType::phase ? from.depth[i] : 0.0f;
            const float d1 = to.type[i] == CellType::phase ? to.depth[i] : 0.0f;
            if (d0 != 0.0f || d1 != 0.0f)
                cells[static_cast<std::size_t>(count++)] = {c / numOps, c % numOps, d0 * maxIndex, (d1 - d0) * maxIndex * inv};
        }
        std::array<float, numOps> out = from.out;
        std::array<float, numOps> outStep;
        for (std::size_t o = 0; o < numOps; ++o)
            outStep[o] = (to.out[o] - from.out[o]) * inv;

        for (int s = 0; s < n; ++s)
        {
            std::array<float, numOps> pm{};
            for (int c = 0; c < count; ++c)
            {
                auto& cell = cells[static_cast<std::size_t>(c)];
                const auto& src = ops_[static_cast<std::size_t>(cell.source)];
                // Reinjection : moyenne des deux dernieres sorties, pour qu'elle
                // ne parte pas en bruit a forte profondeur.
                const float signal = cell.source == cell.target ? 0.5f * (src.last + src.before) : src.last;
                pm[static_cast<std::size_t>(cell.target)] += cell.depth * signal;
                cell.depth += cell.step;
            }

            std::array<float, numOps> now;
            float l = 0.0f;
            float r = 0.0f;
            for (std::size_t o = 0; o < numOps; ++o)
            {
                auto& op = ops_[o];
                float phase = static_cast<float>(op.phase) + pm[o];
                phase -= std::floor(phase);
                if (phase >= 1.0f) // arrondi : 1 - epsilon + epsilon
                    phase = 0.0f;
                now[o] = op.table->read(op.mip, op.position, phase) * op.env.next() * op.level;
                op.phase += op.step;
                if (op.phase >= 1.0)
                    op.phase -= 1.0;
                const float heard = now[o] * out[o];
                l += heard * op.left;
                r += heard * op.right;
                out[o] += outStep[o];
            }
            for (std::size_t o = 0; o < numOps; ++o)
            {
                ops_[o].before = ops_[o].last;
                ops_[o].last = now[o];
            }

            const float amp = amp_.next() * gain_;
            left[s] += l * amp;
            right[s] += r * amp;
        }
    }
}

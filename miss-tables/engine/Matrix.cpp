#include "engine/Matrix.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    namespace
    {
        // Profondeurs d'usine : propositions, a regler a l'ecoute (SPEC.md).
        constexpr float usine = 0.5f;
        constexpr float reinjection = 0.4f;

        void link(MatrixState& s, int source, int target, float depth, CellType type = CellType::phase)
        {
            const auto c = static_cast<std::size_t>(cellIndex(source - 1, target - 1));
            s.depth[c] = depth;
            s.type[c] = type;
        }
    }

    int MatrixList::usedCount() const
    {
        return static_cast<int>(std::count_if(slots.begin(), slots.end(), [](const MatrixSlot& s) { return s.used; }));
    }

    int MatrixList::nearest(float position) const
    {
        int nth = std::clamp(static_cast<int>(std::round(position)), 1, std::max(1, usedCount()));
        for (std::size_t s = 0; s < slots.size(); ++s)
            if (slots[s].used && --nth == 0)
                return static_cast<int>(s);
        return -1;
    }

    MatrixState MatrixList::at(float position) const
    {
        std::array<const MatrixState*, numSlots> used{};
        int n = 0;
        for (const auto& slot : slots)
            if (slot.used)
                used[static_cast<std::size_t>(n++)] = &slot.state;
        if (n == 0)
            return {};

        const float p = std::clamp(position, 1.0f, static_cast<float>(n)) - 1.0f;
        const int ia = std::min(static_cast<int>(p), n - 1);
        const int ib = std::min(ia + 1, n - 1);
        const float t = p - static_cast<float>(ia);
        const MatrixState& a = *used[static_cast<std::size_t>(ia)];
        const MatrixState& b = *used[static_cast<std::size_t>(ib)];

        MatrixState r;
        for (std::size_t c = 0; c < numCells; ++c)
        {
            // Une case a zero n'a pas de type audible : elle prend celui du voisin.
            const bool same = a.type[c] == b.type[c] || a.depth[c] == 0.0f || b.depth[c] == 0.0f;
            if (same)
            {
                r.depth[c] = a.depth[c] + (b.depth[c] - a.depth[c]) * t;
                r.type[c] = a.depth[c] != 0.0f ? a.type[c] : b.type[c];
            }
            else if (t < 0.5f)
            {
                r.depth[c] = a.depth[c] * (1.0f - 2.0f * t);
                r.type[c] = a.type[c];
            }
            else
            {
                r.depth[c] = b.depth[c] * (2.0f * t - 1.0f);
                r.type[c] = b.type[c];
            }
        }
        for (std::size_t o = 0; o < numOps; ++o)
            r.out[o] = a.out[o] + (b.out[o] - a.out[o]) * t;
        return r;
    }

    bool matrixPreset(std::string_view name, MatrixState& s)
    {
        s = {};
        if (name == "PARA")
            s.out = {1.0f, 1.0f, 1.0f, 1.0f};
        else if (name == "STACK" || name == "STACK FB")
        {
            link(s, 4, 3, usine);
            link(s, 3, 2, usine);
            link(s, 2, 1, usine);
            if (name == "STACK FB")
                link(s, 4, 4, reinjection);
            s.out = {1.0f, 0.0f, 0.0f, 0.0f};
        }
        else if (name == "2 X 2")
        {
            link(s, 2, 1, usine);
            link(s, 4, 3, usine);
            s.out = {1.0f, 0.0f, 1.0f, 0.0f};
        }
        else if (name == "3 > 1")
        {
            link(s, 2, 1, usine);
            link(s, 3, 1, usine);
            link(s, 4, 1, usine);
            s.out = {1.0f, 0.0f, 0.0f, 0.0f};
        }
        else if (name == "2 > 1 + 1")
        {
            link(s, 2, 1, usine);
            link(s, 3, 1, usine);
            s.out = {1.0f, 0.0f, 0.0f, 1.0f};
        }
        else if (name == "RING")
        {
            link(s, 2, 1, 1.0f, CellType::ring);
            link(s, 4, 3, 1.0f, CellType::ring);
            s.out = {1.0f, 0.0f, 1.0f, 0.0f};
        }
        else if (name == "HYDRA")
        {
            // Les 3 oscillateurs de l'Hydrasynth sortent ; OP 4 tient lieu de
            // Mutant FM-Lin sur OP 1, 1 > 2 de Mutant OSC Sync, 2 > 3 de ring
            // mod mele au direct (arbitre le 2026-12-23).
            link(s, 4, 1, usine);
            link(s, 1, 2, 1.0f, CellType::sync);
            link(s, 2, 3, 0.5f, CellType::ring);
            s.out = {1.0f, 1.0f, 1.0f, 0.0f};
        }
        else
            return false;
        return true;
    }
}

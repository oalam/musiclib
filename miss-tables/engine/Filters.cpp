#include "engine/Filters.h"

#include "engine/Params.h"
#include "engine/blocks/FilterModel.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace misstables
{
    namespace
    {
        namespace sf = sst::filters;
        using Maker = FilterModel::Maker;

        // Ligne a retard d'un peigne, par voie : la taille que sst-filters attend.
        constexpr std::size_t combLine = sf::utilities::MAX_FB_COMB + sf::utilities::SincTable::FIRipol_N;

        void setLane(SIMD_M128& m, int lane, float value) { reinterpret_cast<float*>(&m)[lane] = value; }

        SIMD_M128 gather(const float* a, const float* b, const float* c, const float* d, int s)
        {
            return SIMD_MM(set_ps)(d[s], c[s], b[s], a[s]);
        }

        float sum(SIMD_M128 v)
        {
            alignas(16) float x[4];
            SIMD_MM(store_ps)(x, v);
            return (x[0] + x[1]) + (x[2] + x[3]);
        }
    }

    struct FilterBank::Impl
    {
        struct Unit // un filtre pour 4 voix : un etat par cote, un fabricant de coefficients par voix
        {
            sf::QuadFilterUnitState left{};
            sf::QuadFilterUnitState right{};
            sf::QuadFilterUnitState left2{}; // second etage (LP 8 Pole)
            sf::QuadFilterUnitState right2{};
            std::array<Maker, voicesPerGroup> makers;
            std::array<Maker, voicesPerGroup> makers2;
            bool twoStage = false;
            bool comb = false;
            // Lignes a retard des peignes : [cote][voie], allouees une fois.
            std::array<std::array<std::vector<float>, voicesPerGroup>, 2> lines;

            Unit()
            {
                for (auto& side : lines)
                    for (auto& line : side)
                        line.assign(combLine, 0.0f);
            }

            void attachLines()
            {
                for (std::size_t lane = 0; lane < voicesPerGroup; ++lane)
                {
                    left.DB[lane] = lines[0][lane].data();
                    right.DB[lane] = lines[1][lane].data();
                }
            }
            const FilterModel* model = nullptr; // classe du type en service ; nullptr : OFF
            sf::FilterUnitQFPtr run = nullptr;
            SIMD_M128 gain = SIMD_MM(set1_ps)(1.0f); // drive : gain d'entree et part de l'ecreteur
            SIMD_M128 wet = SIMD_MM(setzero_ps)();
            std::array<float, voicesPerGroup> curGain{1.0f, 1.0f, 1.0f, 1.0f};
            std::array<float, voicesPerGroup> curWet{};
            bool driven = false;
        };

        struct Group
        {
            std::array<Unit, numFilters> units;
            std::array<bool, voicesPerGroup> wasActive{};
        };

        std::array<Group, numVoices / voicesPerGroup> groups;
        std::array<int, numFilters> types{flt::off, flt::off};
        double rate = 0.0;
        std::array<float, VoiceBus::size> silence{};

        static void clearLane(Unit& u, int lane)
        {
            for (auto& r : u.left.R)
                setLane(r, lane, 0.0f);
            for (auto& r : u.right.R)
                setLane(r, lane, 0.0f);
            for (auto& r : u.left2.R)
                setLane(r, lane, 0.0f);
            for (auto& r : u.right2.R)
                setLane(r, lane, 0.0f);
            if (u.comb)
            {
                for (auto& side : u.lines)
                    std::fill(side[static_cast<std::size_t>(lane)].begin(), side[static_cast<std::size_t>(lane)].end(), 0.0f);
                u.left.WP[lane] = u.right.WP[lane] = 0;
            }
        }

        static void make(Unit& u, int lane, const VoiceBus::Setting& s, double rate, int n)
        {
            Maker& maker = u.makers[static_cast<std::size_t>(lane)];
            Maker& second = u.makers2[static_cast<std::size_t>(lane)];
            maker.setSampleRateAndBlockSize(static_cast<float>(rate), n);
            if (u.twoStage)
                second.setSampleRateAndBlockSize(static_cast<float>(rate), n);
            u.model->make(maker, second, s, rate);
            if (u.twoStage)
            {
                second.updateState(u.left2, lane);
                second.updateState(u.right2, lane);
            }
            maker.updateState(u.left, lane);
            maker.updateState(u.right, lane);
        }

        // Changement de type ou de frequence d'echantillonnage : tout repart de
        // zero, et chaque voie recoit des coefficients valides (une voie au
        // repos calcule quand meme, sur du silence).
        void reset(const std::array<int, numFilters>& newTypes, double newRate)
        {
            types = newTypes;
            rate = newRate;
            for (auto& group : groups)
                for (std::size_t f = 0; f < numFilters; ++f)
                {
                    Unit& u = group.units[f];
                    u.model = filterAt(types[f]);
                    u.run = u.model != nullptr ? u.model->run() : nullptr;
                    u.twoStage = u.model != nullptr && u.model->twoStage();
                    u.left = {};
                    u.right = {};
                    u.left2 = {};
                    u.right2 = {};
                    u.comb = u.model != nullptr && u.model->comb();
                    u.attachLines();
                    if (u.comb)
                        for (auto& side : u.lines)
                            for (auto& line : side)
                                std::fill(line.begin(), line.end(), 0.0f);
                    for (int lane = 0; lane < voicesPerGroup; ++lane)
                    {
                        u.left.active[lane] = u.right.active[lane] = static_cast<int>(0xffffffffu);
                        u.makers[static_cast<std::size_t>(lane)].Reset();
                        u.makers2[static_cast<std::size_t>(lane)].Reset();
                        if (u.run != nullptr)
                            make(u, lane, {}, rate, blockSize);
                    }
                }
        }

        // Entree d'un filtre : drive (gain puis ecreteur doux, fondu avec le
        // direct), puis le filtre. Un filtre sur OFF laisse passer.
        static SIMD_M128 pass(Unit& u, int side, SIMD_M128 in)
        {
            if (u.run == nullptr)
                return in;
            if (u.driven)
            {
                const auto shaped = sst::basic_blocks::dsp::fasttanhSSEclamped(SIMD_MM(mul_ps)(in, u.gain));
                in = SIMD_MM(add_ps)(in, SIMD_MM(mul_ps)(u.wet, SIMD_MM(sub_ps)(shaped, in)));
            }
            const SIMD_M128 out = u.run(side == 0 ? &u.left : &u.right, in);
            return u.twoStage ? u.run(side == 0 ? &u.left2 : &u.right2, out) : out;
        }
    };

    FilterBank::FilterBank() : impl_(std::make_unique<Impl>()) {}
    FilterBank::~FilterBank() = default;

    void FilterBank::process(std::array<VoiceBus, numVoices>& buses, const std::array<int, numFilters>& types, bool parallel,
                             double rate, int n, float* left, float* right, bool split)
    {
        Impl& impl = *impl_;
        n = std::clamp(n, 0, VoiceBus::size);
        if (types != impl.types || rate != impl.rate)
            impl.reset(types, rate);
        const bool bypass = types[0] == flt::off && types[1] == flt::off;
        const float inv = n > 0 ? 1.0f / static_cast<float>(n) : 0.0f;

        for (std::size_t g = 0; g < impl.groups.size(); ++g)
        {
            Impl::Group& group = impl.groups[g];
            VoiceBus* bus[voicesPerGroup];
            bool any = false;
            for (int lane = 0; lane < voicesPerGroup; ++lane)
            {
                const auto l = static_cast<std::size_t>(lane);
                bus[lane] = &buses[g * voicesPerGroup + l];
                const bool active = bus[lane]->active;
                // Fin ou debut de note : l'etat de la voie repart de zero.
                if ((group.wasActive[l] && !active) || (active && bus[lane]->fresh && !bus[lane]->restart))
                    for (std::size_t f = 0; f < numFilters; ++f)
                    {
                        Impl::clearLane(group.units[f], lane);
                        if (active)
                        {
                            group.units[f].makers[l].Reset();
                            group.units[f].makers2[l].Reset();
                            group.units[f].curGain[l] = -1.0f; // drive pose d'un coup
                        }
                    }
                group.wasActive[l] = active;
                any = any || active;
            }
            if (!any || n == 0)
                continue;

            if (bypass) // sans filtre : les deux entrees, puis l'ampli
            {
                for (int lane = 0; lane < voicesPerGroup; ++lane)
                {
                    VoiceBus& b = *bus[lane];
                    if (!b.active)
                        continue;
                    for (int s = 0; s < n; ++s)
                    {
                        const auto i = static_cast<std::size_t>(s);
                        const float l = (b.left[0][i] + b.left[1][i]) * b.amp[i];
                        const float r = (b.right[0][i] + b.right[1][i]) * b.amp[i];
                        if (split)
                        {
                            b.outLeft[i] = l;
                            b.outRight[i] = r;
                        }
                        else
                        {
                            left[s] += l;
                            right[s] += r;
                        }
                    }
                }
                continue;
            }

            // Coefficients et drive du bloc, voie par voie.
            std::array<SIMD_M128, numFilters> gainStep;
            std::array<SIMD_M128, numFilters> wetStep;
            for (std::size_t f = 0; f < numFilters; ++f)
            {
                Impl::Unit& u = group.units[f];
                alignas(16) float gain[4];
                alignas(16) float wet[4];
                alignas(16) float gStep[4]{};
                alignas(16) float wStep[4]{};
                u.driven = false;
                for (int lane = 0; lane < voicesPerGroup; ++lane)
                {
                    const auto l = static_cast<std::size_t>(lane);
                    const VoiceBus& b = *bus[lane];
                    if (b.active && u.run != nullptr)
                    {
                        Impl::make(u, lane, b.filter[f], rate, n);
                        const float drive = std::clamp(b.filter[f].drive, 0.0f, 1.0f);
                        const float targetGain = std::pow(maxDriveGain, drive);
                        const float targetWet = std::min(1.0f, 8.0f * drive);
                        if (u.curGain[l] < 0.0f)
                        {
                            u.curGain[l] = targetGain;
                            u.curWet[l] = targetWet;
                        }
                        gStep[lane] = (targetGain - u.curGain[l]) * inv;
                        wStep[lane] = (targetWet - u.curWet[l]) * inv;
                        u.driven = u.driven || targetWet > 0.0f || u.curWet[l] > 0.0f;
                    }
                    else if (u.curGain[l] < 0.0f)
                    {
                        u.curGain[l] = 1.0f;
                        u.curWet[l] = 0.0f;
                    }
                    gain[lane] = u.curGain[l];
                    wet[lane] = u.curWet[l];
                    u.curGain[l] += gStep[lane] * static_cast<float>(n);
                    u.curWet[l] += wStep[lane] * static_cast<float>(n);
                    if (!b.active) // voie au repos : coefficients figes
                        for (int c = 0; c < sf::n_cm_coeffs; ++c)
                        {
                            setLane(u.left.dC[c], lane, 0.0f);
                            setLane(u.right.dC[c], lane, 0.0f);
                            setLane(u.left2.dC[c], lane, 0.0f);
                            setLane(u.right2.dC[c], lane, 0.0f);
                        }
                }
                u.gain = SIMD_MM(load_ps)(gain);
                u.wet = SIMD_MM(load_ps)(wet);
                gainStep[f] = SIMD_MM(load_ps)(gStep);
                wetStep[f] = SIMD_MM(load_ps)(wStep);
            }

            const float* in[numFilters][2][voicesPerGroup]; // [entree][cote][voie]
            const float* amp[voicesPerGroup];
            alignas(16) float mask[4];
            for (int lane = 0; lane < voicesPerGroup; ++lane)
            {
                const VoiceBus& b = *bus[lane];
                for (std::size_t f = 0; f < numFilters; ++f)
                {
                    in[f][0][lane] = b.active ? b.left[f].data() : impl.silence.data();
                    in[f][1][lane] = b.active ? b.right[f].data() : impl.silence.data();
                }
                amp[lane] = b.active ? b.amp.data() : impl.silence.data();
                mask[lane] = b.active ? 1.0f : 0.0f;
            }
            const SIMD_M128 live = SIMD_MM(cmpneq_ps)(SIMD_MM(load_ps)(mask), SIMD_MM(setzero_ps)());
            Impl::Unit& first = group.units[0];
            Impl::Unit& second = group.units[1];

            for (int s = 0; s < n; ++s)
            {
                const SIMD_M128 a = gather(amp[0], amp[1], amp[2], amp[3], s);
                SIMD_M128 out[2];
                for (int side = 0; side < 2; ++side)
                {
                    const SIMD_M128 in1 = gather(in[0][side][0], in[0][side][1], in[0][side][2], in[0][side][3], s);
                    const SIMD_M128 in2 = gather(in[1][side][0], in[1][side][1], in[1][side][2], in[1][side][3], s);
                    SIMD_M128 y;
                    if (parallel)
                        y = SIMD_MM(add_ps)(Impl::pass(first, side, in1), Impl::pass(second, side, in2));
                    else
                        y = Impl::pass(second, side, Impl::pass(first, side, SIMD_MM(add_ps)(in1, in2)));
                    out[side] = SIMD_MM(and_ps)(SIMD_MM(mul_ps)(y, a), live);
                }
                if (split)
                {
                    alignas(16) float l[4];
                    alignas(16) float r[4];
                    SIMD_MM(store_ps)(l, out[0]);
                    SIMD_MM(store_ps)(r, out[1]);
                    for (int lane = 0; lane < voicesPerGroup; ++lane)
                        if (bus[lane]->active)
                        {
                            bus[lane]->outLeft[static_cast<std::size_t>(s)] = l[lane];
                            bus[lane]->outRight[static_cast<std::size_t>(s)] = r[lane];
                        }
                }
                else
                {
                    left[s] += sum(out[0]);
                    right[s] += sum(out[1]);
                }
                for (std::size_t f = 0; f < numFilters; ++f)
                {
                    group.units[f].gain = SIMD_MM(add_ps)(group.units[f].gain, gainStep[f]);
                    group.units[f].wet = SIMD_MM(add_ps)(group.units[f].wet, wetStep[f]);
                }
            }

            // Les coefficients ont glisse dans l'etat : le fabricant les relit.
            for (std::size_t f = 0; f < numFilters; ++f)
                if (group.units[f].run != nullptr)
                    for (int lane = 0; lane < voicesPerGroup; ++lane)
                        if (bus[lane]->active)
                        {
                            group.units[f].makers[static_cast<std::size_t>(lane)].updateCoefficients(group.units[f].left, lane);
                            if (group.units[f].twoStage)
                                group.units[f].makers2[static_cast<std::size_t>(lane)].updateCoefficients(group.units[f].left2, lane);
                        }
        }
    }
}

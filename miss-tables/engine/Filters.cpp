#include "engine/Filters.h"

#include "engine/Params.h"

#include <sst/filters.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace misstables
{
    namespace
    {
        namespace sf = sst::filters;
        using Maker = sf::FilterCoefficientMaker<>;

        struct Model
        {
            sf::FilterType type;
            sf::FilterSubType subtype;
        };

        // Type de miss-tables -> modele de sst-filters. Les deux SVF passent par
        // le SVF de Cytomic, avec des coefficients de melange faits ici (morph).
        Model modelFor(int type)
        {
            switch (type)
            {
                case flt::ldr24:  return {sf::fut_vintageladder, sf::st_vintage_type1};
                case flt::fat12:  return {sf::fut_lpmoog, sf::st_lpmoog_12dB};
                case flt::fat24:  return {sf::fut_lpmoog, sf::st_lpmoog_24dB};
                case flt::ms20lp: return {sf::fut_k35_lp, sf::st_k35_mild};
                case flt::ms20hp: return {sf::fut_k35_hp, sf::st_k35_mild};
                case flt::bp3ler: return {sf::fut_tripole, sf::st_tripole_HLH2}; // variantes choisies sur mesure
                case flt::hp3ler: return {sf::fut_tripole, sf::st_tripole_HHH3};
                case flt::svfBand:
                case flt::svfNotch: return {sf::fut_cytomic_svf, sf::st_cytomic_bp};
                case flt::lp8pole: return {sf::fut_cytomic_clean24, sf::st_cytomic_lp}; // deux a la suite
                case flt::lp3ler: return {sf::fut_lpmoog, sf::st_lpmoog_18dB};
                default:          return {sf::fut_none, sf::st_Standard};
            }
        }

        // Etat variable a morph : 0 passe-bas, 0,5 passe-bande (ou notch), 1
        // passe-haut. Memes a1, a2, a3 que le SVF de Cytomic ; m0, m1, m2 sont
        // le melange entree / bande / bas, interpole entre les trois reponses.
        void makeMorph(Maker& maker, bool notch, float pitch, float res, float morph, double rate)
        {
            const double hz = std::clamp(440.0 * std::pow(2.0, static_cast<double>(pitch) / 12.0), 5.0, 0.49 * rate);
            const double g = std::tan(std::numbers::pi * hz / rate);
            const double k = 2.0 - 2.0 * std::clamp(static_cast<double>(res), 0.0, 0.99);
            const double a1 = 1.0 / (1.0 + g * (g + k));
            const std::array<double, 3> low{0.0, 0.0, 1.0};
            const std::array<double, 3> mid = notch ? std::array<double, 3>{1.0, -k, 0.0} : std::array<double, 3>{0.0, 1.0, 0.0};
            const std::array<double, 3> high{1.0, -k, -1.0};
            const double t = 2.0 * std::clamp(static_cast<double>(morph), 0.0, 1.0);
            const auto& from = t < 1.0 ? low : mid;
            const auto& to = t < 1.0 ? mid : high;
            const double x = t < 1.0 ? t : t - 1.0;
            float c[sf::n_cm_coeffs]{};
            c[0] = static_cast<float>(a1);
            c[1] = static_cast<float>(g * a1);
            c[2] = static_cast<float>(g * g * a1);
            for (std::size_t i = 0; i < 3; ++i)
                c[3 + i] = static_cast<float>(from[i] + (to[i] - from[i]) * x);
            maker.FromDirect(c);
        }

        // Types ecrits ici (SPEC.md, slice 4.B), a 4 voies, avec la signature de
        // ceux de sst-filters : les coefficients glissent dans l'etat.
        double warped(float pitch, double rate)
        {
            const double hz = std::clamp(440.0 * std::pow(2.0, static_cast<double>(pitch) / 12.0), 5.0, 0.49 * rate);
            return std::tan(std::numbers::pi * hz / rate);
        }

        // Un pole a zero retard. C[0] : G = g / (1 + g). R[first] : etat.
        inline SIMD_M128 onePole(sf::QuadFilterUnitState* f, int reg, SIMD_M128 in)
        {
            const auto v = SIMD_MM(mul_ps)(SIMD_MM(sub_ps)(in, f->R[reg]), f->C[0]);
            const auto y = SIMD_MM(add_ps)(v, f->R[reg]);
            f->R[reg] = SIMD_MM(add_ps)(y, v);
            return y;
        }

        SIMD_M128 lp1PoleQuad(sf::QuadFilterUnitState* f, SIMD_M128 in)
        {
            f->C[0] = SIMD_MM(add_ps)(f->C[0], f->dC[0]);
            return onePole(f, 0, in);
        }

        // Ladder 4 poles a zero retard, sortie au 2e pole (12 dB), sans
        // compensation du grave. C[0] : G, C[1] : k (reinjection, 4 = auto-
        // oscillation), C[2] : 1 / (1 + k G^4). L'entree de l'echelle, apres
        // reinjection, passe par un ecreteur doux.
        SIMD_M128 ldr12Quad(sf::QuadFilterUnitState* f, SIMD_M128 in)
        {
            for (int i = 0; i < 3; ++i)
                f->C[i] = SIMD_MM(add_ps)(f->C[i], f->dC[i]);
            const auto G = f->C[0];
            const auto one = SIMD_MM(set1_ps)(1.0f);
            // Ce que les 4 etats donneront en sortie du 4e pole, entree nulle.
            auto s = f->R[0];
            for (int i = 1; i < 4; ++i)
                s = SIMD_MM(add_ps)(SIMD_MM(mul_ps)(s, G), f->R[i]);
            s = SIMD_MM(mul_ps)(s, SIMD_MM(sub_ps)(one, G));
            auto u = SIMD_MM(mul_ps)(SIMD_MM(sub_ps)(in, SIMD_MM(mul_ps)(f->C[1], s)), f->C[2]);
            u = sst::basic_blocks::dsp::fasttanhSSEclamped(u);
            SIMD_M128 second = u;
            for (int i = 0; i < 4; ++i)
            {
                u = onePole(f, i, u);
                if (i == 1)
                    second = u;
            }
            return second;
        }

        void makeOwn(Maker& maker, int type, float pitch, float res, double rate)
        {
            const double g = warped(pitch, rate);
            const double G = g / (1.0 + g);
            float c[sf::n_cm_coeffs]{};
            c[0] = static_cast<float>(G);
            if (type == flt::ldr12)
            {
                const double k = 3.9 * std::clamp(static_cast<double>(res), 0.0, 1.0);
                c[1] = static_cast<float>(k);
                c[2] = static_cast<float>(1.0 / (1.0 + k * G * G * G * G));
            }
            maker.FromDirect(c);
        }

        sf::FilterUnitQFPtr runFor(int type)
        {
            if (type == flt::off)
                return nullptr;
            if (type == flt::lp1pole)
                return lp1PoleQuad;
            if (type == flt::ldr12)
                return ldr12Quad;
            const Model m = modelFor(type);
            return sf::GetQFPtrFilterUnit(m.type, m.subtype);
        }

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
        }

        static void make(Unit& u, int lane, int type, const VoiceBus::Setting& s, double rate, int n)
        {
            Maker& maker = u.makers[static_cast<std::size_t>(lane)];
            maker.setSampleRateAndBlockSize(static_cast<float>(rate), n);
            if (type == flt::svfBand || type == flt::svfNotch)
                makeMorph(maker, type == flt::svfNotch, s.pitch, s.res, s.morph, rate);
            else if (type == flt::lp1pole || type == flt::ldr12)
                makeOwn(maker, type, s.pitch, s.res, rate);
            else if (type == flt::lp8pole) // la resonance sur le second etage seulement
            {
                const Model m = modelFor(type);
                Maker& second = u.makers2[static_cast<std::size_t>(lane)];
                second.setSampleRateAndBlockSize(static_cast<float>(rate), n);
                maker.MakeCoeffs(s.pitch, 0.0f, m.type, m.subtype, nullptr, false);
                second.MakeCoeffs(s.pitch, s.res, m.type, m.subtype, nullptr, false);
                second.updateState(u.left2, lane);
                second.updateState(u.right2, lane);
            }
            else
            {
                const Model m = modelFor(type);
                maker.MakeCoeffs(s.pitch, s.res, m.type, m.subtype, nullptr, false);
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
                    u.run = runFor(types[f]);
                    u.twoStage = types[f] == flt::lp8pole;
                    u.left = {};
                    u.right = {};
                    u.left2 = {};
                    u.right2 = {};
                    for (int lane = 0; lane < voicesPerGroup; ++lane)
                    {
                        u.left.active[lane] = u.right.active[lane] = static_cast<int>(0xffffffffu);
                        u.makers[static_cast<std::size_t>(lane)].Reset();
                        u.makers2[static_cast<std::size_t>(lane)].Reset();
                        if (u.run != nullptr)
                            make(u, lane, types[f], {}, rate, blockSize);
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
                             double rate, int n, float* left, float* right)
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
                if ((group.wasActive[l] && !active) || (active && bus[lane]->fresh))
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
                    const VoiceBus& b = *bus[lane];
                    if (!b.active)
                        continue;
                    for (int s = 0; s < n; ++s)
                    {
                        const auto i = static_cast<std::size_t>(s);
                        left[s] += (b.left[0][i] + b.left[1][i]) * b.amp[i];
                        right[s] += (b.right[0][i] + b.right[1][i]) * b.amp[i];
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
                        Impl::make(u, lane, types[f], b.filter[f], rate, n);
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
                left[s] += sum(out[0]);
                right[s] += sum(out[1]);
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

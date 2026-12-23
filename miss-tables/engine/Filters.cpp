#include "engine/Filters.h"

#include "engine/Params.h"

#include <sst/filters.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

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
                case flt::diode24: return {sf::fut_diode, sf::st_diode_24dB};
                case flt::diode12: return {sf::fut_diode, sf::st_diode_12dB};
                // Peignes : le signe de la reinjection est dans le sous-type.
                case flt::combPos: return {sf::fut_comb_pos, sf::st_comb_continuous_pos};
                case flt::combNeg: return {sf::fut_comb_pos, sf::st_comb_continuous_neg};
                case flt::snh:     return {sf::fut_SNH, sf::st_Standard};
                case flt::lpCWarp: return {sf::fut_cutoffwarp_lp, sf::st_cutoffwarp_tanh2};
                case flt::bpCWarp: return {sf::fut_cutoffwarp_bp, sf::st_cutoffwarp_tanh2};
                case flt::lpRWarp: return {sf::fut_resonancewarp_lp, sf::st_resonancewarp_tanh2};
                case flt::bpRWarp: return {sf::fut_resonancewarp_bp, sf::st_resonancewarp_tanh2};
                case flt::allpass: return {sf::fut_apf, sf::st_Standard};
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

        // Steiner : niveau ou la boucle de resonance s'ecrete, et depassement de
        // la resonance a fond (1,03 : l'amortissement passe juste sous zero).
        constexpr float steinerClip = 2.0f;
        constexpr double steinerPush = 1.03;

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

        // Steiner 12 dB : deux poles a zero retard, les trois reponses prises
        // sur le meme coeur (0 passe-bas, 1 passe-bande, 2 passe-haut). La
        // boucle de resonance est ecretee (les diodes du circuit) : l'etat de
        // la bande passe par un ecreteur doux, ce qui borne l'auto-oscillation.
        // C[0..2] : a1, a2, a3 ; C[3] : k (amortissement, negatif = le filtre
        // chante seul). R[0], R[1] : etats.
        template <int mode> SIMD_M128 steinerQuad(sf::QuadFilterUnitState* f, SIMD_M128 in)
        {
            for (int i = 0; i < 4; ++i)
                f->C[i] = SIMD_MM(add_ps)(f->C[i], f->dC[i]);
            const auto two = SIMD_MM(set1_ps)(2.0f);
            const auto v3 = SIMD_MM(sub_ps)(in, f->R[1]);
            const auto v1 = SIMD_MM(add_ps)(SIMD_MM(mul_ps)(f->C[0], f->R[0]), SIMD_MM(mul_ps)(f->C[1], v3));
            const auto v2 = SIMD_MM(add_ps)(f->R[1], SIMD_MM(add_ps)(SIMD_MM(mul_ps)(f->C[1], f->R[0]), SIMD_MM(mul_ps)(f->C[2], v3)));
            const auto band = SIMD_MM(sub_ps)(SIMD_MM(mul_ps)(two, v1), f->R[0]);
            const auto half = SIMD_MM(set1_ps)(1.0f / steinerClip);
            f->R[0] = SIMD_MM(mul_ps)(sst::basic_blocks::dsp::fasttanhSSEclamped(SIMD_MM(mul_ps)(band, half)),
                                      SIMD_MM(set1_ps)(steinerClip));
            f->R[1] = SIMD_MM(sub_ps)(SIMD_MM(mul_ps)(two, v2), f->R[1]);
            if (mode == 0)
                return v2;
            if (mode == 1)
                return v1;
            return SIMD_MM(sub_ps)(SIMD_MM(sub_ps)(in, SIMD_MM(mul_ps)(f->C[3], v1)), v2);
        }

        void makeSteiner(Maker& maker, float pitch, float res, double rate)
        {
            const double g = warped(pitch, rate);
            const double k = 2.0 * (1.0 - steinerPush * std::clamp(static_cast<double>(res), 0.0, 1.0));
            const double a1 = 1.0 / (1.0 + g * (g + k));
            float c[sf::n_cm_coeffs]{};
            c[0] = static_cast<float>(a1);
            c[1] = static_cast<float>(g * a1);
            c[2] = static_cast<float>(g * g * a1);
            c[3] = static_cast<float>(k);
            maker.FromDirect(c);
        }

        // LP Gate : passe-bas 2 poles dont le cutoff ouvre aussi le niveau, a
        // la maniere d'une porte a vactrol. C[0..2] : a1, a2, a3 ; C[3] : gain.
        SIMD_M128 gateQuad(sf::QuadFilterUnitState* f, SIMD_M128 in)
        {
            for (int i = 0; i < 4; ++i)
                f->C[i] = SIMD_MM(add_ps)(f->C[i], f->dC[i]);
            const auto two = SIMD_MM(set1_ps)(2.0f);
            const auto v3 = SIMD_MM(sub_ps)(in, f->R[1]);
            const auto v1 = SIMD_MM(add_ps)(SIMD_MM(mul_ps)(f->C[0], f->R[0]), SIMD_MM(mul_ps)(f->C[1], v3));
            const auto v2 = SIMD_MM(add_ps)(f->R[1], SIMD_MM(add_ps)(SIMD_MM(mul_ps)(f->C[1], f->R[0]), SIMD_MM(mul_ps)(f->C[2], v3)));
            f->R[0] = SIMD_MM(sub_ps)(SIMD_MM(mul_ps)(two, v1), f->R[0]);
            f->R[1] = SIMD_MM(sub_ps)(SIMD_MM(mul_ps)(two, v2), f->R[1]);
            return SIMD_MM(mul_ps)(v2, f->C[3]);
        }

        // Niveau de la porte : carre de la position du cutoff dans sa plage
        // (20 Hz : ferme, 20 kHz : ouvert).
        void makeGate(Maker& maker, float pitch, float res, double rate)
        {
            const double lowest = 12.0 * std::log2(static_cast<double>(flt::minHz) / 440.0);
            const double open = std::clamp((static_cast<double>(pitch) - lowest) / static_cast<double>(flt::envSemitones), 0.0, 1.0);
            const double g = warped(pitch, rate);
            const double k = 2.0 - 1.6 * std::clamp(static_cast<double>(res), 0.0, 1.0); // resonance legere
            const double a1 = 1.0 / (1.0 + g * (g + k));
            float c[sf::n_cm_coeffs]{};
            c[0] = static_cast<float>(a1);
            c[1] = static_cast<float>(g * a1);
            c[2] = static_cast<float>(g * g * a1);
            c[3] = static_cast<float>(open * open);
            maker.FromDirect(c);
        }

        // Vowel : 3 passe-bande en parallele (formants), niveaux 1, 1/2, 1/4.
        // C[0..2] : g de chaque formant ; C[3..5] : leur a1 ; C[6] : k commun.
        // R[2 i], R[2 i + 1] : etats du formant i.
        SIMD_M128 vowelQuad(sf::QuadFilterUnitState* f, SIMD_M128 in)
        {
            for (int i = 0; i < 7; ++i)
                f->C[i] = SIMD_MM(add_ps)(f->C[i], f->dC[i]);
            const auto two = SIMD_MM(set1_ps)(2.0f);
            auto out = SIMD_MM(setzero_ps)();
            float weight = 1.0f;
            for (int i = 0; i < 3; ++i)
            {
                const auto a1 = f->C[3 + i];
                const auto a2 = SIMD_MM(mul_ps)(f->C[i], a1);
                const auto a3 = SIMD_MM(mul_ps)(f->C[i], a2);
                auto& s1 = f->R[2 * i];
                auto& s2 = f->R[2 * i + 1];
                const auto v3 = SIMD_MM(sub_ps)(in, s2);
                const auto v1 = SIMD_MM(add_ps)(SIMD_MM(mul_ps)(a1, s1), SIMD_MM(mul_ps)(a2, v3));
                const auto v2 = SIMD_MM(add_ps)(s2, SIMD_MM(add_ps)(SIMD_MM(mul_ps)(a2, s1), SIMD_MM(mul_ps)(a3, v3)));
                s1 = SIMD_MM(sub_ps)(SIMD_MM(mul_ps)(two, v1), s1);
                s2 = SIMD_MM(sub_ps)(SIMD_MM(mul_ps)(two, v2), s2);
                // k x v1 : passe-bande a gain 1 au sommet.
                out = SIMD_MM(add_ps)(out, SIMD_MM(mul_ps)(SIMD_MM(mul_ps)(f->C[6], v1), SIMD_MM(set1_ps)(weight)));
                weight *= 0.5f;
            }
            return out;
        }

        // Formants des voyelles A E I O U, en Hz (valeurs d'ecole, voix d'homme).
        constexpr double formants[5][3]{{730.0, 1090.0, 2440.0}, {530.0, 1840.0, 2480.0}, {270.0, 2290.0, 3010.0},
                                        {570.0, 840.0, 2410.0},  {300.0, 870.0, 2240.0}};

        // morph : position de voyelle. cutoff : a fond, les formants sont a leur
        // place ; plus bas, ils descendent, jusqu'a 2 octaves. res : les resserre.
        void makeVowel(Maker& maker, float pitch, float res, float morph, double rate)
        {
            const double highest = 12.0 * std::log2(static_cast<double>(flt::maxHz) / 440.0);
            const double shift = std::pow(2.0, std::min(0.0, static_cast<double>(pitch) - highest) / static_cast<double>(flt::envSemitones) * 2.0);
            const double at = 4.0 * std::clamp(static_cast<double>(morph), 0.0, 1.0);
            const int from = std::min(3, static_cast<int>(at));
            const double x = at - from;
            const double k = 0.3 * std::pow(10.0, -std::clamp(static_cast<double>(res), 0.0, 1.0));
            float c[sf::n_cm_coeffs]{};
            for (int i = 0; i < 3; ++i)
            {
                const double hz = formants[from][i] * std::pow(formants[from + 1][i] / formants[from][i], x) * shift;
                const double g = std::tan(std::numbers::pi * std::clamp(hz, 5.0, 0.45 * rate) / rate);
                c[i] = static_cast<float>(g);
                c[3 + i] = static_cast<float>(1.0 / (1.0 + g * (g + k)));
            }
            c[6] = static_cast<float>(k);
            maker.FromDirect(c);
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
            if (type == flt::lpStn)
                return steinerQuad<0>;
            if (type == flt::bpStn)
                return steinerQuad<1>;
            if (type == flt::hpStn)
                return steinerQuad<2>;
            if (type == flt::lpGate)
                return gateQuad;
            if (type == flt::vowel)
                return vowelQuad;
            const Model m = modelFor(type);
            return sf::GetQFPtrFilterUnit(m.type, m.subtype);
        }

        bool isComb(int type) { return type == flt::combPos || type == flt::combNeg; }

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

        static void make(Unit& u, int lane, int type, const VoiceBus::Setting& s, double rate, int n)
        {
            Maker& maker = u.makers[static_cast<std::size_t>(lane)];
            maker.setSampleRateAndBlockSize(static_cast<float>(rate), n);
            if (type == flt::svfBand || type == flt::svfNotch)
                makeMorph(maker, type == flt::svfNotch, s.pitch, s.res, s.morph, rate);
            else if (type == flt::lp1pole || type == flt::ldr12)
                makeOwn(maker, type, s.pitch, s.res, rate);
            else if (type == flt::lpStn || type == flt::bpStn || type == flt::hpStn)
                makeSteiner(maker, s.pitch, s.res, rate);
            else if (type == flt::lpGate)
                makeGate(maker, s.pitch, s.res, rate);
            else if (type == flt::vowel)
                makeVowel(maker, s.pitch, s.res, s.morph, rate);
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
                // Peignes : morph va du melange a parts egales (0) au retarde seul (1).
                const float extra = isComb(type) ? 0.5f + 0.5f * std::clamp(s.morph, 0.0f, 1.0f) : 0.0f;
                maker.MakeCoeffs(s.pitch, s.res, m.type, m.subtype, nullptr, false, extra);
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
                    u.comb = isComb(types[f]);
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

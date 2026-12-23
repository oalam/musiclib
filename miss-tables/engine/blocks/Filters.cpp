// Table des filtres (SPEC.md, slices 4 et 6.F.4) : une classe par type, ou
// une classe pour tous les types repris tels quels de sst-filters. Ajouter un
// filtre = ecrire une classe ici (ou une ligne SstFilter) et l'ajouter en fin
// de table.

#include "engine/blocks/FilterModel.h"

#include "engine/Params.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace misstables
{
    namespace
    {
        namespace sf = sst::filters;
        using Maker = FilterModel::Maker;
        using Setting = VoiceBus::Setting;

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

        // Un modele de sst-filters, tel quel.
        class SstFilter : public FilterModel
        {
        public:
            constexpr SstFilter(sf::FilterType type, sf::FilterSubType subtype) : type_(type), subtype_(subtype) {}

            sf::FilterUnitQFPtr run() const override { return sf::GetQFPtrFilterUnit(type_, subtype_); }

            void make(Maker& maker, Maker&, const Setting& s, double) const override
            {
                maker.MakeCoeffs(s.pitch, s.res, type_, subtype_, nullptr, false, 0.0f);
            }

        protected:
            sf::FilterType type_;
            sf::FilterSubType subtype_;
        };

        // Peignes : le signe de la reinjection est dans le sous-type ; morph
        // va du melange a parts egales (0) au retarde seul (1).
        class CombFilter final : public SstFilter
        {
        public:
            using SstFilter::SstFilter;

            void make(Maker& maker, Maker&, const Setting& s, double) const override
            {
                const float extra = 0.5f + 0.5f * std::clamp(s.morph, 0.0f, 1.0f);
                maker.MakeCoeffs(s.pitch, s.res, type_, subtype_, nullptr, false, extra);
            }

            bool comb() const override { return true; }
        };

        // LP 8 Pole : deux 24 dB a la suite, la resonance sur le second
        // etage seulement.
        class EightPoleFilter final : public SstFilter
        {
        public:
            using SstFilter::SstFilter;

            void make(Maker& maker, Maker& second, const Setting& s, double) const override
            {
                maker.MakeCoeffs(s.pitch, 0.0f, type_, subtype_, nullptr, false);
                second.MakeCoeffs(s.pitch, s.res, type_, subtype_, nullptr, false);
            }

            bool twoStage() const override { return true; }
        };

        // Etat variable a morph, par le SVF de Cytomic avec des coefficients
        // de melange faits ici.
        class MorphFilter final : public FilterModel
        {
        public:
            constexpr explicit MorphFilter(bool notch) : notch_(notch) {}

            sf::FilterUnitQFPtr run() const override { return sf::GetQFPtrFilterUnit(sf::fut_cytomic_svf, sf::st_cytomic_bp); }

            void make(Maker& maker, Maker&, const Setting& s, double rate) const override
            {
                makeMorph(maker, notch_, s.pitch, s.res, s.morph, rate);
            }

        private:
            bool notch_;
        };

        // LP 1 Pole : 6 dB, sans resonance.
        class OnePoleFilter final : public FilterModel
        {
        public:
            sf::FilterUnitQFPtr run() const override { return lp1PoleQuad; }

            void make(Maker& maker, Maker&, const Setting& s, double rate) const override
            {
                const double g = warped(s.pitch, rate);
                const double G = g / (1.0 + g);
                float c[sf::n_cm_coeffs]{};
                c[0] = static_cast<float>(G);
                maker.FromDirect(c);
            }
        };

        // LP Ldr12 : ladder 12 dB, grave non compense.
        class Ladder12Filter final : public FilterModel
        {
        public:
            sf::FilterUnitQFPtr run() const override { return ldr12Quad; }

            void make(Maker& maker, Maker&, const Setting& s, double rate) const override
            {
                const double g = warped(s.pitch, rate);
                const double G = g / (1.0 + g);
                float c[sf::n_cm_coeffs]{};
                c[0] = static_cast<float>(G);
                const double k = 3.9 * std::clamp(static_cast<double>(s.res), 0.0, 1.0);
                c[1] = static_cast<float>(k);
                c[2] = static_cast<float>(1.0 / (1.0 + k * G * G * G * G));
                maker.FromDirect(c);
            }
        };

        // Steiner 12 dB : 0 passe-bas, 1 passe-bande, 2 passe-haut.
        template <int mode> class SteinerFilter final : public FilterModel
        {
        public:
            sf::FilterUnitQFPtr run() const override { return steinerQuad<mode>; }

            void make(Maker& maker, Maker&, const Setting& s, double rate) const override
            {
                makeSteiner(maker, s.pitch, s.res, rate);
            }
        };

        class GateFilter final : public FilterModel
        {
        public:
            sf::FilterUnitQFPtr run() const override { return gateQuad; }

            void make(Maker& maker, Maker&, const Setting& s, double rate) const override
            {
                makeGate(maker, s.pitch, s.res, rate);
            }
        };

        class VowelFilter final : public FilterModel
        {
        public:
            sf::FilterUnitQFPtr run() const override { return vowelQuad; }

            void make(Maker& maker, Maker&, const Setting& s, double rate) const override
            {
                makeVowel(maker, s.pitch, s.res, s.morph, rate);
            }
        };

        // Les classes n'ont pas d'etat : une instance par ligne de la table.
        const SstFilter ldr24{sf::fut_vintageladder, sf::st_vintage_type1};
        const SstFilter fat12{sf::fut_lpmoog, sf::st_lpmoog_12dB};
        const SstFilter fat24{sf::fut_lpmoog, sf::st_lpmoog_24dB};
        const SstFilter ms20lp{sf::fut_k35_lp, sf::st_k35_mild};
        const SstFilter ms20hp{sf::fut_k35_hp, sf::st_k35_mild};
        const SstFilter bp3ler{sf::fut_tripole, sf::st_tripole_HLH2}; // variantes choisies sur mesure
        const SstFilter hp3ler{sf::fut_tripole, sf::st_tripole_HHH3};
        const MorphFilter svfBand{false};
        const MorphFilter svfNotch{true};
        const OnePoleFilter lp1pole;
        const EightPoleFilter lp8pole{sf::fut_cytomic_clean24, sf::st_cytomic_lp};
        const SstFilter lp3ler{sf::fut_lpmoog, sf::st_lpmoog_18dB};
        const Ladder12Filter ldr12;
        const SteinerFilter<0> lpStn;
        const SteinerFilter<1> bpStn;
        const SteinerFilter<2> hpStn;
        const GateFilter lpGate;
        const VowelFilter vowel;
        const SstFilter diode24{sf::fut_diode, sf::st_diode_24dB};
        const SstFilter diode12{sf::fut_diode, sf::st_diode_12dB};
        const CombFilter combPos{sf::fut_comb_pos, sf::st_comb_continuous_pos};
        const CombFilter combNeg{sf::fut_comb_pos, sf::st_comb_continuous_neg};
        const SstFilter snh{sf::fut_SNH, sf::st_Standard};
        const SstFilter lpCWarp{sf::fut_cutoffwarp_lp, sf::st_cutoffwarp_tanh2};
        const SstFilter bpCWarp{sf::fut_cutoffwarp_bp, sf::st_cutoffwarp_tanh2};
        const SstFilter lpRWarp{sf::fut_resonancewarp_lp, sf::st_resonancewarp_tanh2};
        const SstFilter bpRWarp{sf::fut_resonancewarp_bp, sf::st_resonancewarp_tanh2};
        const SstFilter allpass{sf::fut_apf, sf::st_Standard};
    }

    // Libelles : cutoff, res, morph. drive, env et key sont communs a tous
    // les types.
    const std::vector<FilterEntry>& filterTable()
    {
        static const std::vector<FilterEntry> table{
            {{"LP Ldr24", {"CUTOFF", "RES", ""}}, &ldr24},
            {{"LP Fat12", {"CUTOFF", "RES", ""}}, &fat12},
            {{"LP Fat24", {"CUTOFF", "RES", ""}}, &fat24},
            {{"LP MS20", {"CUTOFF", "RES", ""}}, &ms20lp},
            {{"HP MS20", {"CUTOFF", "RES", ""}}, &ms20hp},
            {{"BP 3-Ler", {"CUTOFF", "RES", ""}}, &bp3ler},
            {{"HP 3-Ler", {"CUTOFF", "RES", ""}}, &hp3ler},
            {{"SVF LBH", {"CUTOFF", "RES", "LP BP HP"}}, &svfBand},
            {{"SVF LNH", {"CUTOFF", "RES", "LP NT HP"}}, &svfNotch},
            {{"LP 1 Pole", {"CUTOFF", "", ""}}, &lp1pole},
            {{"LP 8 Pole", {"CUTOFF", "RES", ""}}, &lp8pole},
            {{"LP 3-Ler", {"CUTOFF", "RES", ""}}, &lp3ler},
            {{"LP Ldr12", {"CUTOFF", "RES", ""}}, &ldr12},
            {{"LP Stn12", {"CUTOFF", "RES", ""}}, &lpStn},
            {{"BP Stn12", {"CUTOFF", "RES", ""}}, &bpStn},
            {{"HP Stn12", {"CUTOFF", "RES", ""}}, &hpStn},
            {{"LP Gate", {"OPEN", "RES", ""}}, &lpGate},
            {{"Vowel", {"SHIFT", "SHARP", "VOWEL"}}, &vowel},
            {{"LP Diode24", {"CUTOFF", "RES", ""}}, &diode24},
            {{"LP Diode12", {"CUTOFF", "RES", ""}}, &diode12},
            {{"Comb +", {"PITCH", "FEEDBACK", "MIX"}}, &combPos},
            {{"Comb -", {"PITCH", "FEEDBACK", "MIX"}}, &combNeg},
            {{"S&H", {"RATE", "RES", ""}}, &snh},
            {{"LP CWarp", {"CUTOFF", "RES", ""}}, &lpCWarp},
            {{"BP CWarp", {"CUTOFF", "RES", ""}}, &bpCWarp},
            {{"LP RWarp", {"CUTOFF", "RES", ""}}, &lpRWarp},
            {{"BP RWarp", {"CUTOFF", "RES", ""}}, &bpRWarp},
            {{"AP", {"CUTOFF", "RES", ""}}, &allpass},
        };
        return table;
    }
}

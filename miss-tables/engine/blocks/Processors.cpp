// Table des traitements d'operateur (SPEC.md, slices 6.A, 6.C et 6.F.3) : une
// classe par traitement, sans etat, aux fonctions statiques. Ajouter un
// traitement = ecrire une classe ici et l'ajouter en fin de table.

#include "engine/Processor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>

namespace misstables
{
    namespace
    {
        constexpr float pi = std::numbers::pi_v<float>;

        // Un effet qui n'est pas neutre a 0 arrive sur le premier huitieme de
        // la course de amount.
        constexpr float blendIn = 8.0f;

        // Amplitude lue entre deux harmoniques de `in`, a la position q ; la
        // phase est celle du plus fort des deux voisins.
        inline void pull(const proc::Bins& in, float q, int limit, float& m, int& from)
        {
            if (q < 1.0f || q >= static_cast<float>(limit))
            {
                m = 0.0f;
                from = 0;
                return;
            }
            const int k = static_cast<int>(q);
            const float f = q - static_cast<float>(k);
            m = in.m[k] + (in.m[k + 1] - in.m[k]) * f;
            from = in.m[k] >= in.m[k + 1] ? k : k + 1;
        }

        // Ramene l'energie des harmoniques 1 a count de `out` a celle de `in` :
        // un spectre deplace ne doit pas sonner plus fort (gain borne a 4).
        void keepEnergy(const proc::Bins& in, const proc::Bins& out, int count)
        {
            // Quatre sommes partielles, ecrites telles quelles (slice 27.C) :
            // le calcul n'attend plus le terme d'avant, et l'ordre des
            // additions reste fixe par le code, pas par le compilateur.
            // std::fma : produit et somme arrondis une seule fois, que la
            // boucle soit vectorisee ou non. Sans cela la somme change d'un
            // dernier bit d'une construction a l'autre, et les rendus avec.
            float b[4]{};
            float a[4]{};
            int k = 1;
            for (; k + 3 <= count; k += 4)
                for (int lane = 0; lane < 4; ++lane)
                {
                    b[lane] = std::fma(in.m[k + lane], in.m[k + lane], b[lane]);
                    a[lane] = std::fma(out.m[k + lane], out.m[k + lane], a[lane]);
                }
            float before = (b[0] + b[1]) + (b[2] + b[3]);
            float after = (a[0] + a[1]) + (a[2] + a[3]);
            for (; k <= count; ++k)
            {
                before = std::fma(in.m[k], in.m[k], before);
                after = std::fma(out.m[k], out.m[k], after);
            }
            if (after <= 0.0f)
                return;
            const float gain = std::min(4.0f, std::sqrt(before / after));
            for (int j = 1; j <= count; ++j)
                out.m[j] *= gain;
        }

        constexpr int ranks = 1024; // harmoniques 1 a 1 023, indice = rang

        // log2 des rangs, calcule une fois.
        const std::array<float, ranks>& rankLog2()
        {
            static const std::array<float, ranks> table = [] {
                std::array<float, ranks> t{};
                for (int j = 1; j < ranks; ++j)
                    t[static_cast<std::size_t>(j)] = static_cast<float>(std::log2(static_cast<double>(j)));
                return t;
            }();
            return table;
        }

        // q[j] = j^exponent pour j de 1 a count, sans std::pow par harmonique
        // (slice 27.C) : 2^(exponent log2 j), la partie entiere de l'exposant
        // par un decalage, sa partie fractionnaire par un polynome (serie de
        // l'exponentielle autour de 1 / 2, degre 7 : erreur relative sous
        // 1e-7, celle du flottant). Boucle sans test ni appel, que le
        // compilateur traite 4 a la fois. Une puissance au-dela de 2^11
        // depasse tous les rangs : elle y est bornee. Une valeur a moins de
        // 2e-6 pres d'un entier est cet entier : aux butees (exposant 1 / 2
        // ou 2) la cible tombe pile sur un harmonique, comme avec std::pow.
        void powersOf(float exponent, int count, float* __restrict q)
        {
            const float* __restrict logs = rankLog2().data();
            constexpr float ln2 = 0.693147180559945f;
            constexpr float sqrt2 = 1.414213562373095f;
            for (int j = 1; j <= count; ++j)
            {
                const float x = std::min(exponent * logs[j], 11.0f);
                const int whole = static_cast<int>(x);
                const float g = (x - static_cast<float>(whole) - 0.5f) * ln2;
                const float series = 1.0f + g * (1.0f + g * (0.5f + g * (1.0f / 6.0f + g * (1.0f / 24.0f + g * (1.0f / 120.0f
                                     + g * (1.0f / 720.0f + g * (1.0f / 5040.0f)))))));
                const float value = sqrt2 * series * static_cast<float>(1 << whole);
                const float nearest = static_cast<float>(static_cast<int>(value + 0.5f));
                q[j] = std::abs(value - nearest) < 2.0e-6f * value ? nearest : value;
            }
        }

        // STRETCH : l'harmonique k va en k^e, e = 2^amount ; le spectre
        // s'ecarte ou se resserre, la note reste juste.
        struct Stretch
        {
            static bool spectrum(float amount, const proc::Bins& in, const proc::Bins& out, int count, int limit)
            {
                // La cible j lit la source j^(1 / e).
                const float inverse = std::exp2(-amount);
                // Les positions j^(1 / e), 4 a la fois (slice 27.C), puis la
                // lecture, harmonique par harmonique.
                float q[ranks];
                powersOf(inverse, count, q);
                for (int j = 1; j <= count; ++j)
                {
                    int from = 0;
                    pull(in, q[j], limit, out.m[j], from);
                    out.re[j] = in.re[from];
                    out.im[j] = in.im[from];
                }
                keepEnergy(in, out, count);
                return true;
            }

            static float reach(float amount, float wanted) { return std::pow(wanted, std::exp2(-amount)); }
        };

        // SMEAR : la phase de l'harmonique k tourne de c (k - 1)^2 ; les
        // amplitudes ne bougent pas. Sur place.
        struct Smear
        {
            static bool spectrum(float amount, const proc::Bins& in, const proc::Bins&, int count, int)
            {
                // Differences secondes constantes, donc deux produits
                // complexes par harmonique.
                const float c = amount * 2.0f * pi / 256.0f;
                std::complex<float> rotation(1.0f, 0.0f);
                std::complex<float> step = std::polar(1.0f, c);
                const std::complex<float> stepStep = std::polar(1.0f, 2.0f * c);
                for (int k = 2; k <= count; ++k)
                {
                    rotation *= step;
                    step *= stepStep;
                    const float re = in.re[k] * rotation.real() - in.im[k] * rotation.imag();
                    in.im[k] = in.re[k] * rotation.imag() + in.im[k] * rotation.real();
                    in.re[k] = re;
                }
                return false;
            }
        };

        // FORMANT : l'enveloppe du spectre glisse de 2^amount ; chaque
        // harmonique garde sa phase.
        struct Formant
        {
            static bool spectrum(float amount, const proc::Bins& in, const proc::Bins& out, int count, int limit)
            {
                const float inverse = std::exp2(-amount);
                for (int j = 1; j <= count; ++j)
                {
                    int from = 0;
                    pull(in, static_cast<float>(j) * inverse, limit, out.m[j], from);
                    const bool own = in.m[j] > 0.0f;
                    out.re[j] = in.re[own ? j : from];
                    out.im[j] = in.im[own ? j : from];
                }
                keepEnergy(in, out, count);
                if (amount > 0.0f)
                {
                    const float trim = std::pow(10.0f, -proc::formantTrimDb * amount / 20.0f);
                    for (int j = 1; j <= count; ++j)
                        out.m[j] *= trim;
                }
                return true;
            }

            static float reach(float amount, float wanted) { return wanted * std::exp2(-amount); }
        };

        // FOLD : repli de l'echantillon lu (positif : en triangle, negatif :
        // en sinus).
        struct Fold
        {
            static constexpr float gain = 7.0f; // gain de repli a amount = 1 : 1 + 7 = 8

            static float wave(float amount, float x)
            {
                const float size = std::abs(amount);
                const float driven = x * (1.0f + gain * size);
                // Repli en triangle : neutre tant que le signal reste dans [-1, 1].
                const float t = 0.25f * driven + 0.25f;
                const float folded = 1.0f - 4.0f * std::abs(t - std::floor(t) - 0.5f);
                if (amount > 0.0f)
                    return folded;
                const float sine = std::sin(0.5f * pi * driven);
                return folded + (sine - folded) * std::min(1.0f, size * blendIn);
            }
        };

        // PD : la phase est tordue autour d'un point de cassure. La premiere
        // moitie du cycle est lue jusqu'a la cassure, la seconde apres : un
        // sinus penche vers la scie.
        struct PhaseDistortion
        {
            static constexpr float span = 0.49f; // cassure de 0,5 a 0,01 (ou 0,99)

            static float phase(float amount, float phase, float&)
            {
                const float knee = 0.5f - span * amount;
                return phase < knee ? 0.5f * phase / knee : 0.5f + 0.5f * (phase - knee) / (1.0f - knee);
            }
        };

        // RESO : la table est relue plusieurs fois par cycle, sous une
        // fenetre en dent de scie (positif) ou en triangle (negatif).
        struct Reso
        {
            static constexpr float ratio = 15.0f; // relectures par cycle a amount = 1 : 1 + 15 = 16

            static float phase(float amount, float phase, float& window)
            {
                const float size = std::abs(amount);
                const float shape = amount > 0.0f ? 1.0f - phase : 1.0f - std::abs(2.0f * phase - 1.0f);
                window *= 1.0f + (shape - 1.0f) * std::min(1.0f, size * blendIn);
                const float fast = phase * (1.0f + ratio * size);
                return fast - std::floor(fast);
            }
        };

        // DRIVE : saturation (positif : tanh, negatif : ecretage).
        struct Drive
        {
            static constexpr float gain = 8.0f;     // gain avant tanh a amount = 1
            static constexpr float clipGain = 7.0f; // gain avant ecretage a amount = -1 : 1 + 7 = 8

            static float wave(float amount, float x)
            {
                const float size = std::abs(amount);
                if (amount < 0.0f)
                    return std::clamp(x * (1.0f + clipGain * size), -1.0f, 1.0f);
                const float g = gain * size;
                return g < 1.0e-3f ? x : std::tanh(g * x) / std::tanh(g); // crete gardee a 1
            }
        };
    }

    // Libelle : amount.
    const std::vector<ProcessorEntry>& processorTable()
    {
        static const std::vector<ProcessorEntry> table{
            {{"STRETCH", {"STRETCH"}}, &Stretch::spectrum, &Stretch::reach, nullptr, nullptr},
            {{"SMEAR", {"SMEAR"}}, &Smear::spectrum, nullptr, nullptr, nullptr},
            {{"FORMANT", {"SHIFT"}}, &Formant::spectrum, &Formant::reach, nullptr, nullptr},
            {{"FOLD", {"FOLD"}}, nullptr, nullptr, nullptr, &Fold::wave},
            {{"PD", {"KNEE"}}, nullptr, nullptr, &PhaseDistortion::phase, nullptr},
            {{"RESO", {"RATIO"}}, nullptr, nullptr, &Reso::phase, nullptr},
            {{"DRIVE", {"DRIVE"}}, nullptr, nullptr, nullptr, &Drive::wave},
        };
        return table;
    }
    void proc::powers(float exponent, int count, float* q) { powersOf(exponent, count, q); }
}

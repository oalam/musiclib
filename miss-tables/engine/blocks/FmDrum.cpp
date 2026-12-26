// Machine FM DRUM (ARBITRAGES.md, slice 13.D) : un corps en modulation de
// phase a 3 operateurs (C porteur, A et B modulateurs) balaye en hauteur et
// replie, une couche de bruit et une couche de transitoire filtrees ensemble,
// d'apres la machine du Digitone II (DIGITONE.md, « FM DRUM »). Quatre pages :
// TUNE (source.pitch) en page 1 encodeur A, puis 29 cases. Pas d'enveloppe
// de sortie propre : la machine passe par l'ampli de la voix.

#include "engine/Processor.h"
#include "engine/Source.h"
#include "engine/Wavetable.h"

#include "fx/Svf.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>

namespace misstables
{
    namespace
    {
        constexpr float rate = 48000.0f;
        constexpr float twoPi = 6.2831853f;

        // Rang des cases : la place donne la case (page 1 encodeur B = 1).
        enum Case
        {
            stim = 1, sdep, algo, opc, opab, fdbk, fold,
            ratioA = 8, decA, endA, modA, ratioB, decB, endB, modB,
            hold = 16, dec, phc, body, nrst = 22, nrm,
            nhld = 24, ndec, tran, tlev, base, wdth, gran, nlev
        };

        constexpr int numAlgos = 7;
        constexpr int phaseSteps = 92;     // PH.C : 0 a 90 degres, 91 = libre
        constexpr float lastNotch = 0.996f; // dernier cran d'une course de 0 a 127 : un mode (infini, porte)

        // Formes de OP.C et OP.AB : six series additives fondues de l'une a la
        // suivante (sinus, scie, scie reduite, carre, carre reduit, cloche).
        constexpr int numShapes = 6;

        float shapeAmp(int shape, int k)
        {
            const float fk = static_cast<float>(k);
            switch (shape)
            {
                case 0: return k == 1 ? 1.0f : 0.0f;
                case 1: return k <= 64 ? 1.0f / fk : 0.0f;
                case 2: return k <= 8 ? 1.0f / fk : 0.0f;
                case 3: return k <= 63 && k % 2 == 1 ? 1.0f / fk : 0.0f;
                case 4: return k <= 7 && k % 2 == 1 ? 1.0f / fk : 0.0f;
                default: // cloche : quelques partiels espaces, sans decroissance reguliere
                    switch (k)
                    {
                        case 1: return 1.0f;
                        case 3: return 0.6f;
                        case 4: return 0.3f;
                        case 7: return 0.5f;
                        case 9: return 0.25f;
                        case 11: return 0.35f;
                        case 14: return 0.2f;
                        case 17: return 0.15f;
                        default: return 0.0f;
                    }
            }
        }

        // La table des six formes, calculee une fois, hors de la banque : elle
        // n'entre ni dans la liste TBL ni dans les patchs.
        const Wavetable& shapes()
        {
            static const Wavetable table = []
            {
                constexpr int top = 64;
                std::vector<std::complex<float>> spectrum(static_cast<std::size_t>(numShapes * Wavetable::bins));
                for (int s = 0; s < numShapes; ++s)
                {
                    // Crete du cycle, pour ramener chaque forme a 1.
                    float peak = 0.0f;
                    for (int n = 0; n < Wavetable::size; ++n)
                    {
                        float x = 0.0f;
                        for (int k = 1; k <= top; ++k)
                            if (const float a = shapeAmp(s, k); a != 0.0f)
                                x += a * std::sin(twoPi * static_cast<float>(k * n) / static_cast<float>(Wavetable::size));
                        peak = std::max(peak, std::abs(x));
                    }
                    // x[n] = somme a_k sin(2 pi k n / N)  <=>  X[k] = -i a_k N / 2 (comme les tables d'usine).
                    for (int k = 1; k <= top; ++k)
                        spectrum[static_cast<std::size_t>(s * Wavetable::bins + k)] = {0.0f, -0.5f * static_cast<float>(Wavetable::size) * shapeAmp(s, k) / peak};
                }
                return Wavetable::fromSpectrum(std::move(spectrum), numShapes);
            }();
            return table;
        }

        // Transitoires de synthese (premier lot, ARBITRAGES.md, 13.D) : 8
        // extraits de 1 024 echantillons (21 ms) calcules au lancement, tirage
        // a graine fixe. TRAN fond deux voisins.
        constexpr int numTransients = 8;
        constexpr int transientSize = 1024;

        const std::array<std::array<float, transientSize>, numTransients>& transients()
        {
            static const auto table = []
            {
                std::array<std::array<float, transientSize>, numTransients> t{};
                std::uint32_t seed = 0x7a11d5u;
                const auto noise = [&seed] {
                    seed = seed * 1664525u + 1013904223u;
                    return static_cast<float>(seed >> 8) / 8388608.0f - 1.0f;
                };
                const auto ring = [](float hz, float tau, int n) {
                    const float time = static_cast<float>(n) / rate;
                    return std::sin(twoPi * hz * time) * std::exp(-time / tau);
                };
                const auto burst = [&](std::array<float, transientSize>& x, float seconds) {
                    const int length = std::min(transientSize, static_cast<int>(seconds * rate));
                    for (int n = 0; n < length; ++n)
                    {
                        const float left = 1.0f - static_cast<float>(n) / static_cast<float>(length);
                        x[static_cast<std::size_t>(n)] = noise() * left * left;
                    }
                };
                for (int n = 0; n < transientSize; ++n)
                {
                    const auto i = static_cast<std::size_t>(n);
                    t[0][i] = std::exp(-static_cast<float>(n) / 4.0f);  // clic : une impulsion de 0,1 ms
                    t[1][i] = ring(800.0f, 0.002f, n);                  // impulsion filtree, grave
                    t[2][i] = ring(3500.0f, 0.001f, n);                 // impulsion filtree, aigue
                }
                burst(t[3], 0.002f); // salves de bruit de 2 a 20 ms
                burst(t[4], 0.005f);
                burst(t[5], 0.010f);
                burst(t[6], 0.020f);
                burst(t[7], 0.020f); // la meme duree, assombrie par un passe-bas a 2 kHz
                const float coef = 1.0f - std::exp(-twoPi * 2000.0f / rate);
                float low = 0.0f;
                for (float& x : t[7])
                {
                    low += (x - low) * coef;
                    x = 2.0f * low;
                }
                return t;
            }();
            return table;
        }

        // Par algorithme : ce que B module, qui porte la reinjection, si B
        // gagne la sortie (releve de DIGITONE.md, « Les sept algorithmes »).
        struct Algo
        {
            bool bToA, bToC, fbA, fbB, bOut;
        };
        constexpr std::array<Algo, numAlgos> algos{{
            {false, true, false, true, false},  // 1 : A et B modulent C
            {false, true, true, true, false},   // 2 : les memes, reinjection sur A et B
            {true, true, false, true, false},   // 3 : B module A et C, A module C (lecture moins sure)
            {true, false, false, true, false},  // 4 : chaine B, A, C
            {false, false, false, true, true},  // 5 : A module C, B second porteur
            {false, false, true, false, true},  // 6
            {false, false, true, true, true},   // 7
        }};

        class FmDrumModel final : public SourceModel
        {
        public:
            static constexpr float bodyGain = 0.5f;
            static constexpr float noiseGain = 0.6f; // 0,4 laissait un charley trop bas (ecoute du 2026-12-26)
            static constexpr float transientGain = 0.8f;
            static constexpr float maxIndex = 1.3f;    // dose MOD a fond, en cycles de phase
            static constexpr float maxFeedback = 0.45f; // FDBK a fond, en cycles de phase
            static constexpr float maxSweep = 72.0f;    // SDEP a fond, en demi-tons

            FmDrumModel() : shapes_(shapes()), transients_(transients()), fold_(processorAt(proc::fold)->wave)
            {
                // Un tirage par instance (une par voix) : deux voix ne jouent pas le meme bruit.
                static std::uint32_t instances = 0;
                seed_ = firstSeed + 0x9e3779b9u * instances++;
                reset();
            }

            void reset() override
            {
                phaseA_ = phaseB_ = phaseC_ = 0.0f;
                lastA_ = {};
                lastB_ = {};
                sweep_ = envA_ = envB_ = 0.0f;
                bodyEnv_ = noiseEnv_ = 0.0f;
                bodyHold_ = noiseHold_ = 0;
                transientAt_ = transientSize;
                hp_.reset();
                lp_.reset();
                baseHz_ = topHz_ = -1.0f;
            }

            void render(const Frame& frame, float* out, float* aux, int n) override
            {
                const float* c = frame.cases;
                const float count = static_cast<float>(n);
                if (frame.strike)
                    strike(c);

                // Hauteur : la note, plus le balayage qui retombe vers elle.
                const float hz = 440.0f * std::exp2((frame.note - 69.0f) / 12.0f);
                const float depth = maxSweep * c[sdep];
                const float sweepCoef = decayOf(0.001f * std::pow(500.0f, c[stim]));
                const float sweepEnd = sweep_ * std::pow(sweepCoef, count);
                const float topHz = hz * std::exp2(depth * sweep_ / 12.0f);
                const float stepStart = topHz / rate;
                const float stepSlope = (hz * std::exp2(depth * sweepEnd / 12.0f) / rate - stepStart) / count;
                sweep_ = sweepEnd;

                // Operateurs : rapports comptes par rapport a C.
                const float ra = 0.25f + 15.75f * c[ratioA];
                const float rb = 0.25f + 15.75f * c[ratioB];
                const Algo& al = algos[static_cast<std::size_t>(caseStep(c[algo], numAlgos))];
                const float indexA = maxIndex * c[modA] * c[modA];
                const float indexB = maxIndex * c[modB] * c[modB];
                const float feedback = maxFeedback * c[fdbk] * c[fdbk];
                const float coefA = decayOf(0.005f * std::pow(1000.0f, c[decA]) / 6.9f);
                const float coefB = decayOf(0.005f * std::pow(1000.0f, c[decB]) / 6.9f);
                const float shapeC = c[opc], shapeAB = c[opab];
                const int levelC = Wavetable::levelFor(static_cast<double>(topHz), static_cast<double>(rate));
                const int levelA = Wavetable::levelFor(static_cast<double>(topHz * ra), static_cast<double>(rate));
                const int levelB = Wavetable::levelFor(static_cast<double>(topHz * rb), static_cast<double>(rate));

                // Corps : maintien puis chute ; le dernier cran de DEC est
                // l'infini, celui de HOLD suit la porte.
                const float bodyCoef = c[dec] >= lastNotch ? 1.0f : decayOf(0.01f * std::pow(1000.0f, c[dec]) / 6.9f);
                const bool bodyGated = c[hold] >= lastNotch && frame.gate;
                const float bodyLevel = bodyGain * c[body];
                const float folding = c[fold];
                const float carrierB = al.bOut ? bodyGain * c[modB] : 0.0f;

                // Bruit : du blanc au grain clairseme, anneau par C au choix.
                const float noiseCoef = decayOf(0.005f * std::pow(1000.0f, c[ndec]) / 6.9f);
                const bool noiseGated = c[nhld] >= lastNotch && frame.gate;
                const float chance = std::exp2(-10.0f * c[gran]);
                const float grain = std::min(1.0f / std::sqrt(chance), 8.0f);
                const float noiseLevel = noiseGain * c[nlev];
                const bool ringed = caseStep(c[nrm], 2) == 1;

                // Transitoire : deux voisins fondus.
                const float where = c[tran] * static_cast<float>(numTransients - 1);
                const int first = std::min(static_cast<int>(where), numTransients - 2);
                const float blend = where - static_cast<float>(first);
                const float transientLevel = transientGain * c[tlev];

                // Filtre du bruit et du transitoire : un passe-haut au pied,
                // un passe-bas WDTH octaves plus haut.
                const float baseHz = std::min(20.0f * std::pow(1000.0f, c[base]), 18000.0f);
                const float top = std::min(baseHz * std::exp2(10.0f * c[wdth]), 20000.0f);
                if (baseHz != baseHz_ || top != topHz_)
                {
                    hp_.set(static_cast<double>(baseHz), 0.707, static_cast<double>(rate));
                    lp_.set(static_cast<double>(top), 0.707, static_cast<double>(rate));
                    baseHz_ = baseHz;
                    topHz_ = top;
                }

                for (int s = 0; s < n; ++s)
                {
                    const float step = stepStart + stepSlope * static_cast<float>(s);
                    const float doseA = indexA * (c[endA] + (1.0f - c[endA]) * envA_);
                    const float levelOfB = c[endB] + (1.0f - c[endB]) * envB_;
                    const float doseB = indexB * levelOfB;
                    envA_ *= coefA;
                    envB_ *= coefB;

                    // B, puis A (que B module dans les algorithmes en cascade), puis C.
                    const float b = shapes_.read(levelB, shapeAB, wrap(phaseB_ + (al.fbB ? feedback * 0.5f * (lastB_[0] + lastB_[1]) : 0.0f)));
                    lastB_[1] = lastB_[0];
                    lastB_[0] = b;
                    const float a = shapes_.read(levelA, shapeAB, wrap(phaseA_ + (al.bToA ? doseB * b : 0.0f)
                                                                       + (al.fbA ? feedback * 0.5f * (lastA_[0] + lastA_[1]) : 0.0f)));
                    lastA_[1] = lastA_[0];
                    lastA_[0] = a;
                    const float carrier = shapes_.read(levelC, shapeC, wrap(phaseC_ + doseA * a + (al.bToC ? doseB * b : 0.0f)));
                    phaseA_ = wrap(phaseA_ + step * ra);
                    phaseB_ = wrap(phaseB_ + step * rb);
                    phaseC_ = wrap(phaseC_ + step);

                    // Le repli ne touche que C ; B porteur gagne la sortie a cote.
                    float x = bodyLevel * bodyEnv_ * (folding > 0.0f ? fold_(folding, carrier) : carrier);
                    x += carrierB * levelOfB * b;
                    if (bodyHold_ > 0)
                        --bodyHold_;
                    else if (!bodyGated)
                        bodyEnv_ *= bodyCoef;

                    // Bruit et transitoire, filtres ensemble.
                    float layer = 0.0f;
                    if (noiseLevel > 0.0f && noiseEnv_ > 1.0e-5f)
                    {
                        float w = random() < chance ? grain * (2.0f * random() - 1.0f) : 0.0f;
                        if (ringed)
                            w *= carrier;
                        layer = noiseLevel * noiseEnv_ * w;
                    }
                    if (noiseHold_ > 0)
                        --noiseHold_;
                    else if (!noiseGated)
                        noiseEnv_ *= noiseCoef;
                    if (transientAt_ < transientSize)
                    {
                        const auto at = static_cast<std::size_t>(transientAt_++);
                        const float t0 = transients_[static_cast<std::size_t>(first)][at];
                        layer += transientLevel * (t0 + (transients_[static_cast<std::size_t>(first + 1)][at] - t0) * blend);
                    }
                    x += lp_.lowPass(hp_.highPass(layer));

                    out[s] = x;
                    aux[s] = x;
                }
            }

            static std::unique_ptr<SourceModel> make() { return std::make_unique<FmDrumModel>(); }

        private:
            // La note frappe : enveloppes au sommet, phases a leur depart.
            void strike(const float* c)
            {
                sweep_ = envA_ = envB_ = 1.0f;
                bodyEnv_ = noiseEnv_ = 1.0f;
                bodyHold_ = static_cast<int>(c[hold] * c[hold] * rate);
                noiseHold_ = static_cast<int>(c[nhld] * c[nhld] * rate);
                transientAt_ = 0;
                phaseA_ = phaseB_ = 0.0f;
                lastA_ = {};
                lastB_ = {};
                // PH.C : phase de depart de C en degres ; dernier cran, C court sans remise a zero.
                if (const int degrees = caseStep(c[phc], phaseSteps); degrees < phaseSteps - 1)
                    phaseC_ = static_cast<float>(degrees) / 360.0f;
                // NRST : le bruit repart de la meme graine, « comme un sample ».
                if (caseStep(c[nrst], 2) == 1)
                    seed_ = firstSeed;
            }

            // Coefficient par echantillon d'une chute de constante de temps tau.
            static float decayOf(float tau) { return std::exp(-1.0f / (tau * rate)); }

            static float wrap(float phase)
            {
                phase -= std::floor(phase);
                return phase < 1.0f ? phase : 0.0f;
            }

            float random()
            {
                seed_ = seed_ * 1664525u + 1013904223u;
                return static_cast<float>(seed_ >> 8) / 16777216.0f;
            }

            static constexpr std::uint32_t firstSeed = 0xd7a3c1u;

            const Wavetable& shapes_;
            const std::array<std::array<float, transientSize>, numTransients>& transients_;
            float (*fold_)(float, float);
            fx::Svf hp_, lp_;
            float baseHz_ = -1.0f, topHz_ = -1.0f;
            float phaseA_ = 0.0f, phaseB_ = 0.0f, phaseC_ = 0.0f;
            std::array<float, 2> lastA_{}, lastB_{};
            float sweep_ = 0.0f, envA_ = 0.0f, envB_ = 0.0f;
            float bodyEnv_ = 0.0f, noiseEnv_ = 0.0f;
            int bodyHold_ = 0, noiseHold_ = 0;
            int transientAt_ = transientSize;
            std::uint32_t seed_ = firstSeed;
        };
    }

    float fmDrumShape(float value, float phase)
    {
        phase -= std::floor(phase);
        return shapes().read(4, std::clamp(value, 0.0f, 1.0f), phase < 1.0f ? phase : 0.0f);
    }

    SourceEntry fmDrumEntry()
    {
        constexpr float d = 1.0f / 127.0f;
        constexpr float one = 0.75f / 15.75f; // rapport 1.00 sur la course de 0.25 a 16
        BlockInfo info{"FM DRUM", {}, {
            {"stim", "STIM", "Sweep Time", 0.0f, 127.0f, 64.0f * d, 0, 1, 1},
            {"sdep", "SDEP", "Sweep Depth", 0.0f, 127.0f, 64.0f * d, 0, 1, 2},
            {"algo", "ALGO", "Algorithm", 1.0f, 7.0f, 0.0f, numAlgos, 1, 3},
            {"opc", "OP.C", "Operator C Wave", 0.0f, 127.0f, 0.0f, 0, 1, 4},
            {"opab", "OP.AB", "Operator AB Wave", 0.0f, 127.0f, 0.0f, 0, 1, 5},
            {"fdbk", "FDBK", "Feedback", 0.0f, 127.0f, 0.0f, 0, 1, 6},
            {"fold", "FOLD", "Fold", 0.0f, 127.0f, 0.0f, 0, 1, 7},
            {"ratioa", "RATIO", "Ratio A", 0.25f, 16.0f, one, 0, 2, 0, 2},
            {"deca", "DEC", "Decay A", 0.0f, 127.0f, 48.0f * d, 0, 2, 1},
            {"enda", "END", "End A", 0.0f, 127.0f, 0.0f, 0, 2, 2},
            {"moda", "MOD", "Mod A", 0.0f, 127.0f, 0.0f, 0, 2, 3},
            {"ratiob", "RATIO", "Ratio B", 0.25f, 16.0f, one, 0, 2, 4, 2},
            {"decb", "DEC", "Decay B", 0.0f, 127.0f, 48.0f * d, 0, 2, 5},
            {"endb", "END", "End B", 0.0f, 127.0f, 0.0f, 0, 2, 6},
            {"modb", "MOD", "Mod B", 0.0f, 127.0f, 0.0f, 0, 2, 7},
            {"hold", "HOLD", "Body Hold", 0.0f, 127.0f, 0.0f, 0, 3, 0},
            {"dec", "DEC", "Body Decay", 0.0f, 127.0f, 1.0f, 0, 3, 1},
            {"phc", "PH.C", "Phase C", 0.0f, 91.0f, 0.0f, phaseSteps, 3, 2},
            {"body", "LEV", "Body Level", 0.0f, 127.0f, 100.0f * d, 0, 3, 3},
            {"nrst", "NRST", "Noise Reset", 0.0f, 1.0f, 0.0f, 2, 3, 6},
            {"nrm", "NRM", "Noise Ring Mod", 0.0f, 1.0f, 0.0f, 2, 3, 7},
            {"nhld", "NHLD", "Noise Hold", 0.0f, 127.0f, 0.0f, 0, 4, 0},
            {"ndec", "NDEC", "Noise Decay", 0.0f, 127.0f, 56.0f * d, 0, 4, 1},
            {"tran", "TRAN", "Drum Transient", 0.0f, 127.0f, 0.0f, 0, 4, 2},
            {"tlev", "TLEV", "Transient Level", 0.0f, 127.0f, 0.0f, 0, 4, 3},
            {"base", "BASE", "Filter Base", 0.0f, 127.0f, 0.0f, 0, 4, 4},
            {"wdth", "WDTH", "Filter Width", 0.0f, 127.0f, 1.0f, 0, 4, 5},
            {"gran", "GRAN", "Noise Grain", 0.0f, 127.0f, 0.0f, 0, 4, 6},
            {"nlev", "NLEV", "Noise Level", 0.0f, 127.0f, 0.0f, 0, 4, 7},
        }};
        return {std::move(info), &FmDrumModel::make};
    }
}

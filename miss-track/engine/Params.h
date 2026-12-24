#pragma once

#include "fx/Chorus.h"
#include "fx/Comb.h"
#include "fx/Delay.h"
#include "fx/Duck.h"
#include "fx/Flanger.h"
#include "fx/Gate.h"
#include "fx/Noise.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace misstrack
{

/** Les parametres d'effet (SPEC.md, « Slice 3 » et « Slice 10 »). Les 8 premiers ont le
    rang du gabarit par defaut : le parametre i sur l'encodeur i. Depuis la slice 10, chaque scene
    porte son gabarit et peut ranger les parametres autrement sur ses 8 cases. */
namespace param
{
    enum Index { filt = 0, dly, frz, rtrg, spd, kill, lofi, rev, gate, gate2, duck, duck2, drop, comb, comb2, lfo, lfo2, rtrg2, scat, scat2, gain, noise, noise2, flng, flng2, chor, chor2, rise, grain, grain2, count };

    inline constexpr std::array<const char*, count> names { "FILT", "DLY", "FRZ", "RTRG", "SPD", "KILL", "LOFI", "REV",
                                                            "GATE", "GATE2", "DUCK", "DUCK2", "DROP", "COMB", "COMB2", "LFO", "LFO2",
                                                            "RTRG2", "SCAT", "SCAT2", "GAIN", "NOISE", "NOISE2", "FLNG", "FLNG2", "CHOR", "CHOR2", "RISE", "GRAIN", "GRAIN2" };
    inline constexpr std::array<bool, count> bipolar { true, false, false, false, true, false, false, false,
                                                       false, false, false, false, false, false, false, true, false,
                                                       false, false, false, true, false, false, false, false, false, false, true, false, false };
    /** Second parametre d'un effet (SPEC.md, « Slice 10 », 10.D) : il regle l'effet, il ne le
        met pas en circuit et ne lui donne pas sa place dans la chaine. */
    inline constexpr std::array<bool, count> second { false, false, false, false, false, false, false, false,
                                                      false, true, false, true, false, false, true, false, true,
                                                      true, false, true, false, false, true, false, true, false, true, true, false, true };

    /** Principal d'un second parametre (GATE pour GATE2), ou `none`. Un second ne se propose dans
        la liste de choix d'une case que si son principal est dans le gabarit (essai du 2026-12-10). */
    constexpr int principal (int index) noexcept
    {
        switch (index)
        {
            case 9: return 8;    // GATE2 : GATE
            case 11: return 10;  // DUCK2 : DUCK
            case 14: return 13;  // COMB2 : COMB
            case 16: return 15;  // LFO2 : LFO
            case 17: return 3;   // RTRG2 : RTRG
            case 19: return 18;  // SCAT2 : SCAT
            case 22: return 21;  // NOISE2 : NOISE
            case 24: return 23;  // FLNG2 : FLNG
            case 26: return 25;  // CHOR2 : CHOR
            case 27: return 1;   // RISE : DLY
            case 29: return 28;  // GRAIN2 : GRAIN
            default: return -1;
        }
    }

    inline constexpr int course = 1024; // pas bruts de la MK2 pour la course entiere : 1 tour

    inline constexpr int cases = 8; // encodeurs d'effet : les cases d'un gabarit
    inline constexpr int none = -1; // case vide

    /** Gabarit : le parametre tenu par chacune des 8 cases, ou `none`. */
    using Cases = std::array<std::int8_t, cases>;
    /** Gabarit par defaut (revu le 2026-12-10) : FILT en case 1, les 7 autres cases vides. */
    inline constexpr Cases defaultCases { filt, none, none, none, none, none, none, none };
    /** Gabarit par defaut jusqu'a la v0.23.0 : celui des projets ecrits avant la slice 10, sans gabarit. */
    inline constexpr Cases legacyCases { filt, dly, frz, rtrg, spd, kill, lofi, rev };

    /** Etage de la chaine (SPEC.md, « Slice 10 »). La lecture de la boucle passe en
        tete et le delay puis la reverb en fin, quelle que soit la case ; seuls les
        inserts se rangent dans l'ordre des cases. Le LFO n'est pas dans la chaine (`control`) :
        il deplace la valeur d'un autre parametre. */
    enum class Stage { read, insert, tail, control };
    inline constexpr std::array<Stage, count> stage { Stage::insert, Stage::tail, Stage::tail, Stage::read,
                                                      Stage::read, Stage::insert, Stage::insert, Stage::tail,
                                                      Stage::insert, Stage::insert, Stage::insert, Stage::insert,
                                                      Stage::insert, Stage::insert, Stage::insert,
                                                      Stage::control, Stage::control,
                                                      Stage::read, Stage::read, Stage::read, Stage::tail,
                                                      Stage::insert, Stage::insert,
                                                      Stage::insert, Stage::insert,
                                                      Stage::insert, Stage::insert,
                                                      Stage::tail,
                                                      Stage::read, Stage::read };
    inline constexpr int inserts = 10;
    /** Inserts dans l'ordre de la chaine, designes par leur parametre principal. */
    using Order = std::array<std::int8_t, inserts>;
    /** Ordre hors gabarit : LOFI, FILT, KILL (l'ordre fixe du moteur jusqu'a la v0.18.0), puis ceux du lot 1, puis NOISE, FLNG et CHOR. */
    inline constexpr Order legacyOrder { lofi, filt, kill, gate, duck, drop, comb, noise, flng, chor };

    inline constexpr float deadZone = 0.04f; // zone neutre au centre des bipolaires, en part de la course

    // Les crans et les plages d'un effet vivent avec lui dans `libs/fx` (slice 7.A de miss-tables,
    // effets partages avec le synthe) ; les noms ci-dessous y renvoient.
    // Crans des seconds parametres du lot 1.
    inline constexpr int gateDivisions = fx::gate::divisions; // GATE2
    inline constexpr auto& gateTicks = fx::gate::ticks;       // 1/4, 3/16, 1/8, 1/8 ternaire, 1/16 de mesure
    inline constexpr auto& gateNames = fx::gate::names;
    inline constexpr double gateOpen = fx::gate::open; // part de la division ou la porte est ouverte (essai du 2026-12-10 : la moitie ne coupait que des queues)
    inline constexpr double gainDb = 12.0;   // GAIN : de - 12 a + 12 dB, avant le limiteur
    inline constexpr int combNotes = fx::comb::notes;   // COMB2 : de do 2 a do 5 par demi-tons
    inline constexpr double combLowHz = fx::comb::lowHz; // do 2
    inline constexpr double duckFastMs = fx::duck::fastMs, duckSlowMs = fx::duck::slowMs; // DUCK2 : temps de retour

    // NOISE (SPEC.md, « NOISE, FLNG, CHOR », 10.J) : souffle ajoute a la boucle, a la place de sa case.
    // NOISE est la position de la variation (0 : hors circuit), NOISE2 sa forme ; le mouvement vient
    // du fader, de la main ou d'un LFO place apres. Le niveau est au menu FX (NOISE LVL).
    enum NoiseType { noiseWhite = fx::noise::white, noisePink = fx::noise::pink, noiseUp = fx::noise::up, noiseDown = fx::noise::down,
                     noiseHigh = fx::noise::high, noiseBand = fx::noise::band, noiseCrush = fx::noise::crush, noiseDust = fx::noise::dust,
                     noiseTypes = fx::noise::types }; // NOISE2
    inline constexpr auto& noiseNames = fx::noise::names;
    inline constexpr float noisePeak = fx::noise::peak;                                         // NOISE LVL a 100 % : - 6 dBFS en crete
    inline constexpr double noiseLowHz = fx::noise::lowHz, noiseHighHz = fx::noise::highHz;     // course de la coupure (UP, DOWN, HP)
    inline constexpr double noiseBandHighHz = fx::noise::bandHighHz;                            // BP : de 200 Hz a 8 kHz
    inline constexpr double noiseRiseDb = fx::noise::riseDb;                                    // formes filtrees : le niveau monte de - 18 dB a 0 dB
    inline constexpr float noiseFadeIn = fx::noise::fadeIn;                                     // debut de course : le souffle entre sans saut
    inline constexpr double noiseCrushLowHz = fx::noise::crushLowHz;                            // CRSH : cadence des paliers, de 200 Hz a celle des echantillons
    inline constexpr double noiseDustLow = fx::noise::dustLow;                                  // DUST : part des echantillons qui claquent, de 0,05 % a tous

    // FLNG (SPEC.md, « NOISE, FLNG, CHOR », 10.K) : flanger dont le retard balaie en triangle, cale sur
    // l'origine des rampes. FLNG dose le signal retarde et la reinjection, FLNG2 la duree d'un balayage.
    inline constexpr int flngRates = fx::flanger::rates; // FLNG2 : un aller-retour en 8, 4, 2, 1 mesures, puis 1/2, 1/4 de mesure
    inline constexpr auto& flngTicks = fx::flanger::ticks;
    inline constexpr auto& flngNames = fx::flanger::names;
    inline constexpr double flngLongMs = fx::flanger::longMs, flngShortMs = fx::flanger::shortMs; // retard a l'origine, et a la moitie du balayage
    inline constexpr float flngMix = fx::flanger::mix;                                            // FLNG a fond : moitie sec, moitie retarde

    /** Avancee du balayage de FLNG, de 0 (retard long, a l'origine et a la fin) a 1 (retard court, a
        la moitie), pour `tick` tics comptes depuis l'origine et un balayage de `period` tics. */
    inline double flngSweep (double tick, int period) noexcept { return fx::flanger::sweep (tick, period); }
    /** Retard de FLNG, en ms, pour une avancee `x` du balayage : de 6 a 0,3 ms en parts egales d'octave. */
    inline double flngDelayMs (double x) noexcept { return fx::flanger::delayMs (x); }

    // CHOR (SPEC.md, « NOISE, FLNG, CHOR », 10.L) : deux voix retardees autour de 12 ms, modulees en
    // quadrature, le canal droit decale d'un quart de tour ; au-dessus de 150 Hz seulement. CHOR dose
    // la part des voix et la profondeur, CHOR2 la vitesse, libre (pas de clock).
    inline constexpr double chorCenterMs = fx::chorus::centerMs, chorDepthMs = fx::chorus::depthMs; // retard des voix : 12 ms, plus ou moins 4 ms a fond
    inline constexpr float chorMix = fx::chorus::mix;                                               // CHOR a fond : moitie sec, moitie voix
    inline constexpr double chorSlowHz = fx::chorus::slowHz, chorFastHz = fx::chorus::fastHz;       // CHOR2
    inline constexpr double chorLowHz = fx::chorus::lowHz;                                          // en dessous, le grave reste sec
    /** Vitesse de la modulation de CHOR, en Hz, pour la valeur de CHOR2 (de 0 a 1). */
    inline double chorHz (double value) noexcept { return fx::chorus::hz (value); }

    // RISE (SPEC.md, « Lot 3 », 10.F) : second de DLY. Hauteur ajoutee a chaque tour de la reinjection du
    // delay, par demi-tons, de - 12 a + 12 ; au centre, hors circuit. Le premier echo sort a la hauteur
    // de la boucle, le suivant un cran plus loin, et ainsi de suite ; un fragment gele par FRZ monte ou
    // descend sans fin.
    inline constexpr int riseSemitones = fx::delay::riseSemitones;
    /** Demi-tons ajoutes par tour pour la valeur de RISE (de -1 a 1) ; 0 : hors circuit. */
    inline int riseSteps (float value) noexcept { return fx::delay::riseSteps (value); }

    // GRAIN (SPEC.md, « Lot 3 », 10.F) : la boucle se dissout en une nappe de grains figee au point
    // qui jouait quand GRAIN a quitte 0 (cf. GrainCloud). GRAIN dose le fondu, GRAIN2 la taille des grains.
    inline constexpr double grainShortMs = 20.0, grainLongMs = 250.0; // GRAIN2
    /** Taille d'un grain, en ms, pour la valeur de GRAIN2 (de 0 a 1), en parts egales d'octave. */
    inline double grainMs (double value) noexcept { return grainShortMs * std::pow (grainLongMs / grainShortMs, value); }

    // LFO (SPEC.md, « Slice 10 », 10.H) : il module le parametre de la case placee juste avant la sienne.
    inline constexpr int lfoRates = 8; // LFO2 : periode de 8, 4, 2, 1 mesures, puis 1/2, 1/4, 1/8, 1/16 de mesure
    inline constexpr std::array<int, lfoRates> lfoTicks { 768, 384, 192, 96, 48, 24, 12, 6 };
    inline constexpr std::array<const char*, lfoRates> lfoNames { "8B", "4B", "2B", "1B", "1/2", "1/4", "1/8", "1/16" };
    inline constexpr int lfoReach = course / 2; // profondeur a fond : la cible bouge de la moitie de sa course de chaque cote
    enum LfoWave { lfoTri = 0, lfoSaw, lfoSqr, lfoRnd, lfoWaves };
    inline constexpr double lfoSawReturn = 0.125; // part de la periode que `SAW` prend pour revenir a son depart

    /** Forme du LFO, de -1 a 1, a la position `tick` de la clock pour une periode de `period` tics.
        `TRI` part de 0 et monte ; `SAW` descend de 1 a -1, puis
        revient sans saut (retour adouci) ; `SQR` : 1 puis -1 ; `RND` : une
        valeur par periode, tenue, la meme pour une meme periode du pattern. */
    inline float lfoShape (int wave, double tick, int period) noexcept
    {
        const double turns = tick / (double) period;
        const double whole = std::floor (turns);
        const double p = turns - whole;
        switch (wave)
        {
            case lfoSaw:
            {
                // Retour adouci (SPEC.md, question 31) : la rampe ne revient pas a son depart en
                // un echantillon. La premiere periode descend de 1 a -1 sur toute sa duree ; les
                // suivantes remontent de -1 a 1 sur leur premier huitieme, puis redescendent sur
                // le reste : le bout de la rampe tombe toujours sur la fin de la periode.
                if (whole < 1.0)
                    return (float) (1.0 - 2.0 * p);
                return p < lfoSawReturn ? (float) (-1.0 + 2.0 * p / lfoSawReturn)
                                        : (float) (1.0 - 2.0 * (p - lfoSawReturn) / (1.0 - lfoSawReturn));
            }
            case lfoSqr: return p < 0.5 ? 1.0f : -1.0f;
            case lfoRnd:
            {
                auto h = (std::uint32_t) (std::int64_t) whole * 2654435761u + (std::uint32_t) period * 40503u;
                h ^= h >> 15;
                h *= 2246822519u;
                h ^= h >> 13;
                return (float) (h >> 8) / 8388607.5f - 1.0f; // 24 bits, de -1 a 1
            }
            default: return (float) (p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0));
        }
    }

    // Lot 2 (SPEC.md, « Slice 10 », 10.E).
    inline constexpr double retrigDropSemitones = 24.0; // RTRG2 a fond : la derniere repetition 2 octaves sous la premiere
    /** Mode ROLL de RTRG : duree du cycle en mesures pour la valeur de RTRG (de 0 a 1) ; 0 : hors circuit.
        Trois crans egaux : 4, 2, 1 mesures. */
    constexpr int rollBars (float value) noexcept
    {
        return value <= 0.0f ? 0 : (value <= 1.0f / 3.0f ? 4 : (value <= 2.0f / 3.0f ? 2 : 1));
    }

    /** Neutre, en pas bruts : la valeur d'un parametre hors gabarit, et celle du lancement.
        Bipolaires : le centre (GAIN : 0 dB). GATE2 : 3/16 de mesure (milieu du cran 1, 1024 * 1,5 / 5 = 307).
        DUCK2 : 150 ms (1024 * ln (150 / 60) / ln (10) = 407). COMB2 : fa 2, 5 demi-tons
        au-dessus du do 2 (milieu du cran 5, 1024 * 5,5 / 37 = 152). LFO : le centre, hors
        circuit. LFO2 : 1 mesure (milieu du cran 3, 1024 * 3,5 / 8 = 448). NOISE2 : UP (milieu du
        cran 2, 1024 * 2,5 / 8 = 320). FLNG2 : 4 mesures (milieu du cran 1, 1024 * 1,5 / 6 = 256).
        CHOR2 : 0,6 Hz (1024 * ln (0,6 / 0,1) / ln (50) = 469). RISE : le centre, hors circuit.
        GRAIN2 : 80 ms (1024 * ln (80 / 20) / ln (12,5) = 562). */
    inline constexpr std::array<int, count> neutrals { course / 2, 0, 0, 0, course / 2, 0, 0, 0, 0, 307, 0, 407, 0, 0, 152,
                                                       course / 2, 448, 0, 0, 0, course / 2, 0, 320, 0, 256, 0, 469, course / 2, 0, 562 };
    constexpr int neutral (int index) noexcept { return neutrals[(std::size_t) index]; }

    /** Cran d'une valeur de 0 a 1 dans une liste de `n` crans egaux. */
    constexpr int notch (float value, int n) noexcept
    {
        const int i = (int) (value * (float) n);
        return i < 0 ? 0 : (i >= n ? n - 1 : i);
    }

    /** Valeur jouee : de 0 a 1, ou de -1 a 1 pour un bipolaire, 0 dans la zone neutre. */
    inline float value (int index, float raw) noexcept
    {
        if (! bipolar[(std::size_t) index])
            return raw / (float) course;
        const float x = (raw - (float) (course / 2)) / (float) (course / 2);
        const float a = std::abs (x);
        if (a <= deadZone)
            return 0.0f;
        return std::copysign ((a - deadZone) / (1.0f - deadZone), x);
    }
}

namespace param
{
    inline float value (int index, int raw) noexcept { return value (index, (float) raw); }

    /** Valeur montree en texte a la place de la barre (GATE2 : `1/8T` ; COMB2 : `F2`, `A#2` ; LFO2 : `2B`, `1/4` ; NOISE2 : `UP` ; FLNG2 : `4B` ; CHOR2 : `0.6HZ` ; RISE : `+7` ; GRAIN2 : `80MS` ;
        RTRG en mode ROLL, `roll` : la duree du cycle, `4B`). Rend faux pour un parametre qui garde sa barre. */
    inline bool valueText (int index, float value, char* out, std::size_t size, bool roll = false) noexcept
    {
        if (index == rtrg && roll && rollBars (value) > 0)
        {
            std::snprintf (out, size, "%dB", rollBars (value));
            return true;
        }
        if (index == gate2)
        {
            std::snprintf (out, size, "%s", gateNames[(std::size_t) notch (value, gateDivisions)]);
            return true;
        }
        if (index == lfo2)
        {
            std::snprintf (out, size, "%s", lfoNames[(std::size_t) notch (value, lfoRates)]);
            return true;
        }
        if (index == noise2)
        {
            std::snprintf (out, size, "%s", noiseNames[(std::size_t) notch (value, noiseTypes)]);
            return true;
        }
        if (index == flng2)
        {
            std::snprintf (out, size, "%s", flngNames[(std::size_t) notch (value, flngRates)]);
            return true;
        }
        if (index == chor2)
        {
            std::snprintf (out, size, "%.1fHZ", chorHz (value));
            return true;
        }
        if (index == grain2)
        {
            std::snprintf (out, size, "%dMS", (int) std::lround (grainMs (value)));
            return true;
        }
        if (index == rise)
        {
            const int steps = riseSteps (value);
            std::snprintf (out, size, steps == 0 ? "0" : "%+d", steps);
            return true;
        }
        if (index == comb2)
        {
            constexpr std::array<const char*, 12> notes { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const int n = notch (value, combNotes);
            std::snprintf (out, size, "%s%d", notes[(std::size_t) (n % 12)], 2 + n / 12);
            return true;
        }
        return false;
    }
}

using ParamValues = std::array<float, param::count>;

} // namespace misstrack

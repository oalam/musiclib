#pragma once

#include "engine/Config.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

// Parametres declares par nom (SPEC.md, « Identite des parametres »). Le nom
// est l'identifiant stable : les patchs le citent. L'indice sert au moteur
// seulement, il ne sort jamais d'un processus.
namespace misstables
{
    struct ParamInfo
    {
        std::string name;
        float min;
        float max;
        float def;
        bool continuous; // faux : hors des scenes, pas d'interpolation, pas destination d'une route
        std::vector<std::string> values{}; // noms des valeurs 0, 1, 2... d'un parametre a choix
        // Vrai : valeur en Hz, modulee en octaves. Une route y multiplie au lieu
        // d'ajouter ; sa plage est le nombre d'octaves entre min et max.
        bool octaves = false;
        // Nom long, en anglais comme sur le Digitone (« Amp Release ») : celui
        // que le bandeau ecrit quand l'encodeur tourne (ARBITRAGES.md, slice
        // 14.A, point 4). Vide pour les cases de la source, nommees par leur
        // modele.
        std::string title{};
    };

    namespace op
    {
        enum Param { ratio, detune, level, pan, table, position, attack, decay, sustain, release, phase, toFilter2, morph, proc1Type, proc1Amount, proc2Type, proc2Amount, pitch, count };
        enum Morph { morphMix, morphSpec }; // opN.morph (SPEC.md, slice 5.B)
    }

    // Valeurs de opN.phase (SPEC.md, « Phase a la note »).
    inline constexpr float phaseReset = 0.0f;
    inline constexpr float phaseFree = 1.0f;

    namespace env
    {
        enum Param { attack, decay, sustain, release, count };
    }

    namespace lfo
    {
        enum Param { speed, mult, shape, mode, fade, phase, count };
        enum Shape { sine, triangle, ramp, saw, square, random, step, shapeCount };
        // Forme a pas (SPEC.md, slice 11) : la liste « steps » du patch, 64 pas
        // au plus, ecrits en demi-tons ; le LFO sort pas / stepSpan.
        inline constexpr int maxSteps = 64;
        inline constexpr float stepSpan = 24.0f;
        // Rangs des pas pour leur edition en jeu (slice 11.B), hors de la
        // table des parametres : lengthId(l) pour le nombre de pas du LFO
        // l + 1 (1 a maxSteps), stepId(l, i) pour son pas i, en demi-tons.
        inline constexpr int stepIds = numLfos * (1 + maxSteps);
        constexpr int lengthId(int l) { return l; }
        constexpr int stepId(int l, int i) { return numLfos + l * maxSteps + i; }
        constexpr bool isLength(int id) { return id >= 0 && id < numLfos; }
        constexpr int lfoOfStep(int id) { return isLength(id) ? id : (id - numLfos) / maxSteps; }
        constexpr int indexOfStep(int id) { return (id - numLfos) % maxSteps; } // pour un rang stepId
        enum Mode { fre, trg, hld, one, hlf, modeCount };

        // lfoN.mult : 12 multiplicateurs cales sur le tempo (BPM1 a BPM2K),
        // puis les 12 memes sur la base fixe de 120 BPM (FIX1 a FIX2K).
        inline constexpr int multSteps = 12; // x1, x2, x4 ... x2048
        inline constexpr int multCount = 2 * multSteps;
        inline constexpr double fixedTempo = 120.0;

        // Vitesse en Hz, a la maniere d'Elektron : speed x mult = 128 donne
        // un cycle par mesure de 4 temps ; speed negatif = a l'envers.
        constexpr double hertz(float speed, int mult, double tempo)
        {
            const bool synced = mult < multSteps;
            const double factor = static_cast<double>(1 << (mult % multSteps));
            return static_cast<double>(speed) * factor / 128.0 * (synced ? tempo : fixedTempo) / 240.0;
        }

        // Duree du fondu pour une valeur de lfoN.fade : fade au carre x 10 s.
        constexpr double fadeSeconds(float fade) { return static_cast<double>(fade) * static_cast<double>(fade) * 10.0; }
    }

    // Filtres (SPEC.md, « Filtres : slice 4 »). Les deux filtres d'une voix
    // choisissent dans la meme liste de types.
    namespace flt
    {
        enum Param { type, cutoff, res, drive, morph, env, key, count };
        enum Type
        {
            off,    // le signal passe tel quel
            ldr24,  // ladder 24 dB, grave non compense
            fat12,  // ladder 12 dB, grave compense
            fat24,  // ladder 24 dB, grave compense
            ms20lp,
            ms20hp,
            // Tri-Pole de sst-filters : pas de passe-bas exploitable (mesure du
            // 2026-12-23), LP 3-Ler est renvoye a la slice 4.B.
            bp3ler,
            hp3ler,
            svfBand,  // etat variable : morph passe-bas, passe-bande, passe-haut
            svfNotch, // etat variable : morph passe-bas, notch, passe-haut
            lp1pole,  // 6 dB, sans resonance
            lp8pole,  // 48 dB : deux 24 dB a la suite
            lp3ler,   // 18 dB (Legacy Ladder de sst-filters, pas le circuit Threeler)
            ldr12,    // ladder 12 dB, grave non compense
            lpStn,    // Steiner 12 dB : resonance ecretee, jusqu'a l'auto-oscillation
            bpStn,
            hpStn,
            lpGate, // passe-bas dont le cutoff ouvre aussi le niveau
            vowel,  // 3 formants ; morph parcourt A E I O U
            // Hors Hydrasynth (slice 4.C), tous de sst-filters.
            diode24, // diode ladder
            diode12,
            combPos, // peigne : cutoff = hauteur, res = reinjection, morph = part du retarde
            combNeg,
            snh,     // echantillonneur-bloqueur : cutoff = cadence
            lpCWarp, // cutoff warp, 2 etages tanh
            bpCWarp,
            lpRWarp, // resonance warp, 2 etages tanh
            bpRWarp,
            allpass,
            typeCount
        };
        enum Routing { series, parallel };
        enum BwRouting { bwPre, bwPost }; // filter.bw (slice 24.D)

        inline constexpr float minHz = 20.0f;
        inline constexpr float maxHz = 20000.0f;
        // filterN.env a 1 : l'enveloppe 1 ouvre de toute la plage (10 octaves).
        inline constexpr float envSemitones = 119.59f; // 12 x log2(20 000 / 20)
        // filterN.key a 1 : le cutoff suit la note, centre sur le do 4 (note 60).
        inline constexpr int keyCentre = 60;
    }

    // Jeu (SPEC.md, slice 6.B). MONO : une voix, chaque note relance les
    // enveloppes. LEGATO : une voix, une note liee a la precedente glisse
    // vers sa hauteur sans relancer les enveloppes.
    namespace voice
    {
        enum Mode { poly, mono, legato, modeCount };
    }

    // Resonateur par voix, apres les filtres (SPEC.md, slice 6.D). Les valeurs
    // de resonator.type viennent de resonatorTable() (slice 6.F.2) ; cette
    // enumeration les nomme pour les essais et suit l'ordre de la table.
    namespace reso
    {
        enum Type { off, modal, string, sympa, sympaQ, fm, stringRev, typeCount }; // les modeles de Rings, dans l'ordre de resonatorTable()
    }

    // Source par voix, a cote des operateurs (SPEC.md, slice 6.E). Les valeurs
    // de source.model viennent de sourceTable() (slice 6.F.1) ; cette
    // enumeration les nomme pour les essais et suit l'ordre de la table.
    namespace src
    {
        enum Model { off, kick, snare, hat, grain, swarm, speech, noise, particle,
                     chord, additive, pluckedString, modal, fm6a, fm6b, fm6c, chiptune, stringMachine, swarmer, fmDrum, modelCount };
    }

    // Effets de la partie (SPEC.md, slice 7.B) : 8 cases, une case = un effet
    // (fxN.type) et son niveau (fxN.value), 0 pour hors circuit. Les valeurs
    // de fxN.type viennent de effectTable() ; cette enumeration les nomme et
    // suit l'ordre de la table. Les autres reglages d'un effet sont hors case
    // (ARBITRAGES.md, slice 26) : les anciens seconds (COMB2, DIST2...) sont
    // devenus fx.comb.note, fx.dist.type...
    namespace efx
    {
        enum Param { type, value, count };
        enum Type { off, filt, kill, lofi, comb, chor, noise, gain, dly, rev, dist,
                    gate, drop, flng, // 7.D : effets cales sur la clock
                    lfo,              // 7.E : LFO de case, module la case d'avant
                    clip, eq, typeCount }; // 31 : ecreteur a seuil, egaliseur a trois bandes
        // Filtre de DIST (slice 7.F.2) : sa place (fx.dist.filter) et sa forme (fx.dist.shape).
        enum DistFilter { filterOff, filterPre, filterPost, distFilterCount };
        enum DistShape { shapeLow, shapeBand, shapeHigh, distShapeCount };
        inline constexpr int cases = 8;
        // Chaine d'effets par defaut (ARBITRAGES.md, slice 30) : l'effet que
        // porte chaque case d'un patch qui ne la cite pas, a 0 (hors
        // circuit). Rangee dans l'ordre du signal depuis la slice 31 : les
        // inserts a gauche, les envois au bus (CHOR, DLY, REV, pris apres
        // les inserts quelle que soit leur case) a droite, GAIN en dernier.
        // FILT n'y est plus : il double la page FILTER de la voix et le
        // filtre de DIST ; il se pose en changeant le type d'une case.
        // Avant elle : DIST CHOR DLY REV FILT LOFI COMB GAIN.
        inline constexpr std::array<int, cases> chain{dist, lofi, eq, clip, chor, dly, rev, gain};
        // Pose la chaine dans les cases non citees. `types` : le type de
        // chaque case, celui du patch pour une case citee ; `cited` : vrai si
        // le patch cite la case. Un effet ne se pose qu'une fois : une case
        // dont l'effet de chaine est deja pris prend le premier effet de la
        // chaine encore absent, sinon le premier type absent dans l'ordre des
        // rangs.
        void fillChain(std::array<int, cases>& types, const std::array<bool, cases>& cited);
    }

    // Accent : une note dont la velocite atteint accent.threshold est
    // accentuee. accent.amount regle ensemble les trois effets ci-dessous.
    namespace accent
    {
        inline constexpr float gainDb = 2.0f;          // niveau en plus a amount = 1
        inline constexpr float filterSemitones = 24.0f; // ouverture en plus par l'enveloppe 1, sur les deux filtres
        inline constexpr float decayCut = 0.75f;        // part retiree a la chute de l'enveloppe 1
        inline constexpr float defaultThreshold = 100.0f / 127.0f;
    }

    namespace param
    {
        inline constexpr int perOp = op::count;
        inline constexpr int ampAttack = numOps * perOp;
        inline constexpr int ampDecay = ampAttack + 1;
        inline constexpr int ampSustain = ampAttack + 2;
        inline constexpr int ampRelease = ampAttack + 3;
        inline constexpr int ampLevel = ampAttack + 4;
        inline constexpr int matrixPosition = ampAttack + 5;
        inline constexpr int voicePitch = ampAttack + 6;
        inline constexpr int envFirst = voicePitch + 1;
        inline constexpr int lfoFirst = envFirst + numEnvs * env::count;
        inline constexpr int macroFirst = lfoFirst + numLfos * lfo::count;
        inline constexpr int routeFirst = macroFirst + numMacros; // profondeur des 32 routes
        inline constexpr int filterFirst = routeFirst + numRoutes;
        inline constexpr int filterRouting = filterFirst + numFilters * flt::count;
        // Jeu a une voix et accent (SPEC.md, slice 6.B).
        inline constexpr int voiceMode = filterRouting + 1;
        inline constexpr int voiceGlide = voiceMode + 1;
        inline constexpr int accentThreshold = voiceMode + 2;
        inline constexpr int accentAmount = voiceMode + 3;
        // Resonateur par voix (SPEC.md, slice 6.D).
        inline constexpr int resoType = accentAmount + 1;
        inline constexpr int resoPitch = resoType + 1;
        inline constexpr int resoStructure = resoType + 2;
        inline constexpr int resoBrightness = resoType + 3;
        inline constexpr int resoDamping = resoType + 4;
        inline constexpr int resoPosition = resoType + 5;
        inline constexpr int resoMix = resoType + 6;
        // Source par voix (SPEC.md, slice 6.E) : modele, hauteur, 32 cases de
        // reglage (ARBITRAGES.md, slice 13.A), niveau. Les cases 1 a 4 gardent
        // leurs noms de Plaits ; les suivantes s'appellent source.m5 a
        // source.m32. Le modele en service nomme les cases dont il se sert.
        inline constexpr int srcModel = resoMix + 1;
        inline constexpr int srcPitch = srcModel + 1;
        inline constexpr int srcCaseFirst = srcModel + 2;
        inline constexpr int srcHarmonics = srcCaseFirst;
        inline constexpr int srcTimbre = srcCaseFirst + 1;
        inline constexpr int srcMorph = srcCaseFirst + 2;
        inline constexpr int srcAux = srcCaseFirst + 3;
        inline constexpr int srcLevel = srcCaseFirst + numSourceCases;
        // Effets de la partie (SPEC.md, slice 7.B) : 8 cases, puis les reglages hors case.
        inline constexpr int fxFirst = srcLevel + 1;
        inline constexpr int fxFiltRes = fxFirst + efx::cases * efx::count;
        inline constexpr int fxNoiseLevel = fxFiltRes + 1;
        inline constexpr int fxNoiseRes = fxFiltRes + 2;
        // Reglages hors case de DIST (SPEC.md, slice 7.F.2).
        inline constexpr int fxDistMix = fxNoiseRes + 1;
        inline constexpr int fxDistFilter = fxDistMix + 1;
        inline constexpr int fxDistFreq = fxDistMix + 2;
        inline constexpr int fxDistRes = fxDistMix + 3;
        inline constexpr int fxDistShape = fxDistMix + 4;
        inline constexpr int fxDistBias = fxDistMix + 5;
        // Reinjection de FLNG a fond (SPEC.md, slice 7.D).
        inline constexpr int fxFlngFeedback = fxDistBias + 1;
        // Forme du LFO de case (SPEC.md, slice 7.E).
        inline constexpr int fxLfoWave = fxFlngFeedback + 1;
        // Filtre pied / largeur de la voix, avant les filtres a types
        // (ARBITRAGES.md, slice 24). En fin de table : les indices des autres
        // reglages ne bougent pas.
        inline constexpr int filterBase = fxLfoWave + 1;
        inline constexpr int filterWidth = filterBase + 1;
        // Slice 24.D, a la suite : retard et reprise de l'enveloppe 1 (celle des
        // filtres), pied / largeur avant ou apres les filtres a types.
        inline constexpr int env1Delay = filterWidth + 1;
        inline constexpr int env1Reset = env1Delay + 1;
        inline constexpr int filterBw = env1Delay + 2;
        // Slice 26.A, a la suite : les reglages qui etaient des seconds poses
        // dans une case (COMB2, CHOR2, NOISE2, DIST2, GATE2, FLNG2, LFO2).
        inline constexpr int fxCombNote = filterBw + 1;
        inline constexpr int fxChorRate = fxCombNote + 1;
        inline constexpr int fxNoiseType = fxCombNote + 2;
        inline constexpr int fxDistType = fxCombNote + 3;
        inline constexpr int fxGateDiv = fxCombNote + 4;
        inline constexpr int fxFlngRate = fxCombNote + 5;
        inline constexpr int fxLfoRate = fxCombNote + 6;
        // Slice 26.A, suite : les constantes de libs/fx ouvertes en reglages.
        inline constexpr int fxCombMax = fxLfoRate + 1;
        inline constexpr int fxNoiseLow = fxCombMax + 1;
        inline constexpr int fxNoiseHigh = fxCombMax + 2;
        inline constexpr int fxNoiseRise = fxCombMax + 3;
        inline constexpr int fxGateOpen = fxCombMax + 4;
        inline constexpr int fxGateEdge = fxCombMax + 5; // commun a GATE et a DROP
        inline constexpr int fxDropMax = fxCombMax + 6;
        inline constexpr int fxFlngLong = fxCombMax + 7;
        inline constexpr int fxFlngShort = fxCombMax + 8;
        inline constexpr int fxFlngHpf = fxCombMax + 9;
        inline constexpr int fxFlngMix = fxCombMax + 10;
        inline constexpr int fxLfoReach = fxCombMax + 11;
        // Slice 31, a la suite : reglages de page de CLIP (le seuil est la
        // valeur de sa case) et d'EQ.
        inline constexpr int fxClipKnee = fxLfoReach + 1;
        inline constexpr int fxClipShape = fxClipKnee + 1;
        inline constexpr int fxClipAsym = fxClipKnee + 2;
        inline constexpr int fxClipMix = fxClipKnee + 3;
        inline constexpr int fxClipGain = fxClipKnee + 4;
        inline constexpr int fxEqLowFreq = fxClipGain + 1;
        inline constexpr int fxEqLowGain = fxEqLowFreq + 1;
        inline constexpr int fxEqMidFreq = fxEqLowFreq + 2;
        inline constexpr int fxEqMidGain = fxEqLowFreq + 3;
        inline constexpr int fxEqMidQ = fxEqLowFreq + 4;
        inline constexpr int fxEqHighFreq = fxEqLowFreq + 5;
        inline constexpr int fxEqHighGain = fxEqLowFreq + 6;
        inline constexpr int fxEqGain = fxEqLowFreq + 7;
        inline constexpr int count = fxEqGain + 1;
        // Reglage de page d'un effet (ARBITRAGES.md, slice 26) : tout fx.* hors
        // des 8 cases. Sauver ne l'ecrit que s'il s'ecarte de son defaut.
        // fx.chor.rate n'en est plus un (slice 26.G) : le chorus est au bus.
        constexpr bool isFxSetting(int id) { return ((id >= fxFiltRes && id <= fxLfoWave) || (id >= fxCombNote && id <= fxEqGain)) && id != fxChorRate; }

        constexpr int ofOp(int o, op::Param p) { return o * perOp + static_cast<int>(p); }
        constexpr int ofEnv(int e, env::Param p) { return envFirst + e * env::count + static_cast<int>(p); }
        constexpr int ofLfo(int l, lfo::Param p) { return lfoFirst + l * lfo::count + static_cast<int>(p); }
        constexpr int ofMacro(int m) { return macroFirst + m; }
        constexpr int ofRoute(int r) { return routeFirst + r; }
        constexpr int ofSourceCase(int c) { return srcCaseFirst + c; } // c de 0 a numSourceCases - 1
        constexpr bool isSourceCase(int id) { return id >= srcCaseFirst && id < srcCaseFirst + numSourceCases; }
        constexpr int ofFx(int c, efx::Param p) { return fxFirst + c * efx::count + static_cast<int>(p); }
        constexpr int ofFilter(int f, flt::Param p) { return filterFirst + f * flt::count + static_cast<int>(p); }
    }

    // La table complete, dans l'ordre des indices.
    const std::vector<ParamInfo>& paramTable();

    // Indice d'un parametre par son nom, -1 s'il n'existe pas.
    int findParam(std::string_view name);

    // Vrai : un pas du sequenceur `SEQ` peut verrouiller ce reglage
    // (ARBITRAGES.md, « 33.D », propositions 12 et 13) : tout reglage du
    // patch, continu ou a crans, sauf l'effet d'une case (`fxN.type`), qui
    // change la structure.
    bool lockable(int id);

    // Course d'un reglage, de 0 a 1 : la place d'une valeur sur la course
    // d'une case de page, et retour. En octaves pour un reglage en Hz, en
    // racine cubique pour une duree d'enveloppe (.attack, .decay, .release,
    // .delay partant de 0), lineaire sinon. Une seule regle pour les
    // encodeurs de la facade et pour les CC de jeu (slice 29.C).
    double courseOf(const ParamInfo& info, double value);
    double atCourse(const ParamInfo& info, double course);
}

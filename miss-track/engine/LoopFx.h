#pragma once

#include "engine/Params.h"

#include <array>
#include <cstdint>
#include <vector>

namespace misstrack
{

/** Filtre a variable d'etat (forme trapezoidale), un canal. */
class Svf final
{
public:
    void reset() noexcept { ic1 = ic2 = 0.0f; }
    void set (double cutoffHz, double q, double sampleRate) noexcept;
    float lowPass (float x) noexcept { step (x); return v2; }
    float bandPass (float x) noexcept { step (x); return k * v1; } // gain 1 a la coupure
    float highPass (float x) noexcept { step (x); return x - k * v1 - v2; }

private:
    void step (float x) noexcept
    {
        const float v3 = x - ic2;
        v1 = a1 * ic1 + a2 * v3;
        v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
    }

    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.0f;
    float ic1 = 0.0f, ic2 = 0.0f, v1 = 0.0f, v2 = 0.0f;
};

/** Effets de la boucle (le direct n'y passe jamais).

    Chaine : les inserts LOFI, FILT, KILL, GATE, DUCK, DROP, COMB, NOISE, FLNG et CHOR, dans
    l'ordre donne par `setOrder` (celui des cases du gabarit, SPEC.md
    « Slice 10 » ; par defaut LOFI -> FILT -> KILL, l'ordre fixe d'avant, puis
    ceux du lot 1), puis le delay (DLY regle son
    retour, FRZ le gele et efface la boucle seche, RISE decale la hauteur de
    sa reinjection), puis l'envoi vers REV. Un
    parametre au neutre met
    son effet hors circuit : la boucle sort alors intacte, echantillon par
    echantillon (la reverb se coupe une fois sa queue eteinte ; le delay
    enregistre toujours la boucle, pour que FRZ ait de quoi geler). Les
    valeurs sont lissees, puis les coefficients recalcules toutes les
    `controlInterval` echantillons, pour tourner un encodeur sans bruit.

    En bout de chaine, un limiteur tient la boucle et ses queues sous le plein
    niveau : la DT2 arrive deja a 0 dBFS, et un delay ou une reverb qui s'y
    ajoute ecreterait a la sortie (constat du 2026-12-09 sur le Pi). Il n'est
    en circuit que si un effet l'est : au neutre, rien ne change. Sans
    avance sur le signal (la boucle ne doit pas retarder sur le direct), il
    baisse le gain a la premiere crete trop haute, qui sort aplatie, puis le
    laisse remonter lentement : les cretes suivantes passent entieres. */
class LoopFx final
{
public:
    static constexpr int controlInterval = 16;
    static constexpr double smoothingSeconds = 0.015;
    static constexpr double defaultResonance = 0.2;     // resonance du filtre (menu FX)
    static constexpr int defaultDelayTicks = 18;        // temps du delay : 3/16 de mesure (menu FX)
    static constexpr float defaultDelayFeedback = 0.5f; // (menu FX)
    static constexpr double reverbSeconds = 3.0; // duree de la reverb (- 60 dB)
    static constexpr int reverbLines = 8;
    static constexpr float limiterCeiling = 1.0f;   // plein niveau
    static constexpr double limiterRecovery = 10.0; // retour du gain : secondes pour remonter de 0 a 1 (1 dB en 1,1 s)
    static constexpr float reverbReturn = 0.27f; // envoi a fond : retour au niveau de la boucle (mesure du 2026-12-08)
    // Lot 1 (SPEC.md, « Slice 10 », 10.D)
    static constexpr double edgeSeconds = 0.0015;    // lissage des bords de GATE et de DROP : ferme en 5 ms environ
    static constexpr int dropSlots = 16;             // DROP : un tirage par double croche, motif d'une mesure
    static constexpr float dropMax = 0.9f;           // DROP a fond : 90 % de trous
    static constexpr float duckDepth = 2.763f;       // DUCK a fond : - 24 dB (24 / 20 * ln 10)
    static constexpr float duckReference = 0.25f;    // grave du direct a - 12 dBFS : effacement complet
    static constexpr double duckBandHz = 120.0;      // DUCK n'ecoute que le grave du direct
    static constexpr double duckAttackSeconds = 0.002;
    static constexpr float combMaxFeedback = 0.97f;

    /** Hors thread audio : alloue les lignes a retard. */
    void prepare (double sampleRate);
    /** Tempo de la clock, pour le temps du delay. */
    void setSamplesPerTick (double samples) noexcept { samplesPerTick = samples; }
    /** Vide les queues du delay et de la reverb (boucle relachee). */
    void clearTails() noexcept;
    void setTargets (const ParamValues& newTargets) noexcept { targets = newTargets; }
    /** Reglages du menu FX. Le temps du delay glisse vers sa nouvelle valeur, comme a un changement de tempo. */
    void setDelayTicks (int ticks) noexcept { delayTicks = ticks; }
    void setDelayFeedback (float amount) noexcept { delayFeedback = amount; }
    void setResonance (double amount) noexcept { resonance = amount; }
    /** Coupe-bas a l'entree du delay et de la reverb (menu FX), en Hz ; 0 : hors circuit. */
    void setTailLowCut (double hz) noexcept;
    /** Ordre des inserts : une permutation des 10 parametres principaux. */
    void setOrder (const param::Order& newOrder) noexcept { order = newOrder; }
    /** Position de la clock, en tics, a l'echantillon qui vient : GATE et DROP s'y calent.
        Elle avance ensuite seule au tempo de `setSamplesPerTick`. */
    void setTick (double tick) noexcept { clockTick = tick; }
    /** NOISE (SPEC.md, 10.J) : niveau du souffle, de 0 a 1 (1 : - 6 dBFS en crete), et resonance de ses filtres (menu FX). */
    void setNoiseLevel (float level) noexcept { noiseAmount = level; }
    void setNoiseQ (double q) noexcept { noiseQ = q; }
    /** Duree minimum de la montee de NOISE, en tics pour toute la course ; 0 : il suit sa valeur aussitot.
        La position du souffle ne monte pas plus vite, meme si le fader est pousse d'un coup ; elle
        redescend aussitot. Sans tempo connu, pas de limite. */
    void setNoiseTicks (int ticks) noexcept { noiseTicks = ticks; }
    /** Position du souffle a l'instant, de 0 a 1 : la valeur de NOISE, retenue par la duree minimum. */
    float noisePosition() const noexcept { return noisePos; }
    /** Depart de la butee A : le tirage du bruit repart de sa graine, pour un souffle reproductible. */
    void restartNoise() noexcept;
    /** FLNG (SPEC.md, 10.K) : reinjection quand FLNG est a fond, de 0 a 0,9 (menu FX). */
    void setFlangerFeedback (float amount) noexcept { flngFeedbackMax = amount; }
    /** Origine des rampes, en tics de la clock (la barre qui precede le depart de la butee A) : le
        balayage de FLNG en part, retard long. */
    void setMotionOrigin (double tick) noexcept { motionOrigin = tick; }
    /** CHOR (SPEC.md, 10.L) : tour de sa modulation, de 0 a 1, pour la vignette. */
    float chorusPhase() const noexcept;
    /** Tire un nouveau motif de trous pour DROP. */
    void reseedDrop() noexcept;
    /** Pour la fenetre (SPEC.md, « Slice 11 ») : les trous de DROP (bit i : la double croche i de la
        mesure est coupee) et le gain que DUCK applique a l'instant (1 hors circuit). */
    std::uint16_t dropHoles() const noexcept;
    float duckGain() const noexcept;
    /** `direct` : le direct avant le fader, en mono, que DUCK ecoute. */
    void process (float& left, float& right, float direct = 0.0f) noexcept;

private:
    void update() noexcept;
    void clearDelay() noexcept;
    void clearReverb() noexcept;

    double rate = 48000.0;
    float smoothing = 1.0f;
    int countdown = 0;
    ParamValues targets {}, values {};
    param::Order order = param::legacyOrder;
    void lofiStage (float& left, float& right) noexcept;
    void filterStage (float& left, float& right) noexcept;
    void killStage (float& left, float& right) noexcept;
    void gateStage (float& left, float& right) noexcept;
    void duckStage (float& left, float& right) noexcept;
    void dropStage (float& left, float& right) noexcept;
    void combStage (float& left, float& right) noexcept;
    void noiseStage (float& left, float& right) noexcept;
    void flngStage (float& left, float& right) noexcept;
    void chorStage (float& left, float& right) noexcept;

    // LOFI : saturation chaude sur la premiere moitie de la course, destruction sur la seconde
    float drive = 0.0f, driveNorm = 1.0f, clipMix = 0.0f, makeup = 1.0f;
    float levels = 2048.0f, holdStep = 1.0f, holdPhase = 1.0f;
    float heldL = 0.0f, heldR = 0.0f;
    std::array<Svf, 2> lofiPre, lofiPost; // avant et apres la reduction de frequence, contre le repliement
    bool lofiOn = false, crushOn = false;

    // FILT : passe-bas a gauche, passe-haut a droite
    std::array<Svf, 2> filter;
    int filterMode = 0; // -1 passe-bas, 0 hors circuit, 1 passe-haut
    double resonance = defaultResonance;

    // KILL : passe-haut 24 dB, deux cellules par canal
    std::array<Svf, 4> kill;
    bool killOn = false;

    // GATE et DROP : cales sur la clock, bords lisses
    double clockTick = 0.0;
    float edge = 1.0f;
    bool gateOn = false, dropOn = false;
    float gateFloor = 1.0f, gateGain = 1.0f;
    int gateDivision = 12;
    float dropDensity = 0.0f, dropGain = 1.0f;
    std::array<float, dropSlots> dropDraws {};
    std::uint32_t dropState = 0x9e3779b9u;

    // DUCK : suiveur du grave du direct
    Svf duckBand;
    bool duckOn = false;
    float duckIn = 0.0f, duckEnv = 0.0f, duckAmount = 0.0f, duckAttack = 1.0f, duckRelease = 1.0f;

    // COMB : ligne a retard accordee, reinjectee a travers un passe-bas
    std::vector<float> combL, combR;
    int combWrite = 0;
    bool combOn = false;
    double combLength = 0.0, combTarget = 0.0;
    float combFeedback = 0.0f, combLevel = 1.0f, combDamp = 1.0f, combLowL = 0.0f, combLowR = 0.0f;

    // NOISE : deux bruits sans lien, gauche et droite ; rose par filtre de Kellet ; UP, DOWN, HP et BP par un
    // filtre resonant que NOISE deplace ; CRSH par paliers tenus ; DUST par claquements epars
    static constexpr std::uint32_t noiseSeedL = 0x2545f491u, noiseSeedR = 0x85ebca6bu;
    static constexpr float pinkScale = 0.16f; // bruit rose : facteur pose pour une crete entre 0,7 et 1 fois celle du blanc (test sur 10 s), bornee ensuite
    struct NoiseVoice
    {
        explicit NoiseVoice (std::uint32_t seed) noexcept : state (seed) {}
        std::uint32_t state = 1;
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
        float held = 0.0f, phase = 1.0f; // CRSH : palier tenu
        Svf sweep;
    };
    std::array<NoiseVoice, 2> noiseVoices { NoiseVoice { noiseSeedL }, NoiseVoice { noiseSeedR } };
    bool noiseOn = false;
    int noiseType = param::noiseUp;
    double noiseQ = 4.0;
    float noiseAmount = 1.0f, noiseLevel = 0.0f;
    int noiseTicks = 0;
    float noisePos = 0.0f;
    float noiseStep = 1.0f;    // CRSH : part d'un palier par echantillon
    float noiseDensity = 1.0f; // DUST : part des echantillons qui claquent

    // FLNG : une ligne a retard courte par canal, meme retard des deux cotes (sommable en mono) ; le
    // retard balaie en triangle depuis `motionOrigin`, de 6 a 0,3 ms et retour
    static constexpr float flngDefaultFeedback = 0.6f;
    static constexpr double flngFeedbackHz = 150.0; // la reinjection ne reprend que ce qui est au-dessus : le grave ne monte pas
    static constexpr float flngGlide = 0.05f; // le retard rejoint sa cible en 20 echantillons environ : pas de clic si la clock se recale
    std::vector<float> flngL, flngR;
    int flngWrite = 0, flngPeriod = 384;
    bool flngOn = false;
    double motionOrigin = 0.0, flngLength = 0.0;
    float flngFeedbackMax = flngDefaultFeedback, flngFeedback = 0.0f, flngWet = 0.0f;
    float flngLowCoeff = 0.0f, flngLowL = 0.0f, flngLowR = 0.0f;

    // CHOR : seul ce qui passe 150 Hz (passe-haut 24 dB, deux cellules par canal) entre dans la ligne ;
    // deux voix par canal la relisent autour de 12 ms. La modulation est un point qui tourne
    // (`chorSin`, `chorCos`) : voix gauches sur sin et cos, voix droites un quart de tour plus loin.
    static constexpr float chorGlide = 0.002f; // quantite et profondeur rejoignent leur cible en 10 ms environ
    std::vector<float> chorL, chorR;
    std::array<Svf, 4> chorHigh;
    int chorWrite = 0;
    bool chorOn = false;
    float chorSin = 0.0f, chorCos = 1.0f, chorTurnCos = 1.0f, chorTurnSin = 0.0f;
    float chorWet = 0.0f, chorWetTarget = 0.0f, chorDepth = 0.0f, chorDepthTarget = 0.0f, chorCenter = 576.0f;

    // Coupe-bas a l'entree du delay (2 canaux) et de la reverb (mono)
    std::array<Svf, 3> lowCut;
    double lowCutHz = 0.0;

    // DLY et FRZ : delay cale sur la clock, qui enregistre toujours la boucle a plein niveau
    void delay (float inL, float inR, float& outL, float& outR) noexcept;
    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    int delayTicks = defaultDelayTicks;
    float delayFeedback = defaultDelayFeedback;
    double samplesPerTick = 0.0, delayLength = 0.0;
    float dampLowL = 0.0f, dampLowR = 0.0f, dampHighL = 0.0f, dampHighR = 0.0f;
    float dampLowCoeff = 0.0f, dampHighCoeff = 0.0f;
    bool delayOn = false; // faux tant que le tempo n'est pas connu

    // RISE : decaleur de hauteur dans la reinjection du delay. Une prise de la ligne, en avance de
    // la moitie de la fenetre, entre dans une ligne courte relue par deux tetes dont le retard glisse
    // (dents de scie decalees d'une demi-fenetre, fondues en sin^2) ; le retard moyen des tetes, une
    // demi-fenetre, rattrape l'avance de la prise : les echos restent sur leur temps. Avant le
    // decalage, un passe-bas vers le haut (ce qui passerait la moitie de la frequence
    // d'echantillonnage se replierait) ou un passe-haut vers le bas (le grave ne s'entasse pas).
    static constexpr double riseWindowSeconds = 0.04;
    static constexpr double riseLowHz = 40.0;   // vers le bas : rien sous 40 Hz ne retourne dans la ligne
    static constexpr float riseGlide = 0.002f;  // la reinjection passe au signal decale en 10 ms environ
    void riseShift (float& fbL, float& fbR) noexcept;
    std::vector<float> riseL, riseR;
    std::array<Svf, 2> riseFilter;
    int riseWrite = 0, riseWindow = 1920, riseSteps = 0;
    bool riseOn = false, riseUp = true;
    float riseMix = 0.0f;
    double risePhase = 0.0, riseStep = 0.0;

    // REV : 8 lignes a retard bouclees par une matrice de Householder, 2 diffuseurs en entree
    void reverb (float in, float& outL, float& outR) noexcept;
    struct Line
    {
        std::vector<float> buffer;
        int index = 0;
        float gain = 0.0f, low = 0.0f;
    };
    std::array<Line, reverbLines> lines;
    std::array<Line, 2> diffusers;
    float reverbDamp = 0.0f, reverbLevel = 0.0f;
    bool reverbOn = false;

    // Limiteur : attaque immediate, les deux canaux lies, retour lisse
    void limit (float& left, float& right, bool engaged) noexcept;
    float limiterGain = 1.0f, limiterStep = 0.0f;
    bool gainOn = false;
    float gainLevel = 1.0f;
};

} // namespace misstrack

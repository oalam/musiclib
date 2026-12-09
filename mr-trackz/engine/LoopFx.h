#pragma once

#include "engine/Params.h"

#include <array>
#include <vector>

namespace mrtrackz
{

/** Filtre a variable d'etat (forme trapezoidale), un canal. */
class Svf final
{
public:
    void reset() noexcept { ic1 = ic2 = 0.0f; }
    void set (double cutoffHz, double q, double sampleRate) noexcept;
    float lowPass (float x) noexcept { step (x); return v2; }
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

    Chaine : les inserts LOFI, FILT et KILL, dans l'ordre donne par
    `setOrder` (celui des cases du gabarit, SPEC.md « Slice 10 » ; par defaut
    LOFI -> FILT -> KILL, l'ordre fixe d'avant), puis le delay (DLY regle son
    retour, FRZ le gele et efface la boucle seche), puis l'envoi vers REV. Un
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
    /** Ordre des inserts : une permutation de LOFI, FILT et KILL. */
    void setOrder (const param::Order& newOrder) noexcept { order = newOrder; }
    void process (float& left, float& right) noexcept;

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
};

} // namespace mrtrackz

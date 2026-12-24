#pragma once

#include "engine/Params.h"

#include "fx/Chorus.h"
#include "fx/Comb.h"
#include "fx/Delay.h"
#include "fx/DjFilter.h"
#include "fx/Duck.h"
#include "fx/Flanger.h"
#include "fx/Gate.h"
#include "fx/Lofi.h"
#include "fx/Noise.h"
#include "fx/Reverb.h"
#include "fx/Svf.h"

#include <array>
#include <cstdint>
#include <vector>

namespace misstrack
{

using Svf = fx::Svf; // filtre a variable d'etat, partage (libs/fx)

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
    laisse remonter lentement : les cretes suivantes passent entieres.

    Depuis la slice 7.A de miss-tables, chaque effet est une classe de `libs/fx` ; `LoopFx` les
    assemble : il lisse les valeurs, tient l'ordre des inserts, les reglages du menu et la regle
    du limiteur. */
class LoopFx final
{
public:
    static constexpr int controlInterval = 16;
    static constexpr double smoothingSeconds = 0.015;
    static constexpr double defaultResonance = 0.2;     // resonance du filtre (menu FX)
    static constexpr int defaultDelayTicks = 18;        // temps du delay : 3/16 de mesure (menu FX)
    static constexpr float defaultDelayFeedback = 0.5f; // (menu FX)
    static constexpr double reverbSeconds = fx::Reverb::defaultSeconds; // duree de la reverb (- 60 dB)
    static constexpr int reverbLines = fx::Reverb::lineCount;
    static constexpr float limiterCeiling = fx::Limiter::ceiling;   // plein niveau
    static constexpr double limiterRecovery = fx::Limiter::recovery; // retour du gain : secondes pour remonter de 0 a 1 (1 dB en 1,1 s)
    static constexpr float reverbReturn = fx::Reverb::returnLevel; // envoi a fond : retour au niveau de la boucle (mesure du 2026-12-08)
    // Lot 1 (SPEC.md, « Slice 10 », 10.D)
    static constexpr double edgeSeconds = fx::edgeSeconds;    // lissage des bords de GATE et de DROP : ferme en 5 ms environ
    static constexpr int dropSlots = fx::Drop::slots;         // DROP : un tirage par double croche, motif d'une mesure
    static constexpr float dropMax = fx::Drop::max;           // DROP a fond : 90 % de trous
    static constexpr float duckDepth = fx::Duck::depth;       // DUCK a fond : - 24 dB (24 / 20 * ln 10)
    static constexpr float duckReference = fx::Duck::reference; // grave du direct a - 12 dBFS : effacement complet
    static constexpr double duckBandHz = fx::Duck::bandHz;    // DUCK n'ecoute que le grave du direct
    static constexpr double duckAttackSeconds = fx::Duck::attackSeconds;
    static constexpr float combMaxFeedback = fx::Comb::maxFeedback;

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
    void setNoiseLevel (float level) noexcept { noise.setLevel (level); }
    void setNoiseQ (double q) noexcept { noise.setQ (q); }
    /** Duree minimum de la montee de NOISE, en tics pour toute la course ; 0 : il suit sa valeur aussitot.
        La position du souffle ne monte pas plus vite, meme si le fader est pousse d'un coup ; elle
        redescend aussitot. Sans tempo connu, pas de limite. */
    void setNoiseTicks (int ticks) noexcept { noise.setTicks (ticks); }
    /** Position du souffle a l'instant, de 0 a 1 : la valeur de NOISE, retenue par la duree minimum. */
    float noisePosition() const noexcept { return noise.position(); }
    /** Depart de la butee A : le tirage du bruit repart de sa graine, pour un souffle reproductible. */
    void restartNoise() noexcept { noise.restart(); }
    /** FLNG (SPEC.md, 10.K) : reinjection quand FLNG est a fond, de 0 a 0,9 (menu FX). */
    void setFlangerFeedback (float amount) noexcept { flanger.setFeedback (amount); }
    /** Origine des rampes, en tics de la clock (la barre qui precede le depart de la butee A) : le
        balayage de FLNG en part, retard long. */
    void setMotionOrigin (double tick) noexcept { flanger.setOrigin (tick); }
    /** CHOR (SPEC.md, 10.L) : tour de sa modulation, de 0 a 1, pour la vignette. */
    float chorusPhase() const noexcept { return chorus.phase(); }
    /** Tire un nouveau motif de trous pour DROP. */
    void reseedDrop() noexcept { drop.reseed(); }
    /** Pour la fenetre (SPEC.md, « Slice 11 ») : les trous de DROP (bit i : la double croche i de la
        mesure est coupee) et le gain que DUCK applique a l'instant (1 hors circuit). */
    std::uint16_t dropHoles() const noexcept { return drop.holes(); }
    float duckGain() const noexcept { return duck.gain(); }
    /** `direct` : le direct avant le fader, en mono, que DUCK ecoute. */
    void process (float& left, float& right, float direct = 0.0f) noexcept;

private:
    void update() noexcept;

    double rate = 48000.0;
    float smoothing = 1.0f;
    int countdown = 0;
    ParamValues targets {}, values {};
    param::Order order = param::legacyOrder;

    // Inserts (libs/fx), dans l'ordre de `order`
    fx::Lofi lofi;
    fx::DjFilter filter;
    fx::Kill kill;
    fx::Gate gate;
    fx::Duck duck;
    fx::Drop drop;
    fx::Comb comb;
    fx::Noise noise;
    fx::Flanger flanger;
    fx::Chorus chorus;
    double resonance = defaultResonance; // FILT (menu FX)
    double clockTick = 0.0;              // GATE, DROP et FLNG s'y calent
    float duckIn = 0.0f;                 // le direct, que DUCK ecoute

    // Coupe-bas a l'entree du delay (2 canaux) et de la reverb (mono)
    std::array<Svf, 3> lowCut;
    double lowCutHz = 0.0;

    // DLY, FRZ et RISE : delay cale sur la clock, qui enregistre toujours la boucle a plein niveau
    fx::Delay delay;
    int delayTicks = defaultDelayTicks;
    float delayFeedback = defaultDelayFeedback;
    double samplesPerTick = 0.0;

    fx::Reverb reverb;
    fx::Limiter limiter;
    bool gainOn = false;
    float gainLevel = 1.0f;
};

} // namespace misstrack

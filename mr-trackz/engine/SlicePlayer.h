#pragma once

#include "engine/ClockFollower.h"

#include <array>
#include <cstdint>

namespace mrtrackz
{

/** Lecteur de boucle par tranches d'une double croche (slice 2), avec la
    vitesse et le retrig (slice 3.C).

    La boucle est decoupee en tranches de 6 tics. Chaque tranche part sur son
    tic, lue a vitesse d'origine : la hauteur ne change pas, la position est
    tenue par la clock. Le lecteur ne possede pas l'audio, il rend a chaque
    echantillon une ou deux prises (rang dans la boucle, part vers le rang
    suivant, gain) que le moteur lit dans sa voix.

    - Tempo egal a celui de la capture : une prise, gain 1, lecture continue.
    - Plus rapide : la tranche suivante entre en fondu juste avant son tic,
      pour que son attaque sorte a plein gain sur le tic.
    - Plus lent : la tranche jouee en entier, puis sa fin relue a l'envers en
      fondu jusqu'au tic suivant (choisi a l'oreille le 2026-12-08, contre une
      queue en fondu).
    - Clock arretee : les tranches continuent au dernier tempo connu.
    - `SPD` : hors du centre la boucle defile comme une bande, plus vite, plus
      lentement ou a l'envers, hauteur comprise, sans repartir a chaque
      tranche ; elle sort donc de la mesure, et s'y recale au retour au centre.
    - `RTRG` : a chaque division, le debut de la division est repete bout a
      bout, 2, 3, 4, 8 ou 16 fois, jusqu'a la division suivante. */
class SlicePlayer final
{
public:
    static constexpr int ticksPerSlice = 6;
    static constexpr int slicesPerBar = ClockFollower::ticksPerBar / ticksPerSlice;
    static constexpr double crossfadeSeconds = 0.002; // fondu d'entree d'une tranche, avant son tic
    static constexpr double toleranceSeconds = 0.001; // ecart tolere avant de recaler
    static constexpr double tailSeconds = 0.003;      // duree minimale du fondu de la fin a l'envers
    static constexpr double speedSeconds = 0.015;     // lissage de la vitesse
    static constexpr double quietSpeed = 0.0625;       // sous cette vitesse le niveau descend vers 0
    static constexpr int defaultRetrigTicks = 12;     // division du retrig : la croche (menu FX)
    static constexpr std::array<int, 5> retrigCounts { 2, 3, 4, 8, 16 };
    /** Fin de la plage de chaque cran sur la course : 2, 3 et 4 sur la premiere moitie, 8 et 16 sur la seconde. */
    static constexpr std::array<float, 5> retrigUpTo { 1.0f / 6.0f, 2.0f / 6.0f, 0.5f, 0.75f, 1.0f };

    struct Tap
    {
        int pos = 0;
        float gain = 0.0f;
        float frac = 0.0f; // part de l'echantillon suivant (0 a vitesse d'origine)
    };

    /** Vitesse de lecture pour la valeur de `SPD` (de -1 a 1) : a droite de 1 a 2,
        a gauche de 1 a 0 a mi-chemin puis a l'envers jusqu'a -1. */
    static double speedOf (float value) noexcept;
    /** Repetitions par division pour la valeur de `RTRG` (de 0 a 1) ; 1 : hors circuit. */
    static int retrigCountOf (float value) noexcept;

    void prepare (double sampleRate) noexcept;

    /** Boucle de `length` echantillons et `bars` mesures, dont l'echantillon 0
        tombe sur le tic `anchorTick` ; la lecture part de `startPos`. */
    void begin (int length, int bars, int startPos, std::int64_t anchorTick, const ClockFollower& clock) noexcept;

    /** Apres un Start (`fromStart`, la boucle repart de son debut) ou un Continue. */
    void resync (const ClockFollower& clock, bool fromStart) noexcept;

    /** Valeurs jouees de `SPD` et de `RTRG` (cf. Params.h). */
    void setSpeed (float value) noexcept { speedTarget = speedOf (value); }
    void setRetrig (float value) noexcept { retrig = retrigCountOf (value); }
    /** Division du retrig, en tics : 24, 12, 6 ou 3 (menu FX). */
    void setRetrigTicks (int ticks) noexcept { retrigTicks = ticks > 0 ? ticks : defaultRetrigTicks; }

    /** Avance d'un echantillon, a l'instant `now`. Rend le nombre de prises. */
    int next (std::int64_t now, const ClockFollower& clock, std::array<Tap, 2>& taps) noexcept;

    int position() const noexcept { return (int) head.pos; }

private:
    struct Head
    {
        double pos = 0.0;
        double rate = 1.0;
        float gain = 0.0f;
        float step = 0.0f;
    };

    /** Ce qui part a un instant de la grille : d'ou, pour combien, et l'instant suivant. */
    struct Event
    {
        int start = 0;
        int length = 0;
        double following = 0.0;
    };

    double wrap (double p) const noexcept;
    std::int64_t tickAfter (std::int64_t position) const noexcept;
    Event eventAt (double tick) const noexcept;
    void advance (Head& h) const noexcept;
    Tap tapOf (const Head& h, float gain) const noexcept;

    int xfade = 96, tolerance = 48, tail = 144;
    double speedCoeff = 0.0;

    int length = 0;
    int slices = 1;
    std::int64_t anchor = 0;
    double nextTick = 0.0; // tic du prochain depart (fractionnaire sous retrig)
    double boundary = 0.0; // son instant, en echantillons
    int remaining = 0;     // echantillons avant la fin de la tranche en cours
    bool inGap = false;
    Head head, old;

    double speedTarget = 1.0, speed = 1.0;
    bool wasVarispeed = false;
    int retrig = 1;
    int retrigTicks = defaultRetrigTicks;
};

} // namespace mrtrackz

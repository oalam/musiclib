#pragma once

#include "engine/ClockFollower.h"

#include <array>
#include <cstdint>

namespace mrtrackz
{

/** Lecteur de boucle par tranches d'une double croche (slice 2).

    La boucle est decoupee en tranches de 6 tics. Chaque tranche part sur son
    tic, lue a vitesse d'origine : la hauteur ne change pas, la position est
    tenue par la clock. Le lecteur ne possede pas l'audio, il rend a chaque
    echantillon une ou deux prises (rang dans la boucle, gain) que le moteur
    lit dans sa voix.

    - Tempo egal a celui de la capture : une prise, gain 1, lecture continue.
    - Plus rapide : la tranche suivante entre en fondu juste avant son tic,
      pour que son attaque sorte a plein gain sur le tic.
    - Plus lent : la tranche jouee en entier, puis sa fin relue a l'envers en
      fondu jusqu'au tic suivant (choisi a l'oreille le 2026-12-08, contre une
      queue en fondu).
    - Clock arretee : les tranches continuent au dernier tempo connu. */
class SlicePlayer final
{
public:
    static constexpr int ticksPerSlice = 6;
    static constexpr int slicesPerBar = ClockFollower::ticksPerBar / ticksPerSlice;
    static constexpr double crossfadeSeconds = 0.002; // fondu d'entree d'une tranche, avant son tic
    static constexpr double toleranceSeconds = 0.001; // ecart tolere avant de recaler
    static constexpr double tailSeconds = 0.003;      // duree minimale du fondu de la fin a l'envers

    struct Tap
    {
        int pos = 0;
        float gain = 0.0f;
    };

    void prepare (double sampleRate) noexcept;

    /** Boucle de `length` echantillons et `bars` mesures, dont l'echantillon 0
        tombe sur le tic `anchorTick` ; la lecture part de `startPos`. */
    void begin (int length, int bars, int startPos, std::int64_t anchorTick, const ClockFollower& clock) noexcept;

    /** Apres un Start (`fromStart`, la boucle repart de son debut) ou un Continue. */
    void resync (const ClockFollower& clock, bool fromStart) noexcept;

    /** Avance d'un echantillon, a l'instant `now`. Rend le nombre de prises. */
    int next (std::int64_t now, const ClockFollower& clock, std::array<Tap, 2>& taps) noexcept;

    int position() const noexcept { return head.pos; }

private:
    struct Head
    {
        int pos = 0;
        int dir = 1;
        float gain = 0.0f;
        float step = 0.0f;
    };

    int wrap (std::int64_t p) const noexcept;
    int sliceStart (int k) const noexcept { return (int) ((std::int64_t) k * length / slices); }
    int sliceOf (std::int64_t tick) const noexcept;
    std::int64_t tickAfter (std::int64_t position) const noexcept;
    void advance (Head& h) const noexcept;

    int xfade = 96, tolerance = 48, tail = 144;

    int length = 0;
    int slices = 1;
    std::int64_t anchor = 0;
    std::int64_t nextTick = 0; // tic de la prochaine tranche
    double boundary = 0.0;     // son instant, en echantillons
    int remaining = 0;         // echantillons avant la fin de la tranche en cours
    bool inGap = false;
    Head head, old;
};

} // namespace mrtrackz

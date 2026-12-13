#pragma once

#include "engine/Engine.h"
#include "engine/Screen.h"

#include <cstddef>

namespace misstrack
{

/** Vignettes d'effet en pixels (SPEC.md, « Slice 11 ») : un dessin par parametre, seconds
    compris, anime par les valeurs et la clock, pour les cases des ecrans de la MK2. Un bit par pixel :
    pointille ou cadre vide au neutre, colonne inversee pour le curseur de la clock. */
namespace icon
{
    inline constexpr int width = 58, height = 28;

    /** Dessine la vignette du parametre `index`, coin haut gauche en (`x`, `y`). Un second a son
        propre dessin, celui de ce qu'il regle, et sa valeur change aussi le dessin de son principal.
        `values` : les valeurs a montrer (jouees, ou celles d'une scene tenue), comme `Status::params`. */
    void draw (Screen& screen, int x, int y, int drawn, const ParamValues& values, const Status& status) noexcept;

    /** Valeur ecrite en clair a cote du nom (division de GATE, note de COMB, periode du LFO, type de NOISE, balayage de FLNG, vitesse de CHOR, demi-tons de RISE, taille des grains de GRAIN,
        repetitions de RTRG), dans la case du principal comme dans celle de son second ; rend
        faux quand le dessin suffit. */
    bool label (int index, const ParamValues& values, const Status& status, char* out, std::size_t size) noexcept;
}

} // namespace misstrack

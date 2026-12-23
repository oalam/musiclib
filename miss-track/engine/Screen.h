#pragma once

#include "engine/Engine.h"
#include "screen/Screen.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace misstrack
{

/** L'ecran en memoire et sa police : bibliotheque partagee (`libs/screen/`). */
using ::screen::Screen;

/** Ligne d'etat (tempo, boucle en memoire, longueur), 8 cases de parametres, position du fondu.
    Menu ouvert : ses lignes prennent la place des 8 cases, le reste ne bouge pas. */
void drawStatus (Screen& screen, const Status& status) noexcept;

/** Tempo tel qu'il s'affiche (`160.0`, `---`). */
void tempoText (const Status& status, char* out, std::size_t size) noexcept;
/** Etat de la boucle ou du transport (`LOOP`, `RECAP`, `STOP`, `START ?`), ou rien. */
void stateText (const Status& status, char* out, std::size_t size) noexcept;
/** Emplacement et sa scene tels qu'ils s'affichent (`A:01`, `B:--` s'il est vide). */
void slotText (int side, int scene, char* out, std::size_t size) noexcept;
/** Repere de la scene (SPEC.md, « Slice 13 », 13.C) : nom du type et lettre de la banque,
    `RISER C` pour le rang 18 ; `--` sans scene. `out` : 12 octets au moins. */
void sceneText (int scene, char* out, std::size_t size) noexcept;
/** Lignes du menu sur toute la largeur de l'ecran, depuis `top` : `lines` lignes
    visibles a l'echelle `scale`, espacees de `pitch`. La ligne choisie en video
    inverse ; en edition ou en attente de confirmation, sa valeur seule. Les
    lignes `CLR` nomment la scene qu'elles vident (`CLR A:01`), d'apres `scenes`. */
void drawMenuLines (Screen& screen, const menu::View& view, const std::array<int, 2>& scenes,
                    int top, int lines, int pitch, int scale) noexcept;

} // namespace misstrack

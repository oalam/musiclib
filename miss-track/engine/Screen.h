#pragma once

#include "engine/Engine.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace misstrack
{

/** Ecran de la boite : 128 x 64, monochrome, un bit par pixel.

    Le meme rendu sert a la fenetre du prototype Mac et, plus tard, a l'OLED.
    Police 5 x 7 reduite aux signes dont l'ecran se sert ; un signe absent
    s'affiche en pave plein.

    La largeur peut monter a 256 pour les ecrans de la MK2 (Mk2Screens.h) ;
    `width` reste celle de la boite. Les lignes sont tassees a 8 pixels par
    octet, bit de poids fort a gauche. */
class Screen final
{
public:
    static constexpr int width = 128;
    static constexpr int height = 64;
    static constexpr int glyphWidth = 5;
    static constexpr int glyphHeight = 7;
    static constexpr int maxWidth = 256;

    explicit Screen (int columnCount = width) noexcept : cols (columnCount) {}

    /** Largeur de cet ecran, en pixels. */
    int columns() const noexcept { return cols; }
    /** Pixels tasses : `columns() / 8` octets par ligne, `height` lignes. */
    const std::uint8_t* data() const noexcept { return bits.data(); }

    void clear() noexcept { bits.fill (0); }
    void set (int x, int y, bool on = true) noexcept;
    bool get (int x, int y) const noexcept;

    void fill (int x, int y, int w, int h, bool on = true) noexcept;
    void frame (int x, int y, int w, int h) noexcept;
    /** `on` faux : signes eteints, pour ecrire sur un fond allume. */
    void text (int x, int y, std::string_view s, int scale = 1, bool on = true) noexcept;

    static int textWidth (std::string_view s, int scale = 1) noexcept;
    static bool hasGlyph (char c) noexcept;

private:
    std::array<std::uint8_t, maxWidth * height / 8> bits {};
    int cols;
};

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

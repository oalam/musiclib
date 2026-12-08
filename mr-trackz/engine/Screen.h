#pragma once

#include "engine/Engine.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace mrtrackz
{

/** Ecran de la boite : 128 x 64, monochrome, un bit par pixel.

    Le meme rendu sert a la fenetre du prototype Mac et, plus tard, a l'OLED.
    Police 5 x 7 reduite aux signes dont l'ecran se sert ; un signe absent
    s'affiche en pave plein. */
class Screen final
{
public:
    static constexpr int width = 128;
    static constexpr int height = 64;
    static constexpr int glyphWidth = 5;
    static constexpr int glyphHeight = 7;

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
    std::array<std::uint8_t, width * height / 8> bits {};
};

/** Ligne d'etat (tempo, boucle en memoire, longueur), 8 cases de parametres, position du fondu.
    Menu ouvert : ses lignes prennent la place des 8 cases, le reste ne bouge pas. */
void drawStatus (Screen& screen, const Status& status) noexcept;

} // namespace mrtrackz

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace screen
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

} // namespace screen

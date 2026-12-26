#include "screen/Screen.h"

namespace screen
{

namespace
{
    struct Glyph
    {
        char c;
        std::array<std::uint8_t, Screen::glyphHeight> rows; // bit 4 = colonne de gauche
    };

    constexpr Glyph glyphs[] = {
        { '0', { 0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110 } },
        { '1', { 0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 } },
        { '2', { 0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111 } },
        { '3', { 0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110 } },
        { '4', { 0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010 } },
        { '5', { 0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110 } },
        { '6', { 0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110 } },
        { '7', { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000 } },
        { '8', { 0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110 } },
        { '9', { 0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100 } },
        { 'A', { 0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 } },
        { 'B', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110 } },
        { 'C', { 0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110 } },
        { 'D', { 0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110 } },
        { 'E', { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 } },
        { 'F', { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000 } },
        { 'G', { 0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111 } },
        { 'H', { 0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 } },
        { 'I', { 0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 } },
        { 'J', { 0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100 } },
        { 'K', { 0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001 } },
        { 'L', { 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 } },
        { 'M', { 0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001 } },
        { 'N', { 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001 } },
        { 'O', { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 } },
        { 'P', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 } },
        { 'Q', { 0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101 } },
        { 'R', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 } },
        { 'S', { 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 } },
        { 'T', { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 } },
        { 'U', { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 } },
        { 'X', { 0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001 } },
        { '#', { 0b01010, 0b01010, 0b11111, 0b01010, 0b11111, 0b01010, 0b01010 } },
        { 'V', { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100 } },
        { 'W', { 0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001 } },
        { 'Y', { 0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100 } },
        { 'Z', { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 } },
        { '.', { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b01100, 0b01100 } },
        { ':', { 0b00000, 0b01100, 0b01100, 0b00000, 0b01100, 0b01100, 0b00000 } },
        { '-', { 0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000 } },
        { '+', { 0b00000, 0b00100, 0b00100, 0b11111, 0b00100, 0b00100, 0b00000 } },
        { '/', { 0b00001, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b10000 } },
        { '%', { 0b11001, 0b11001, 0b00010, 0b00100, 0b01000, 0b10011, 0b10011 } },
        { '?', { 0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b00000, 0b00100 } },
        { '=', { 0b00000, 0b00000, 0b11111, 0b00000, 0b11111, 0b00000, 0b00000 } },
        { '>', { 0b01000, 0b00100, 0b00010, 0b00001, 0b00010, 0b00100, 0b01000 } },
        { ' ', { 0, 0, 0, 0, 0, 0, 0 } },
    };

    const Glyph* find (char c) noexcept
    {
        for (const auto& g : glyphs)
            if (g.c == c)
                return &g;
        return nullptr;
    }
}

void Screen::set (int x, int y, bool on) noexcept
{
    if (x < 0 || y < 0 || x >= cols || y >= height)
        return;
    const auto byte = (std::size_t) (y * (cols / 8) + x / 8);
    const auto mask = (std::uint8_t) (0x80 >> (x % 8));
    bits[byte] = on ? (std::uint8_t) (bits[byte] | mask) : (std::uint8_t) (bits[byte] & ~mask);
}

bool Screen::get (int x, int y) const noexcept
{
    if (x < 0 || y < 0 || x >= cols || y >= height)
        return false;
    return (bits[(std::size_t) (y * (cols / 8) + x / 8)] & (0x80 >> (x % 8))) != 0;
}

void Screen::fill (int x, int y, int w, int h, bool on) noexcept
{
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i)
            set (x + i, y + j, on);
}

void Screen::frame (int x, int y, int w, int h) noexcept
{
    fill (x, y, w, 1);
    fill (x, y + h - 1, w, 1);
    fill (x, y, 1, h);
    fill (x + w - 1, y, 1, h);
}

void Screen::text (int x, int y, std::string_view s, int scale, bool on) noexcept
{
    for (char c : s)
    {
        const Glyph* g = find (c);
        for (int row = 0; row < glyphHeight; ++row)
            for (int col = 0; col < glyphWidth; ++col)
                if (g == nullptr || (g->rows[(std::size_t) row] >> (glyphWidth - 1 - col) & 1) != 0)
                    fill (x + col * scale, y + row * scale, scale, scale, on);
        x += (glyphWidth + 1) * scale;
    }
}

int Screen::textWidth (std::string_view s, int scale) noexcept
{
    return s.empty() ? 0 : ((int) s.size() * (glyphWidth + 1) - 1) * scale;
}

bool Screen::hasGlyph (char c) noexcept
{
    return find (c) != nullptr;
}

} // namespace screen

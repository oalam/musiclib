#include "engine/Screen.h"

#include <cmath>
#include <cstdio>

namespace mrtrackz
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
        { 'E', { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 } },
        { 'L', { 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 } },
        { 'M', { 0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001 } },
        { 'O', { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 } },
        { 'P', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 } },
        { 'R', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 } },
        { 'S', { 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 } },
        { 'T', { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 } },
        { '.', { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b01100, 0b01100 } },
        { '-', { 0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000 } },
        { '?', { 0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b00000, 0b00100 } },
        { ' ', { 0, 0, 0, 0, 0, 0, 0 } },
    };

    const Glyph* find (char c) noexcept
    {
        for (const auto& g : glyphs)
            if (g.c == c)
                return &g;
        return nullptr;
    }

    constexpr int margin = 2;
    constexpr int stateY = 2;      // tempo a gauche, longueur a droite
    constexpr int transportY = 12; // STOP, START ?
    constexpr int loopY = 24;      // LOOP, RECAP, en double taille
    constexpr int faderY = 50;
    constexpr int faderX = 12;
    constexpr int faderW = Screen::width - 2 * faderX;
    constexpr int faderH = 9;
    constexpr int cursorW = 6;
}

void Screen::set (int x, int y, bool on) noexcept
{
    if (x < 0 || y < 0 || x >= width || y >= height)
        return;
    const auto byte = (std::size_t) (y * (width / 8) + x / 8);
    const auto mask = (std::uint8_t) (0x80 >> (x % 8));
    bits[byte] = on ? (std::uint8_t) (bits[byte] | mask) : (std::uint8_t) (bits[byte] & ~mask);
}

bool Screen::get (int x, int y) const noexcept
{
    if (x < 0 || y < 0 || x >= width || y >= height)
        return false;
    return (bits[(std::size_t) (y * (width / 8) + x / 8)] & (0x80 >> (x % 8))) != 0;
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

void Screen::text (int x, int y, std::string_view s, int scale) noexcept
{
    for (char c : s)
    {
        const Glyph* g = find (c);
        for (int row = 0; row < glyphHeight; ++row)
            for (int col = 0; col < glyphWidth; ++col)
                if (g == nullptr || (g->rows[(std::size_t) row] >> (glyphWidth - 1 - col) & 1) != 0)
                    fill (x + col * scale, y + row * scale, scale, scale);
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

void drawStatus (Screen& screen, const Status& status) noexcept
{
    screen.clear();

    char tempo[16];
    if (status.bpm > 0.0)
        std::snprintf (tempo, sizeof tempo, "%.1f BPM", status.bpm);
    else
        std::snprintf (tempo, sizeof tempo, "--- BPM");
    screen.text (margin, stateY, tempo);

    char length[8];
    std::snprintf (length, sizeof length, "%d BAR", status.lengthBars);
    screen.text (Screen::width - margin - Screen::textWidth (length), stateY, length);

    if (status.bpm > 0.0 && ! status.clockRunning)
        screen.text (margin, transportY, "STOP");
    else if (status.bpm > 0.0 && ! status.countedFromStart)
        screen.text (margin, transportY, "START ?"); // mesures comptees sans Start vu

    if (status.loop)
    {
        char label[12]; // tempo de la capture affiche quand la clock s'en ecarte
        if (status.recapturePending)
            std::snprintf (label, sizeof label, "RECAP");
        else if (status.bpm > 0.0 && status.loopBpm > 0.0 && std::abs (status.bpm - status.loopBpm) >= 0.5)
            std::snprintf (label, sizeof label, "LOOP %.0f", status.loopBpm);
        else
            std::snprintf (label, sizeof label, "LOOP");
        screen.text ((Screen::width - Screen::textWidth (label, 2)) / 2, loopY, label, 2);
        if (status.loopBars != status.lengthBars) // la boucle qui joue garde sa longueur
        {
            char bars[4];
            std::snprintf (bars, sizeof bars, "%d", status.loopBars);
            screen.text (Screen::width - margin - Screen::textWidth (bars), transportY, bars);
        }
    }

    screen.text (margin, faderY + 1, "A");
    screen.text (Screen::width - margin - Screen::glyphWidth, faderY + 1, "B");
    screen.frame (faderX, faderY, faderW, faderH);
    const int travel = faderW - 2 - cursorW;
    const int steps = status.faderSteps > 0 ? status.faderSteps : 1;
    screen.fill (faderX + 1 + status.fader * travel / steps, faderY + 1, cursorW, faderH - 2);
}

} // namespace mrtrackz

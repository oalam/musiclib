#include "engine/Screen.h"

#include <algorithm>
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
        { 'D', { 0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110 } },
        { 'E', { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 } },
        { 'F', { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000 } },
        { 'G', { 0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111 } },
        { 'I', { 0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 } },
        { 'K', { 0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001 } },
        { 'L', { 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 } },
        { 'M', { 0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001 } },
        { 'O', { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 } },
        { 'P', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 } },
        { 'R', { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 } },
        { 'S', { 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 } },
        { 'T', { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 } },
        { 'X', { 0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001 } },
        { 'V', { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100 } },
        { 'Y', { 0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100 } },
        { 'Z', { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 } },
        { '.', { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b01100, 0b01100 } },
        { '-', { 0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000 } },
        { '/', { 0b00001, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b10000 } },
        { '%', { 0b11001, 0b11001, 0b00010, 0b00100, 0b01000, 0b10011, 0b10011 } },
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
    constexpr int stateY = 1;   // tempo a gauche, etat au centre, longueur a droite
    constexpr int cellW = Screen::width / 4;
    constexpr int cellY = 11;   // premiere rangee de cases
    constexpr int cellH = 16;   // nom (7), espace, barre (5)
    constexpr int barY = 9;     // barre, depuis le haut de la case
    constexpr int barH = 5;
    constexpr int barW = cellW - 4;
    constexpr int faderY = 50;
    constexpr int faderX = 12;
    constexpr int faderW = Screen::width - 2 * faderX;
    constexpr int faderH = 9;
    constexpr int cursorW = 6;
    constexpr int menuLines = 4; // lignes visibles, a la place des deux rangees de cases
    constexpr int menuPitch = 8;

    /** Lignes du menu : la ligne choisie en video inverse ; en edition, sa valeur seule. */
    void drawMenu (Screen& screen, const menu::View& view) noexcept
    {
        const int count = menu::lineCount (view.page);
        const int top = std::max (0, std::min (view.cursor - (menuLines - 1), count - menuLines)); // la liste defile sous le curseur
        for (int row = 0; row < menuLines && top + row < count; ++row)
        {
            const int line = top + row;
            const int y = cellY + row * menuPitch;
            const bool chosen = line == view.cursor;
            const int setting = menu::settingOf (view.page, line);
            const bool editing = chosen && view.editing && setting >= 0;

            if (chosen && ! editing)
                screen.fill (0, y - 1, Screen::width, menuPitch + 1);
            screen.text (margin, y, menu::lineName (view.page, line), 1, ! (chosen && ! editing));

            if (setting >= 0)
            {
                char value[8];
                menu::valueText (setting, view.values[(std::size_t) setting], value, sizeof value);
                const int w = Screen::textWidth (value);
                const int x = Screen::width - margin - w;
                if (editing)
                    screen.fill (x - 2, y - 1, w + 4, menuPitch + 1);
                screen.text (x, y, value, 1, ! chosen);
            }
        }
    }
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

void drawStatus (Screen& screen, const Status& status) noexcept
{
    screen.clear();

    // Ligne d'etat : tempo, etat de la boucle ou du transport, longueur de la prochaine capture.
    char tempo[8];
    if (status.bpm > 0.0)
        std::snprintf (tempo, sizeof tempo, "%.1f", status.bpm);
    else
        std::snprintf (tempo, sizeof tempo, "---");
    screen.text (margin, stateY, tempo);

    char length[8];
    std::snprintf (length, sizeof length, "%d BAR", status.lengthBars);
    screen.text (Screen::width - margin - Screen::textWidth (length), stateY, length);

    char label[12] = "";
    if (status.loop)
    {
        if (status.recapturePending)
            std::snprintf (label, sizeof label, "RECAP");
        else if (status.bpm > 0.0 && status.loopBpm > 0.0 && std::abs (status.bpm - status.loopBpm) >= 0.5)
            std::snprintf (label, sizeof label, "LOOP %.0f", status.loopBpm); // la clock s'ecarte du tempo de la capture
        else
            std::snprintf (label, sizeof label, "LOOP");
    }
    else if (status.bpm > 0.0 && ! status.clockRunning)
        std::snprintf (label, sizeof label, "STOP");
    else if (status.bpm > 0.0 && ! status.countedFromStart)
        std::snprintf (label, sizeof label, "START ?"); // mesures comptees sans Start vu
    screen.text ((Screen::width - Screen::textWidth (label)) / 2 + 2, stateY, label);

    if (status.menu.page != menu::Page::closed)
        drawMenu (screen, status.menu);

    // Deux rangees de 4 cases, disposees comme les encodeurs : nom court et barre de la valeur.
    for (int i = 0; status.menu.page == menu::Page::closed && i < param::count; ++i)
    {
        const int x = (i % 4) * cellW + margin;
        const int y = cellY + (i / 4) * cellH;
        const float value = status.params[(std::size_t) i];
        screen.text (x, y, param::names[(std::size_t) i]);
        screen.frame (x, y + barY, barW, barH);

        const int inner = barW - 2;
        if (param::bipolar[(std::size_t) i]) // barre qui part du centre
        {
            const int centre = x + 1 + inner / 2;
            const int reach = (int) std::lround (std::abs (value) * (float) (inner / 2));
            screen.fill (value < 0.0f ? centre - reach : centre, y + barY + 1, reach, barH - 2);
            screen.fill (centre, y + barY - 1, 1, barH + 2); // repere du neutre
        }
        else
        {
            screen.fill (x + 1, y + barY + 1, (int) std::lround (value * (float) inner), barH - 2);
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

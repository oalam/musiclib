#include "engine/Mk2Screens.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace mrtrackz
{

namespace
{
    constexpr int scale = 2;       // police 5 x 7 doublee : 10 x 14
    constexpr int margin = 3;
    constexpr int bandY = 1;       // bandeau du haut : etat a gauche, fondu a droite
    constexpr int bandH = Screen::glyphHeight * scale; // 14
    constexpr int cellW = mk2::width / 4; // une case par encodeur
    constexpr int nameY = 20;
    constexpr int barY = 42;
    constexpr int barH = 13;
    constexpr int barW = cellW - 2 * margin;
    constexpr int markW = 2;       // reperes des verrous : A au-dessus de la barre, B dessous
    constexpr int markH = 3;
    constexpr int faderX = 57;     // de part et d'autre : A:01, B:02 ; course du curseur de 128 pixels
    constexpr int faderW = mk2::width - 2 * faderX;
    constexpr int cursorW = 12;
    constexpr int menuY = 18;
    constexpr int menuLines = 3;   // a la place des cases de l'ecran gauche
    constexpr int menuPitch = 15;

    /** Case de rang `i` (de 0 a 7), au-dessus de son encodeur : nom, barre, reperes. */
    void drawCell (Screen& screen, int column, int i, const Status& status) noexcept
    {
        const int x = column * cellW + margin;
        const int inner = barW - 2;
        const int held = status.heldSide;
        // La case montre le parametre de son gabarit ; pendant un choix, le candidat en video inverse, sans barre.
        const int position = i;
        const bool picking = status.pickCase == position;
        i = picking ? status.pickParam : status.cases[(std::size_t) position];
        const char* name = i == param::none ? "--" : param::names[(std::size_t) i];
        if (picking)
        {
            screen.fill (x - 1, nameY - 2, Screen::textWidth (name, scale) + 2, Screen::glyphHeight * scale + 4);
            screen.text (x, nameY, name, scale, false);
            return;
        }
        screen.text (x, nameY, name, scale);
        if (i == param::none)
            return;
        const bool isBipolar = param::bipolar[(std::size_t) i];

        auto lockedIn = [&status, i] (int side) { return (status.lockMask[(std::size_t) side] >> i & 1u) != 0; };
        if (held >= 0 && ! lockedIn (held)) // scene tenue, pas de verrou : le nom seul
            return;
        const float value = held >= 0 ? status.locks[(std::size_t) held][(std::size_t) i] : status.params[(std::size_t) i];
        char shown[8];
        if (param::valueText (i, value, shown, sizeof shown, status.menu.values[menu::retrigMode] == 1)) // GATE2, COMB2... : la valeur en texte, sans barre
        {
            screen.text (x, barY, shown, scale);
            return;
        }
        screen.frame (x, barY, barW, barH);

        for (int side = 0; held < 0 && side < 2; ++side)
            if (lockedIn (side))
            {
                const float v = status.locks[(std::size_t) side][(std::size_t) i];
                const int at = isBipolar ? x + 1 + inner / 2 + (int) std::lround (v * (float) (inner / 2 - markW))
                                         : x + 1 + (int) std::lround (v * (float) (inner - markW));
                screen.fill (at, side == 0 ? barY - markH - 1 : barY + barH + 1, markW, markH);
            }

        if (isBipolar) // barre qui part du centre
        {
            const int centre = x + 1 + inner / 2;
            const int reach = (int) std::lround (std::abs (value) * (float) (inner / 2));
            screen.fill (value < 0.0f ? centre - reach : centre, barY + 2, reach, barH - 4);
            screen.fill (centre, barY - 2, 1, barH + 4); // repere du neutre
        }
        else
        {
            screen.fill (x + 1, barY + 2, (int) std::lround (value * (float) inner), barH - 4);
        }
    }
}

namespace mk2
{
    int chunkMessage (const Screen& screen, int screenIndex, int chunk, std::uint8_t* out) noexcept
    {
        const std::uint8_t* source = screen.data() + (std::size_t) (chunk * chunkBytes);
        int n = 0;
        out[n++] = sysexStart;
        out[n++] = manufacturer;
        out[n++] = chunkCommand;
        out[n++] = (std::uint8_t) screenIndex;
        out[n++] = (std::uint8_t) chunk;
        for (int at = 0; at < chunkBytes; at += 7)
        {
            const int group = std::min (7, chunkBytes - at);
            std::uint8_t high = 0;
            for (int i = 0; i < group; ++i)
                if ((source[at + i] & 0x80) != 0)
                    high = (std::uint8_t) (high | (1 << i));
            out[n++] = high;
            for (int i = 0; i < group; ++i)
                out[n++] = (std::uint8_t) (source[at + i] & 0x7F);
        }
        out[n++] = sysexEnd;
        return n;
    }
}

int mk2::sceneMessage (const Status& status, std::uint8_t* out) noexcept
{
    // Repli par mk-brain : il ne connait que 16 pads, on lui donne la page courante.
    const int first = status.page * 16;
    const auto mask = (unsigned) (status.sceneMask >> first & 0xFFFFu);
    auto inPage = [first] (int rank) noexcept { return rank >= first && rank < first + 16 ? rank - first + 1 : 0; };
    const std::uint8_t message[sceneMessageBytes] = {
        sysexStart, manufacturer, sceneCommand,
        (std::uint8_t) inPage (status.scene[0]), (std::uint8_t) inPage (status.scene[1]),
        (std::uint8_t) (status.heldSide + 1),
        (std::uint8_t) (mask & 0x7F), (std::uint8_t) (mask >> 7 & 0x7F), (std::uint8_t) (mask >> 14 & 0x03),
        sysexEnd,
    };
    std::copy (message, message + sceneMessageBytes, out);
    return sceneMessageBytes;
}

void drawMk2 (Screen& left, Screen& right, const Status& status) noexcept
{
    left.clear();
    right.clear();

    // Ecran gauche, bandeau : tempo, etat de la boucle ou du transport, longueur de la prochaine capture.
    char tempo[8];
    tempoText (status, tempo, sizeof tempo);
    left.text (margin, bandY, tempo, scale);

    char length[8];
    std::snprintf (length, sizeof length, "%d BAR", status.lengthBars);
    left.text (mk2::width - margin - Screen::textWidth (length, scale), bandY, length, scale);

    char label[12];
    stateText (status, label, sizeof label);
    left.text ((mk2::width - Screen::textWidth (label, scale)) / 2, bandY, label, scale);

    // Ecran droit, bandeau : scenes en place de part et d'autre du fondu ; l'emplacement tenu en video inverse.
    const int held = status.heldSide;
    for (int side = 0; side < 2; ++side)
    {
        char name[8];
        slotText (side, status.scene[(std::size_t) side], name, sizeof name);
        const int w = Screen::textWidth (name, scale);
        const int x = side == 0 ? margin : mk2::width - margin - w;
        if (held == side)
            right.fill (x - 2, bandY - 1, w + 4, bandH + 2);
        right.text (x, bandY, name, scale, held != side);
    }
    right.frame (faderX, bandY, faderW, bandH);
    const int travel = faderW - 2 - cursorW;
    const int steps = status.faderSteps > 0 ? status.faderSteps : 1;
    right.fill (faderX + 1 + status.fader * travel / steps, bandY + 1, cursorW, bandH - 2);

    // Cases : encodeurs 1 a 4 a gauche (ou le menu), 5 a 8 a droite.
    const bool menuOpen = status.menu.page != menu::Page::closed;
    if (menuOpen)
        drawMenuLines (left, status.menu, status.scene, menuY, menuLines, menuPitch, scale);
    for (int i = 0; i < param::cases; ++i)
    {
        if (i < 4 && ! menuOpen)
            drawCell (left, i, i, status);
        else if (i >= 4)
            drawCell (right, i - 4, i, status);
    }
}

} // namespace mrtrackz

#include "engine/Mk2Screens.h"

#include "engine/Mk2Icons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace misstrack
{

namespace
{
    constexpr int scale = 2;       // police 5 x 7 doublee : 10 x 14
    constexpr int margin = 3;
    constexpr int bandY = 1;       // bandeau du haut : etat a gauche, fondu a droite
    constexpr int bandH = Screen::glyphHeight * scale; // 14
    constexpr int cellW = mk2::width / 4; // une case par encodeur
    constexpr int pickY = 20;      // nom du candidat, en gros, pendant le choix d'une case
    constexpr int iconY = 18;      // vignette de l'effet (engine/Mk2Icons), 58 x 28
    constexpr int markW = 2;       // reperes des verrous, sous la vignette : A puis B, a la place de leur valeur
    constexpr int markH = 2;
    constexpr int markY = 47;
    constexpr int markPitch = 3;
    constexpr int nameY = 54;      // nom en petite police sous la vignette, comme sur la DT2 ; valeur en clair a droite
    // Bandeau droit (13.C) : le fondu depuis le bord gauche, puis le repere de la scene, cale a droite.
    // Largeur du fondu fixe, sur le nom le plus long : 256 - 3 - 3 - 94 (`FREEZE H`) - 8 = 148.
    constexpr int sceneW = (8 * (Screen::glyphWidth + 1) - 1) * scale; // 94
    constexpr int faderX = margin;
    constexpr int faderW = mk2::width - 2 * margin - sceneW - 8;
    constexpr int cursorW = 12;
    constexpr int menuY = 18;
    constexpr int menuLines = 3;   // a la place des cases de l'ecran gauche
    constexpr int menuPitch = 15;

    /** Case de rang `i` (de 0 a 7), au-dessus de son encodeur : vignette, reperes des verrous, nom. */
    void drawCell (Screen& screen, int column, int i, const Status& status) noexcept
    {
        const int x = column * cellW + margin;
        const int held = status.heldSide;
        // La case montre le parametre de son gabarit ; pendant un choix, le candidat en gros et en video inverse, sans vignette.
        const int position = i;
        const bool picking = status.pickCase == position;
        i = picking ? status.pickParam : status.cases[(std::size_t) position];
        const char* name = i == param::none ? "--" : param::names[(std::size_t) i];
        if (picking)
        {
            screen.fill (x - 1, pickY - 2, Screen::textWidth (name, scale) + 2, Screen::glyphHeight * scale + 4);
            screen.text (x, pickY, name, scale, false);
            return;
        }
        screen.text (x, nameY, name);
        if (i == param::none)
            return;

        auto lockedIn = [&status] (int side, int index) { return (status.lockMask[(std::size_t) side] >> index & 1u) != 0; };
        // Scene tenue : le bout qu'on regle, le depart si le fader est cote A (le cote A de l'etat
        // porte alors les departs), l'arrivee sinon (SPEC.md, « Slice 14 », proposition 7).
        const int end = held >= 0 && status.heldStart ? 0 : held;
        if (held >= 0 && ! lockedIn (end, i)) // scene tenue, rien de sauve de ce bout : le nom seul
            return;
        // Scene tenue : la vignette montre ce qui est sauve, et les valeurs jouees pour le reste.
        ParamValues values = status.params;
        if (held >= 0)
            for (int k = 0; k < param::count; ++k)
                if (lockedIn (end, k))
                    values[(std::size_t) k] = status.locks[(std::size_t) end][(std::size_t) k];

        icon::draw (screen, x, iconY, i, values, status);
        char shown[8];
        if (icon::label (i, values, status, shown, sizeof shown))
            screen.text (x + icon::width - Screen::textWidth (shown), nameY, shown);

        const int travel = icon::width - markW;
        for (int side = 0; held < 0 && side < 2; ++side)
            if (lockedIn (side, i))
            {
                const float v = status.locks[(std::size_t) side][(std::size_t) i];
                const int at = param::bipolar[(std::size_t) i] ? x + travel / 2 + (int) std::lround (v * (float) (travel / 2))
                                                               : x + (int) std::lround (v * (float) travel);
                screen.fill (at, markY + side * markPitch, markW, markH);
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
    // Repli par mr-brain : il ne connait que 16 pads, on lui donne la page courante.
    // Transitoire jusqu'a la 13.E : la page de 16 qui contient la banque courante.
    const int first = status.bank / 2 * 16;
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

    // Ecran droit, bandeau : le fondu, puis le repere de la scene en B, en video inverse tant qu'elle est tenue.
    {
        const bool held = status.heldSide == Scenes::b;
        char name[12];
        sceneText (status.scene[Scenes::b], name, sizeof name);
        const int w = Screen::textWidth (name, scale);
        const int x = mk2::width - margin - w;
        if (held)
            right.fill (x - 2, bandY - 1, w + 4, bandH + 2);
        right.text (x, bandY, name, scale, ! held);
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

} // namespace misstrack

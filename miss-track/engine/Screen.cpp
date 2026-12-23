#include "engine/Screen.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace misstrack
{

namespace
{
    constexpr int margin = 2;
    constexpr int stateY = 1;   // tempo a gauche, etat au centre, longueur a droite
    constexpr int cellW = Screen::width / 4;
    constexpr int cellY = 11;   // premiere rangee de cases
    constexpr int cellH = 16;   // nom (7), espace, barre (5)
    constexpr int barY = 9;     // barre, depuis le haut de la case
    constexpr int barH = 5;
    constexpr int barW = cellW - 4;
    constexpr int faderY = 50;
    constexpr int faderX = 28;  // de part et d'autre : A:01, B:02
    constexpr int faderW = Screen::width - 2 * faderX;
    constexpr int faderH = 9;
    constexpr int cursorW = 6;
    constexpr int menuLines = 4; // lignes visibles, a la place des deux rangees de cases
    constexpr int menuPitch = 8;
}

void sceneText (int scene, char* out, std::size_t size) noexcept
{
    if (scene < 0 || scene >= Scenes::count)
        std::snprintf (out, size, "--");
    else
        std::snprintf (out, size, "%s %c", Scenes::typeNames[(std::size_t) (scene % Scenes::types)], (char) ('A' + scene / Scenes::types));
}

void slotText (int side, int scene, char* out, std::size_t size) noexcept
{
    if (scene < 0)
        std::snprintf (out, size, "%c:--", side == 0 ? 'A' : 'B');
    else
        std::snprintf (out, size, "%c:%02d", side == 0 ? 'A' : 'B', scene % 100 + 1);
}

void drawMenuLines (Screen& screen, const menu::View& view, const std::array<int, 2>& scenes,
                    int top, int lines, int pitch, int scale) noexcept
{
    const int count = menu::lineCount (view.page);
    const int first = std::max (0, std::min (view.cursor - (lines - 1), count - lines)); // la liste defile sous le curseur
    const int bandH = Screen::glyphHeight * scale + 2;
    const int side = margin * scale;
    for (int row = 0; row < lines && first + row < count; ++row)
    {
        const int line = first + row;
        const int y = top + row * pitch;
        const bool chosen = line == view.cursor;
        const int setting = menu::settingOf (view.page, line);
        const auto action = menu::actionOf (view.page, line);
        const bool confirming = chosen && view.confirming && action != menu::Action::none;
        const bool number = view.page == menu::Page::project && line == menu::projectLine; // `PROJ 3`
        const bool editing = (chosen && view.editing && (setting >= 0 || number)) || confirming;

        if (chosen && ! editing)
            screen.fill (0, y - 1, screen.columns(), bandH);
        char name[20];
        if (action != menu::Action::clearSceneB)
            std::snprintf (name, sizeof name, "%s", menu::lineName (view.page, line));
        else // la ligne dit quelle scene de la banque elle vide
        {
            char place[12];
            sceneText (scenes[1], place, sizeof place); // `CLR RISER C`
            std::snprintf (name, sizeof name, "CLR %s", place);
        }
        screen.text (side, y, name, scale, ! (chosen && ! editing));

        if (setting >= 0 || confirming || number)
        {
            char value[8];
            if (confirming)
                std::snprintf (value, sizeof value, "%s", menu::confirmText);
            else if (number)
                std::snprintf (value, sizeof value, "%d", view.project + 1);
            else
                menu::valueText (setting, view.values[(std::size_t) setting], value, sizeof value);
            const int w = Screen::textWidth (value, scale);
            const int x = screen.columns() - side - w;
            if (editing)
                screen.fill (x - 2 * scale, y - 1, w + 4 * scale, bandH);
            screen.text (x, y, value, scale, ! chosen);
        }
    }
}

void tempoText (const Status& status, char* out, std::size_t size) noexcept
{
    if (status.bpm > 0.0)
        std::snprintf (out, size, "%.1f", status.bpm);
    else
        std::snprintf (out, size, "---");
}

void stateText (const Status& status, char* out, std::size_t size) noexcept
{
    if (size > 0)
        out[0] = 0;
    if (status.loop)
    {
        if (status.recapturePending)
            std::snprintf (out, size, "RECAP");
        else if (status.bpm > 0.0 && status.loopBpm > 0.0 && std::abs (status.bpm - status.loopBpm) >= 0.5)
            std::snprintf (out, size, "LOOP %.0f", status.loopBpm); // la clock s'ecarte du tempo de la capture
        else
            std::snprintf (out, size, "LOOP");
    }
    else if (status.bpm > 0.0 && ! status.clockRunning)
        std::snprintf (out, size, "STOP");
    else if (status.bpm > 0.0 && ! status.countedFromStart)
        std::snprintf (out, size, "START ?"); // mesures comptees sans Start vu
    else if (status.bpm > 0.0 && status.audioSync)
        std::snprintf (out, size, "AUDIO"); // clock tiree de l'audio, faute de clock MIDI
}

void drawStatus (Screen& screen, const Status& status) noexcept
{
    screen.clear();

    // Ligne d'etat : tempo, etat de la boucle ou du transport, longueur de la prochaine capture.
    char tempo[8];
    tempoText (status, tempo, sizeof tempo);
    screen.text (margin, stateY, tempo);

    char length[8];
    std::snprintf (length, sizeof length, "%d BAR", status.lengthBars);
    screen.text (Screen::width - margin - Screen::textWidth (length), stateY, length);

    char label[12];
    stateText (status, label, sizeof label);
    screen.text ((Screen::width - Screen::textWidth (label)) / 2 + 2, stateY, label);

    if (status.menu.page != menu::Page::closed)
        drawMenuLines (screen, status.menu, status.scene, cellY, menuLines, menuPitch, 1);

    // Deux rangees de 4 cases, disposees comme les encodeurs : nom court et barre de la valeur.
    // A ou B tenu : les cases montrent la scene de cet emplacement, sans barre la ou rien n'est verrouille.
    const int held = status.heldSide;
    for (int position = 0; status.menu.page == menu::Page::closed && position < param::cases; ++position)
    {
        const int x = (position % 4) * cellW + margin;
        const int y = cellY + (position / 4) * cellH;
        const int inner = barW - 2;
        // La case montre le parametre de son gabarit ; pendant un choix, le candidat en video inverse, sans barre.
        const bool picking = status.pickCase == position;
        const int i = picking ? status.pickParam : status.cases[(std::size_t) position];
        const char* name = i == param::none ? "--" : param::names[(std::size_t) i];
        if (picking)
        {
            screen.fill (x - 1, y - 1, Screen::textWidth (name) + 2, Screen::glyphHeight + 2);
            screen.text (x, y, name, 1, false);
            continue;
        }
        screen.text (x, y, name);
        if (i == param::none)
            continue;
        const bool isBipolar = param::bipolar[(std::size_t) i];

        auto lockedIn = [&status, i] (int side) { return (status.lockMask[(std::size_t) side] >> i & 1u) != 0; };
        if (held >= 0 && ! lockedIn (held))
            continue;
        const float value = held >= 0 ? status.locks[(std::size_t) held][(std::size_t) i] : status.params[(std::size_t) i];
        char shown[8];
        if (param::valueText (i, value, shown, sizeof shown, status.menu.values[menu::retrigMode] == 1)) // GATE2, COMB2... : la valeur en texte, sans barre
        {
            screen.text (x, y + barY - 1, shown);
            continue;
        }
        screen.frame (x, y + barY, barW, barH);

        // Reperes des verrous, valeurs jouees a l'ecran : A au-dessus de la barre, B dessous.
        for (int side = 0; held < 0 && side < 2; ++side)
            if (lockedIn (side))
            {
                const float v = status.locks[(std::size_t) side][(std::size_t) i];
                const int at = isBipolar ? x + 1 + inner / 2 + (int) std::lround (v * (float) (inner / 2 - 1))
                                         : x + 1 + (int) std::lround (v * (float) (inner - 1));
                screen.fill (at, side == 0 ? y + barY - 2 : y + barY + barH, 1, 2);
            }

        if (isBipolar) // barre qui part du centre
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

    // Scenes en place, de part et d'autre du fondu ; l'emplacement tenu en video inverse.
    for (int side = 0; side < 2; ++side)
    {
        char name[8];
        slotText (side, status.scene[(std::size_t) side], name, sizeof name);
        const int w = Screen::textWidth (name);
        const int x = side == 0 ? margin : Screen::width - margin - w;
        if (held == side)
            screen.fill (x - 1, faderY, w + 2, faderH);
        screen.text (x, faderY + 1, name, 1, held != side);
    }
    screen.frame (faderX, faderY, faderW, faderH);
    const int travel = faderW - 2 - cursorW;
    const int steps = status.faderSteps > 0 ? status.faderSteps : 1;
    screen.fill (faderX + 1 + status.fader * travel / steps, faderY + 1, cursorW, faderH - 2);
}

} // namespace misstrack

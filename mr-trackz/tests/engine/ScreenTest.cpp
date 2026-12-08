#include "engine/Screen.h"

#include <catch2/catch_test_macros.hpp>

#include <string_view>

using mrtrackz::Screen;
using mrtrackz::Status;

namespace
{
    int lit (const Screen& s, int x, int y, int w, int h)
    {
        int n = 0;
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i)
                n += s.get (x + i, y + j) ? 1 : 0;
        return n;
    }
}

TEST_CASE ("pixels, bords compris", "[screen]")
{
    Screen s;
    s.set (0, 0);
    s.set (127, 63);
    s.set (200, 10); // hors ecran : ignore
    REQUIRE (s.get (0, 0));
    REQUIRE (s.get (127, 63));
    REQUIRE (lit (s, 0, 0, Screen::width, Screen::height) == 2);
    s.clear();
    REQUIRE (lit (s, 0, 0, Screen::width, Screen::height) == 0);
}

TEST_CASE ("tous les signes de l'ecran ont un dessin", "[screen]")
{
    for (char c : std::string_view ("0123456789.- BAR LOOP RECAP STOP START ? A B FILT DLY FRZ RTRG SPD KILL LOFI REV"))
        REQUIRE (Screen::hasGlyph (c));
    REQUIRE_FALSE (Screen::hasGlyph ('z'));
    REQUIRE (Screen::textWidth ("160.0 BAR") == 9 * 6 - 1);
    REQUIRE (Screen::textWidth ("AB", 2) == 22);
}

TEST_CASE ("le curseur du fondu va de la butee A a la butee B", "[screen]")
{
    Screen s;
    Status st;
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;

    st.fader = 0;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 13, 51, 6, 7) == 42);    // curseur plein contre le bord gauche
    REQUIRE (lit (s, 109, 51, 6, 7) == 0);

    st.fader = st.faderSteps;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 13, 51, 6, 7) == 0);
    REQUIRE (lit (s, 109, 51, 6, 7) == 42);   // contre le bord droit
}

TEST_CASE ("LOOP ne s'affiche qu'avec une boucle figee, sur la ligne d'etat", "[screen]")
{
    Screen s;
    Status st;
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 34, 1, 60, 7) == 0);

    st.loop = true;
    st.loopBars = 2;
    st.loopBpm = 160.0;
    mrtrackz::drawStatus (s, st);
    const int same = lit (s, 34, 1, 60, 7);
    REQUIRE (same > 0);

    st.bpm = 142.0; // LOOP 160 : la clock s'ecarte du tempo de la capture
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 34, 1, 60, 7) > same);
    REQUIRE (Screen::textWidth ("160.0") + Screen::textWidth ("LOOP 160") + Screen::textWidth ("4 BAR") + 12 <= Screen::width);
}

TEST_CASE ("une case par parametre : la barre suit la valeur, du centre pour un bipolaire", "[screen]")
{
    Screen s;
    Status st;
    mrtrackz::drawStatus (s, st);
    // KILL : 6e case, rangee du bas, 2e colonne ; interieur de la barre en (35, 37), 26 x 3
    REQUIRE (lit (s, 35, 37, 26, 3) == 0);
    REQUIRE (lit (s, 34, 27, 28, 7) > 0); // son nom

    st.params[mrtrackz::param::kill] = 1.0f;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 35, 37, 26, 3) == 26 * 3);

    st.params[mrtrackz::param::kill] = 0.5f;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 35, 37, 26, 3) == 13 * 3);

    // FILT : 1re case, interieur en (3, 21) ; le repere du centre occupe la colonne 16
    st.params[mrtrackz::param::filt] = -1.0f;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 3, 21, 13, 3) == 13 * 3);
    REQUIRE (lit (s, 17, 21, 12, 3) == 0);

    st.params[mrtrackz::param::filt] = 1.0f;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 3, 21, 13, 3) == 0);
    REQUIRE (lit (s, 17, 21, 12, 3) == 12 * 3);
}

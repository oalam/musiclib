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
    for (char c : std::string_view ("0123456789.- BPM BAR LOOP RECAP STOP START ? A B"))
        REQUIRE (Screen::hasGlyph (c));
    REQUIRE_FALSE (Screen::hasGlyph ('z'));
    REQUIRE (Screen::textWidth ("160.0 BPM") == 9 * 6 - 1);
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

TEST_CASE ("LOOP ne s'affiche qu'avec une boucle figee", "[screen]")
{
    Screen s;
    Status st;
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 0, 24, Screen::width, 14) == 0);

    st.loop = true;
    st.loopBars = 2;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 0, 24, Screen::width, 14) > 0);
}

TEST_CASE ("LOOP porte le tempo de sa capture quand la clock s'en ecarte", "[screen]")
{
    Screen s;
    Status st;
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;
    st.loop = true;
    st.loopBars = 2;
    st.loopBpm = 160.0;
    mrtrackz::drawStatus (s, st);
    const int same = lit (s, 0, 24, Screen::width, 14);

    st.bpm = 142.0; // LOOP 160
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 0, 24, Screen::width, 14) > same);
    REQUIRE (Screen::textWidth ("LOOP 160", 2) <= Screen::width);
}

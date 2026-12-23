#include "screen/Screen.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>

using screen::Screen;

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
    for (char c : std::string_view ("0123456789.- BAR LOOP RECAP STOP START ? A B FILT DLY FRZ RTRG SPD KILL LOFI REV"
                                    " BACK FX DLY TIME DLY FBK FILT RES RTRG DIV 3/16 100%"
                                    " PROJECT PROJ SCENE LOAD SAVE ABCDEFGHIJKLMNOPQRSTUVWXYZ"))
        REQUIRE (Screen::hasGlyph (c));
    REQUIRE_FALSE (Screen::hasGlyph ('z'));
    REQUIRE (Screen::textWidth ("160.0 BAR") == 9 * 6 - 1);
    REQUIRE (Screen::textWidth ("AB", 2) == 22);
}

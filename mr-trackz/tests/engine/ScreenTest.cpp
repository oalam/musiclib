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
    for (char c : std::string_view ("0123456789.- BAR LOOP RECAP STOP START ? A B FILT DLY FRZ RTRG SPD KILL LOFI REV"
                                    " BACK FX DLY TIME DLY FBK FILT RES RTRG DIV 3/16 100%"))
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

TEST_CASE ("menu ouvert : ses lignes a la place des cases, ligne choisie en video inverse", "[screen][menu]")
{
    namespace menu = mrtrackz::menu;
    Screen s;
    Status st;
    st.params[mrtrackz::param::kill] = 1.0f;
    mrtrackz::drawStatus (s, st);
    const int fader = lit (s, 0, 50, Screen::width, 14);

    st.menu.page = menu::Page::root; // BACK choisie, FX dessous
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 35, 37, 26, 3) == 0);                    // plus de barre de KILL
    REQUIRE (lit (s, 0, 50, Screen::width, 14) == fader);     // le fondu reste a l'ecran
    REQUIRE (lit (s, 0, 10, Screen::width, 9) > 128 * 9 / 2); // bandeau allume sur la ligne 0
    const int plain = lit (s, 0, 19, Screen::width, 8);       // FX, en clair
    REQUIRE (plain > 0);
    REQUIRE (plain < 60);
    REQUIRE (lit (s, 0, 27, Screen::width, 16) == 0);         // 2 lignes seulement

    st.menu.cursor = 1;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 0, 11, Screen::width, 7) < 80);
    REQUIRE (lit (s, 0, 19, Screen::width, 7) > 128 * 7 / 2);

    // Page FX, DLY FBK en edition : son nom en clair, sa valeur seule en video inverse.
    st.menu.page = menu::Page::fx;
    st.menu.cursor = 2;
    st.menu.editing = true;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 0, 27, 60, 7) < 150);
    REQUIRE (lit (s, 0, 27, 60, 7) > 0);
    REQUIRE (lit (s, 108, 26, 18, 9) > 18 * 9 / 2);
    REQUIRE (lit (s, 0, 35, Screen::width, 7) > 0); // 4e ligne visible : FILT RES

    // Derniere ligne choisie : la liste defile, RTRG DIV en bas, BACK sorti de l'ecran.
    st.menu.editing = false;
    st.menu.cursor = 4;
    mrtrackz::drawStatus (s, st);
    REQUIRE (lit (s, 0, 34, Screen::width, 9) > 128 * 9 / 2);
    REQUIRE (lit (s, 0, 11, Screen::width, 7) < 150);
}

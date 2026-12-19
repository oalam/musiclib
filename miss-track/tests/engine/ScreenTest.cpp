#include "engine/Screen.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>

using misstrack::Screen;
using misstrack::Status;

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

TEST_CASE ("le curseur du fondu va de la butee A a la butee B", "[screen]")
{
    Screen s;
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;

    st.fader = 0;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 29, 51, 6, 7) == 42);    // curseur plein contre le bord gauche
    REQUIRE (lit (s, 93, 51, 6, 7) == 0);

    st.fader = st.faderSteps;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 29, 51, 6, 7) == 0);
    REQUIRE (lit (s, 93, 51, 6, 7) == 42);   // contre le bord droit
}

TEST_CASE ("LOOP ne s'affiche qu'avec une boucle figee, sur la ligne d'etat", "[screen]")
{
    Screen s;
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 34, 1, 60, 7) == 0);

    st.loop = true;
    st.loopBars = 2;
    st.loopBpm = 160.0;
    misstrack::drawStatus (s, st);
    const int same = lit (s, 34, 1, 60, 7);
    REQUIRE (same > 0);

    st.bpm = 142.0; // LOOP 160 : la clock s'ecarte du tempo de la capture
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 34, 1, 60, 7) > same);
    REQUIRE (Screen::textWidth ("160.0") + Screen::textWidth ("LOOP 160") + Screen::textWidth ("4 BAR") + 12 <= Screen::width);
}

TEST_CASE ("une case par parametre : la barre suit la valeur, du centre pour un bipolaire", "[screen]")
{
    Screen s;
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    misstrack::drawStatus (s, st);
    // KILL : 6e case, rangee du bas, 2e colonne ; interieur de la barre en (35, 37), 26 x 3
    REQUIRE (lit (s, 35, 37, 26, 3) == 0);
    REQUIRE (lit (s, 34, 27, 28, 7) > 0); // son nom

    st.params[misstrack::param::kill] = 1.0f;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 35, 37, 26, 3) == 26 * 3);

    st.params[misstrack::param::kill] = 0.5f;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 35, 37, 26, 3) == 13 * 3);

    // FILT : 1re case, interieur en (3, 21) ; le repere du centre occupe la colonne 16
    st.params[misstrack::param::filt] = -1.0f;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 3, 21, 13, 3) == 13 * 3);
    REQUIRE (lit (s, 17, 21, 12, 3) == 0);

    st.params[misstrack::param::filt] = 1.0f;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 3, 21, 13, 3) == 0);
    REQUIRE (lit (s, 17, 21, 12, 3) == 12 * 3);
}

TEST_CASE ("menu ouvert : ses lignes a la place des cases, ligne choisie en video inverse", "[screen][menu]")
{
    namespace menu = misstrack::menu;
    Screen s;
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.params[misstrack::param::kill] = 1.0f;
    misstrack::drawStatus (s, st);
    const int fader = lit (s, 0, 50, Screen::width, 14);

    st.menu.page = menu::Page::root; // BACK choisie, FX, SCENE et PROJECT dessous
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 35, 37, 26, 3) < 26 * 3);                // plus de barre de KILL (la ligne PROJECT passe la)
    REQUIRE (lit (s, 0, 50, Screen::width, 14) == fader);     // le fondu reste a l'ecran
    REQUIRE (lit (s, 0, 10, Screen::width, 9) > 128 * 9 / 2); // bandeau allume sur la ligne 0
    const int plain = lit (s, 0, 19, Screen::width, 8);       // FX, en clair
    REQUIRE (plain > 0);
    REQUIRE (plain < 60);
    REQUIRE (lit (s, 0, 27, Screen::width, 8) > 0);           // SCENE
    REQUIRE (lit (s, 0, 35, Screen::width, 8) > 0);           // PROJECT, 4e et derniere ligne

    st.menu.cursor = 1;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 0, 11, Screen::width, 7) < 80);
    REQUIRE (lit (s, 0, 19, Screen::width, 7) > 128 * 7 / 2);

    // Page FX, DLY FBK en edition : son nom en clair, sa valeur seule en video inverse.
    st.menu.page = menu::Page::fx;
    st.menu.cursor = 2;
    st.menu.editing = true;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 0, 27, 60, 7) < 150);
    REQUIRE (lit (s, 0, 27, 60, 7) > 0);
    REQUIRE (lit (s, 108, 26, 18, 9) > 18 * 9 / 2);
    REQUIRE (lit (s, 0, 35, Screen::width, 7) > 0); // 4e ligne visible : FILT RES

    // Derniere ligne choisie : la liste defile, RTRG DIV en bas, BACK sorti de l'ecran.
    st.menu.editing = false;
    st.menu.cursor = 4;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 0, 34, Screen::width, 9) > 128 * 9 / 2);
    REQUIRE (lit (s, 0, 11, Screen::width, 7) < 150);
}

TEST_CASE ("menu SCENE : la question de confirmation seule en video inverse, a droite de la ligne", "[screen][menu][scenes]")
{
    namespace menu = misstrack::menu;
    Screen s;
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.menu.page = menu::Page::scene;
    st.menu.cursor = 1; // CLR A choisie : bandeau allume, rien a droite
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 0, 18, Screen::width, 9) > 128 * 9 / 2);
    const int plainB = lit (s, 0, 27, Screen::width, 8); // CLR B, en clair
    REQUIRE (plainB > 0);

    st.menu.confirming = true; // CLR A en clair, `OK ?` en video inverse
    misstrack::drawStatus (s, st);
    const int w = Screen::textWidth (menu::confirmText);
    REQUIRE (lit (s, 0, 19, 60, 7) > 0);
    REQUIRE (lit (s, 0, 19, 60, 7) < 150);
    REQUIRE (lit (s, 60, 18, Screen::width - 60 - w - 4, 9) == 0);
    REQUIRE (lit (s, Screen::width - w - 4, 18, w + 4, 9) > (w + 4) * 9 / 2);
    REQUIRE (lit (s, 0, 27, Screen::width, 8) == plainB); // la ligne voisine ne change pas

    st.menu.cursor = 2; // la question suit la ligne choisie
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, Screen::width - w - 4, 18, w + 4, 8) == 0); // le pave de la ligne suivante commence a y = 26
    REQUIRE (lit (s, Screen::width - w - 4, 26, w + 4, 9) > (w + 4) * 9 / 2);
}

TEST_CASE ("scenes : numeros autour du fondu, reperes A et B, scene tenue dans les cases", "[screen][scenes]")
{
    Screen s;
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.params[misstrack::param::kill] = 0.5f;
    misstrack::drawStatus (s, st);
    const int nameA = lit (s, 1, 50, 25, 9), nameB = lit (s, 102, 50, 25, 9);
    REQUIRE (nameA > 0); // A:01
    REQUIRE (nameB > 0); // B:02
    REQUIRE (lit (s, 34, 34, 28, 2) == 0); // aucun repere au-dessus de la barre de KILL
    REQUIRE (lit (s, 34, 41, 28, 2) == 0); // ni dessous

    st.scene = { 6, 11 };
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 1, 50, 25, 9) != nameA); // A:07

    // KILL verrouille a fond en B : repere sous la barre, a son bout droit ; rien au-dessus.
    st.lockMask[1] = 1u << misstrack::param::kill;
    st.locks[1][misstrack::param::kill] = 1.0f;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 34, 34, 28, 2) == 0);
    REQUIRE (lit (s, 60, 41, 1, 2) == 2);
    REQUIRE (lit (s, 35, 37, 26, 3) == 13 * 3); // la barre reste la valeur jouee

    // B tenu : son nom en video inverse, la barre de KILL montre le verrou, les cases sans verrou n'ont plus de barre.
    st.heldSide = 1;
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 102, 50, 25, 9) > 25 * 9 / 2);
    REQUIRE (lit (s, 35, 37, 26, 3) == 26 * 3);
    REQUIRE (lit (s, 34, 41, 28, 2) == 0);     // plus de repere
    REQUIRE (lit (s, 2, 20, 28, 5) == 0);      // FILT : nom seul
    REQUIRE (lit (s, 2, 11, 28, 7) > 0);

    st.heldSide = 0; // A tenu : rien de verrouille dans sa scene
    misstrack::drawStatus (s, st);
    REQUIRE (lit (s, 34, 36, 28, 5) == 0);
}

TEST_CASE ("boite : la case montre le parametre de son gabarit, -- pour une case vide, candidat en video inverse", "[screen][gabarit]")
{
    auto region = [] (const misstrack::Screen& s, int position)
    {
        std::vector<bool> out;
        for (int y = 10; y < 26; ++y)
            for (int x = 0; x < 32; ++x)
                out.push_back (s.get ((position % 4) * 32 + x, y + (position / 4) * 16));
        return out;
    };
    misstrack::Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    misstrack::Screen plain;
    misstrack::drawStatus (plain, st);

    st.cases[0] = misstrack::param::kill;
    st.cases[5] = misstrack::param::none;
    misstrack::Screen moved;
    misstrack::drawStatus (moved, st);
    REQUIRE (region (moved, 0) == region (plain, 5)); // KILL, tel qu'il etait en case 6
    REQUIRE (region (moved, 5) != region (plain, 5));

    st.pickCase = 1;
    st.pickParam = misstrack::param::rev;
    misstrack::Screen picking;
    misstrack::drawStatus (picking, st);
    REQUIRE (picking.get (1, 10) == false);
    REQUIRE (picking.get (33, 10)); // fond allume de la case 2
    REQUIRE (region (picking, 0) == region (moved, 0));
}

TEST_CASE ("boite : GATE2 et COMB2 montrent leur valeur en texte, sans barre", "[screen][gabarit]")
{
    char text[8];
    REQUIRE (misstrack::param::valueText (misstrack::param::gate2, 0.3f, text, sizeof text));
    REQUIRE (std::string_view (text) == "3/16");
    REQUIRE (misstrack::param::valueText (misstrack::param::gate2, 0.5f, text, sizeof text));
    REQUIRE (std::string_view (text) == "1/8");
    REQUIRE (misstrack::param::valueText (misstrack::param::gate2, 0.6f, text, sizeof text));
    REQUIRE (std::string_view (text) == "1/8T");
    REQUIRE (misstrack::param::valueText (misstrack::param::comb2, misstrack::param::value (misstrack::param::comb2, misstrack::param::neutral (misstrack::param::comb2)), text, sizeof text));
    REQUIRE (std::string_view (text) == "F2");
    REQUIRE (misstrack::param::valueText (misstrack::param::comb2, 22.5f / 37.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "A#3");
    REQUIRE (misstrack::param::valueText (misstrack::param::comb2, 1.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "C5");
    REQUIRE_FALSE (misstrack::param::valueText (misstrack::param::duck2, 0.5f, text, sizeof text));
    // LFO2 (10.H) : la periode en texte ; LFO garde sa barre.
    REQUIRE (misstrack::param::valueText (misstrack::param::lfo2, 0.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "8B");
    REQUIRE (misstrack::param::valueText (misstrack::param::lfo2, misstrack::param::value (misstrack::param::lfo2, misstrack::param::neutral (misstrack::param::lfo2)), text, sizeof text));
    REQUIRE (std::string_view (text) == "1B");
    REQUIRE (misstrack::param::valueText (misstrack::param::lfo2, 1.0f, text, sizeof text));
    REQUIRE (std::string_view (text) == "1/16");
    REQUIRE_FALSE (misstrack::param::valueText (misstrack::param::lfo, 0.5f, text, sizeof text));
    // RTRG en mode ROLL (10.E) : la duree du cycle ; a 0 et en mode STEP, la barre.
    REQUIRE (misstrack::param::valueText (misstrack::param::rtrg, 0.2f, text, sizeof text, true));
    REQUIRE (std::string_view (text) == "4B");
    REQUIRE (misstrack::param::valueText (misstrack::param::rtrg, 0.5f, text, sizeof text, true));
    REQUIRE (std::string_view (text) == "2B");
    REQUIRE (misstrack::param::valueText (misstrack::param::rtrg, 1.0f, text, sizeof text, true));
    REQUIRE (std::string_view (text) == "1B");
    REQUIRE_FALSE (misstrack::param::valueText (misstrack::param::rtrg, 0.0f, text, sizeof text, true));
    REQUIRE_FALSE (misstrack::param::valueText (misstrack::param::rtrg, 0.5f, text, sizeof text));
    REQUIRE_FALSE (misstrack::param::valueText (misstrack::param::scat, 0.5f, text, sizeof text, true));

    // Case 1 : COMB2 a deux notes donne deux dessins ; DUCK2 garde sa barre (cadre de 28 pixels de large).
    misstrack::Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.cases[0] = misstrack::param::comb2;
    st.params[misstrack::param::comb2] = 5.5f / 37.0f;
    misstrack::Screen low, high, bar;
    misstrack::drawStatus (low, st);
    st.params[misstrack::param::comb2] = 22.5f / 37.0f;
    misstrack::drawStatus (high, st);
    REQUIRE (lit (low, 0, 19, 32, 7) != lit (high, 0, 19, 32, 7));
    REQUIRE (lit (low, 2, 20, 28, 1) < 28); // pas de cadre de barre
    st.cases[0] = misstrack::param::duck2;
    misstrack::drawStatus (bar, st);
    REQUIRE (lit (bar, 2, 20, 28, 1) == 28);
}

TEST_CASE ("ligne d'etat : AUDIO quand la clock vient de l'audio, sous LOOP", "[screen]")
{
    Status st;
    st.bpm = 160.0;
    st.clockRunning = true;
    st.countedFromStart = true;
    char text[12];
    misstrack::stateText (st, text, sizeof text);
    REQUIRE (std::string (text).empty());

    st.audioSync = true;
    misstrack::stateText (st, text, sizeof text);
    REQUIRE (std::string (text) == "AUDIO");

    st.loop = true;
    st.loopBpm = 160.0;
    misstrack::stateText (st, text, sizeof text);
    REQUIRE (std::string (text) == "LOOP");
}

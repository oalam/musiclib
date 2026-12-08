#include "engine/Menu.h"

#include <catch2/catch_test_macros.hpp>

#include <string_view>

using mrtrackz::Menu;
namespace menu = mrtrackz::menu;

namespace
{
    std::string_view shown (int setting, int value)
    {
        static char text[8];
        menu::valueText (setting, value, text, sizeof text);
        return text;
    }
}

TEST_CASE ("ferme au depart, reglages a leur valeur par defaut", "[menu]")
{
    Menu m;
    REQUIRE_FALSE (m.isOpen());
    REQUIRE (m.values()[menu::delayTime] == 2);      // 3/16
    REQUIRE (m.values()[menu::delayFeedback] == 50);
    REQUIRE (m.values()[menu::resonance] == 20);
    REQUIRE (m.values()[menu::retrigDivision] == 1); // 1/8
    REQUIRE (menu::delayTicks[2] == 18);
    REQUIRE (menu::retrigTicks[1] == 12);
    REQUIRE_FALSE (m.turn (3)); // ferme : la molette ne le concerne pas
    REQUIRE_FALSE (m.isOpen());
}

TEST_CASE ("racine BACK / FX, puis les 4 reglages", "[menu]")
{
    Menu m;
    m.press();
    REQUIRE (m.view().page == menu::Page::root);
    REQUIRE (m.view().cursor == 0);
    REQUIRE (menu::lineCount (menu::Page::root) == 2);
    REQUIRE (std::string_view (menu::lineName (menu::Page::root, 0)) == "BACK");
    REQUIRE (std::string_view (menu::lineName (menu::Page::root, 1)) == "FX");

    m.turn (5); // bute sur la derniere ligne
    REQUIRE (m.view().cursor == 1);
    m.press();
    REQUIRE (m.view().page == menu::Page::fx);
    REQUIRE (m.view().cursor == 0);
    REQUIRE (menu::lineCount (menu::Page::fx) == 5);
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 1)) == "DLY TIME");
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 4)) == "RTRG DIV");
    REQUIRE (menu::settingOf (menu::Page::fx, 0) == -1);
    REQUIRE (menu::settingOf (menu::Page::fx, 2) == menu::delayFeedback);

    m.turn (-3); // bute sur BACK
    REQUIRE (m.view().cursor == 0);
    m.press();   // BACK : retour a la racine, sur FX
    REQUIRE (m.view().page == menu::Page::root);
    REQUIRE (m.view().cursor == 1);
    m.turn (-1);
    m.press();   // BACK a la racine : ferme
    REQUIRE_FALSE (m.isOpen());
}

TEST_CASE ("edition : la molette change la valeur, par pas, entre ses butees", "[menu]")
{
    Menu m;
    m.press();
    m.turn (1);
    m.press();
    m.turn (2); // DLY FBK
    REQUIRE_FALSE (m.turn (0));
    m.press();
    REQUIRE (m.view().editing);
    REQUIRE (m.turn (1));
    REQUIRE (m.values()[menu::delayFeedback] == 55);
    REQUIRE (m.view().cursor == 2); // le curseur ne bouge pas en edition
    m.turn (40);
    REQUIRE (m.values()[menu::delayFeedback] == 100);
    REQUIRE_FALSE (m.turn (1)); // en butee : rien ne change
    m.turn (-40);
    REQUIRE (m.values()[menu::delayFeedback] == 0);
    m.press();
    REQUIRE_FALSE (m.view().editing);

    m.turn (2); // RTRG DIV
    m.press();
    m.turn (9);
    REQUIRE (m.values()[menu::retrigDivision] == 3); // 1/32
    m.turn (-9);
    REQUIRE (m.values()[menu::retrigDivision] == 0); // 1/4
}

TEST_CASE ("close referme tout et garde les reglages", "[menu]")
{
    Menu m;
    m.press();
    m.turn (1);
    m.press();
    m.turn (1);
    m.press();
    m.turn (-2); // DLY TIME : 1/16
    m.close();
    REQUIRE_FALSE (m.isOpen());
    REQUIRE_FALSE (m.view().editing);
    REQUIRE (m.values()[menu::delayTime] == 0);
    m.press(); // rouvert a la racine, hors edition
    REQUIRE (m.view().page == menu::Page::root);
    REQUIRE (m.view().cursor == 0);
}

TEST_CASE ("valeurs telles qu'elles s'affichent", "[menu]")
{
    REQUIRE (shown (menu::delayTime, 0) == "1/16");
    REQUIRE (shown (menu::delayTime, 2) == "3/16");
    REQUIRE (shown (menu::delayTime, 3) == "1/4");
    REQUIRE (shown (menu::retrigDivision, 0) == "1/4");
    REQUIRE (shown (menu::retrigDivision, 3) == "1/32");
    REQUIRE (shown (menu::delayFeedback, 50) == "50%");
    REQUIRE (shown (menu::resonance, 100) == "100%");
}

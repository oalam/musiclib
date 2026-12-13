#include "engine/Menu.h"

#include <catch2/catch_test_macros.hpp>

#include <string_view>

using misstrack::Menu;
namespace menu = misstrack::menu;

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

TEST_CASE ("racine BACK / FX / SCENE, puis les 10 reglages de FX", "[menu]")
{
    Menu m;
    m.press();
    REQUIRE (m.view().page == menu::Page::root);
    REQUIRE (m.view().cursor == 0);
    REQUIRE (menu::lineCount (menu::Page::root) == 4);
    REQUIRE (std::string_view (menu::lineName (menu::Page::root, 0)) == "BACK");
    REQUIRE (std::string_view (menu::lineName (menu::Page::root, 1)) == "FX");
    REQUIRE (std::string_view (menu::lineName (menu::Page::root, 2)) == "SCENE");

    m.turn (5); // bute sur la derniere ligne
    REQUIRE (m.view().cursor == 3);
    m.turn (-2);
    m.press();
    REQUIRE (m.view().page == menu::Page::fx);
    REQUIRE (m.view().cursor == 0);
    REQUIRE (menu::lineCount (menu::Page::fx) == 12);
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 11)) == "FLNG FBK");
    REQUIRE (menu::items[menu::flangerFeedback].initial == 60);
    REQUIRE (menu::items[menu::flangerFeedback].max == 90);
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 10)) == "NOISE TIME");
    REQUIRE (menu::noiseTicks[(std::size_t) menu::items[menu::noiseTime].initial] == 4 * 96); // 4B par defaut
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 8)) == "NOISE LVL");
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 9)) == "NOISE RES");
    REQUIRE (menu::items[menu::noiseLevel].initial == 65);
    {
        char shown[8];
        menu::valueText (menu::noiseLevel, 65, shown, sizeof shown);
        REQUIRE (std::string_view (shown) == "65%");
        menu::valueText (menu::noiseTime, 0, shown, sizeof shown);
        REQUIRE (std::string_view (shown) == "OFF");
        menu::valueText (menu::noiseTime, 4, shown, sizeof shown);
        REQUIRE (std::string_view (shown) == "8B");
        menu::valueText (menu::noiseRes, 0, shown, sizeof shown);
        REQUIRE (std::string_view (shown) == "HI");
        menu::valueText (menu::noiseRes, 1, shown, sizeof shown);
        REQUIRE (std::string_view (shown) == "LO");
    }
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 5)) == "FX LOCUT");
    char text[8];
    menu::valueText (menu::lowCut, 0, text, sizeof text);
    REQUIRE (std::string_view (text) == "OFF");
    menu::valueText (menu::lowCut, 3, text, sizeof text);
    REQUIRE (std::string_view (text) == "400");
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 6)) == "LFO WAVE");
    menu::valueText (menu::lfoWave, 0, text, sizeof text);
    REQUIRE (std::string_view (text) == "TRI");
    menu::valueText (menu::lfoWave, 3, text, sizeof text);
    REQUIRE (std::string_view (text) == "RND");
    REQUIRE (std::string_view (menu::lineName (menu::Page::fx, 7)) == "RTRG MODE");
    menu::valueText (menu::retrigMode, 0, text, sizeof text);
    REQUIRE (std::string_view (text) == "STEP");
    menu::valueText (menu::retrigMode, 1, text, sizeof text);
    REQUIRE (std::string_view (text) == "ROLL");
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

TEST_CASE ("rubrique SCENE : CLR A et CLR B, le second appui rend l'action", "[menu][scenes]")
{
    using menu::Action;
    Menu m;
    m.press();
    m.turn (2);
    REQUIRE (m.press() == Action::none);
    REQUIRE (m.view().page == menu::Page::scene);
    REQUIRE (m.view().cursor == 0);
    REQUIRE (menu::lineCount (menu::Page::scene) == 3);
    REQUIRE (std::string_view (menu::lineName (menu::Page::scene, 1)) == "CLR A");
    REQUIRE (std::string_view (menu::lineName (menu::Page::scene, 2)) == "CLR B");
    REQUIRE (menu::settingOf (menu::Page::scene, 1) == -1);
    REQUIRE (menu::actionOf (menu::Page::scene, 0) == Action::none);
    REQUIRE (menu::actionOf (menu::Page::fx, 1) == Action::none);

    m.turn (1); // CLR A
    REQUIRE (m.press() == Action::none); // premier appui : demande
    REQUIRE (m.view().confirming);
    REQUIRE (m.press() == Action::clearSceneA);
    REQUIRE_FALSE (m.view().confirming);
    REQUIRE (m.view().page == menu::Page::scene); // on reste sur la ligne
    REQUIRE (m.view().cursor == 1);

    m.turn (1); // CLR B
    REQUIRE (m.press() == Action::none);
    REQUIRE (m.press() == Action::clearSceneB);

    m.turn (-2);
    m.press(); // BACK : retour a la racine, sur SCENE
    REQUIRE (m.view().page == menu::Page::root);
    REQUIRE (m.view().cursor == 2);
}

TEST_CASE ("confirmation annulee par la molette et par close", "[menu][scenes]")
{
    using menu::Action;
    Menu m;
    m.press();
    m.turn (2);
    m.press();
    m.turn (1);
    m.press();
    REQUIRE (m.view().confirming);
    m.turn (1); // la molette annule et passe a CLR B
    REQUIRE_FALSE (m.view().confirming);
    REQUIRE (m.view().cursor == 2);
    REQUIRE (m.press() == Action::none); // c'est a nouveau un premier appui
    REQUIRE (m.view().confirming);
    m.turn (0); // un message de molette sans cran annule aussi
    REQUIRE_FALSE (m.view().confirming);

    m.press();
    m.close();
    REQUIRE_FALSE (m.view().confirming);
    m.press(); // rouvert a la racine
    m.turn (2);
    m.press();
    m.turn (2);
    REQUIRE (m.press() == Action::none); // la demande d'avant close est oubliee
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

TEST_CASE ("menu PROJECT : PROJ regle le numero vise, LOAD et SAVE demandent confirmation", "[menu][project]")
{
    Menu m;
    m.press();   // racine
    m.turn (3);
    REQUIRE (std::string_view (menu::lineName (menu::Page::root, 3)) == "PROJECT");
    m.press();
    REQUIRE (m.view().page == menu::Page::project);
    REQUIRE (menu::lineCount (menu::Page::project) == 4);
    REQUIRE (std::string_view (menu::lineName (menu::Page::project, 1)) == "PROJ");
    REQUIRE (std::string_view (menu::lineName (menu::Page::project, 2)) == "LOAD");
    REQUIRE (std::string_view (menu::lineName (menu::Page::project, 3)) == "SAVE");

    m.turn (1);
    REQUIRE (m.press() == menu::Action::none); // PROJ en edition
    REQUIRE (m.view().editing);
    m.turn (2);
    REQUIRE (m.view().project == 2); // projet 3
    m.turn (20);
    REQUIRE (m.view().project == menu::projectCount - 1); // butee
    m.turn (-3);
    m.press();
    REQUIRE_FALSE (m.view().editing);
    REQUIRE (m.view().project == 4);

    m.turn (2); // SAVE
    REQUIRE (m.press() == menu::Action::none);
    REQUIRE (m.view().confirming);
    REQUIRE (m.press() == menu::Action::saveProject);

    m.turn (-1); // LOAD ; la molette annule une demande
    m.press();
    m.turn (0);
    REQUIRE_FALSE (m.view().confirming);
    m.press();
    REQUIRE (m.press() == menu::Action::loadProject);

    m.turn (-2); // BACK : retour a la racine, sur PROJECT
    m.press();
    REQUIRE (m.view().page == menu::Page::root);
    REQUIRE (m.view().cursor == 3);
}

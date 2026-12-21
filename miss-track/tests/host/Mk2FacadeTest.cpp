#include "host/Mk2Facade.h"

#include "engine/Messages.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

// Memes cas que mr-brain/tests/test_trackz.py : la facade de l'app doit rendre
// ce que `mr-brain trackz` envoyait sur son port.

using misstrack::Status;
using misstrack::facade::Control;
using misstrack::facade::Controls;
using misstrack::facade::Held;
using misstrack::facade::Translator;
namespace facade = misstrack::facade;
namespace cc = misstrack::cc;

namespace
{
    std::vector<Control> list (const Controls& controls)
    {
        return { controls.begin(), controls.end() };
    }

    std::uint8_t sceneLed (const mk2::LedState& state, int button)
    {
        return state.buttons[(std::size_t) mk2::Button::display1 + (std::size_t) (button - 1)];
    }
}

TEST_CASE ("facade : encodeurs 1 a 8 en CC 16 a 23, relatifs", "[facade]")
{
    Translator t;
    for (int index = 1; index <= 8; ++index)
    {
        CHECK (list (t.translate (mk2::Event::encoder (index, 3, 0))) == std::vector<Control> { { 15 + index, 67 } });
        CHECK (list (t.translate (mk2::Event::encoder (index, -2, 0))) == std::vector<Control> { { 15 + index, 62 } });
    }
}

TEST_CASE ("facade : encodeur maitre en CC 24, en crans", "[facade]")
{
    Translator t;
    CHECK (list (t.translate (mk2::Event::encoder (0, 1, 5))) == std::vector<Control> { { 24, 65 } });
    CHECK (list (t.translate (mk2::Event::encoder (0, -1, 4))) == std::vector<Control> { { 24, 63 } });
}

TEST_CASE ("facade : boutons de la table, 127 a l'appui et 0 au relachement", "[facade]")
{
    const std::pair<mk2::Button, int> table[] = {
        { mk2::Button::masterPush, 25 }, { mk2::Button::shift, 26 },
        { mk2::Button::rec, 29 },        { mk2::Button::erase, 30 },
    };
    Translator t;
    for (const auto& [button, controller] : table)
    {
        CHECK (list (t.translate (mk2::Event::button (button, true))) == std::vector<Control> { { controller, 127 } });
        CHECK (list (t.translate (mk2::Event::button (button, false))) == std::vector<Control> { { controller, 0 } });
    }
}

TEST_CASE ("facade : les boutons hors table ne donnent rien", "[facade]")
{
    Translator t;
    CHECK (t.translate (mk2::Event::button (mk2::Button::play, true)).empty());
    CHECK (t.translate (mk2::Event::button (mk2::Button::scene, true)).empty());
    CHECK (t.translate (mk2::Event::encoder (9, 4, 0)).empty()); // pas de neuvieme encodeur
}

TEST_CASE ("facade : un grand deplacement part en plusieurs messages dont la somme le rend", "[facade]")
{
    const std::pair<int, std::vector<int>> cases[] = {
        { 1, { 65 } },
        { 63, { 127 } },
        { 64, { 127, 65 } },      // 63 + 1
        { 150, { 127, 127, 88 } }, // 63 + 63 + 24
        { -150, { 1, 1, 40 } },    // -63 - 63 - 24
        { 0, {} },
    };
    for (const auto& [delta, values] : cases)
    {
        Controls out;
        facade::relative (16, delta, out);
        std::vector<int> got;
        int sum = 0;
        for (const auto& c : out)
        {
            CHECK (c.controller == 16);
            CHECK ((c.value >= 1 && c.value <= 127));
            got.push_back (c.value);
            sum += c.value - 64;
        }
        CHECK (got == values);
        CHECK (sum == delta);
    }
}

TEST_CASE ("facade : GROUP A a H en CC 48 a 55, a l'appui seulement", "[facade][slice13]")
{
    Translator t;
    const mk2::Button groups[] = { mk2::Button::groupA, mk2::Button::groupB, mk2::Button::groupC, mk2::Button::groupD,
                                   mk2::Button::groupE, mk2::Button::groupF, mk2::Button::groupG, mk2::Button::groupH };
    for (int b = 0; b < 8; ++b)
    {
        CHECK (list (t.translate (mk2::Event::button (groups[b], true))) == std::vector<Control> { { 48 + b, 127 } });
        CHECK (t.translate (mk2::Event::button (groups[b], false)).empty()); // rien au relachement
    }
    CHECK (t.releaseAll().empty()); // une banque n'est pas un bouton tenu
}

TEST_CASE ("facade : boutons au-dessus des ecrans en CC 56 a 63, a l'appui et au relachement", "[facade][slice13]")
{
    Translator t;
    for (int s = 0; s < 8; ++s)
    {
        const auto button = (mk2::Button) ((int) mk2::Button::display1 + s);
        CHECK (list (t.translate (mk2::Event::button (button, true))) == std::vector<Control> { { 56 + s, 127 } });
        CHECK (list (t.translate (mk2::Event::button (button, false))) == std::vector<Control> { { 56 + s, 0 } });
    }
}

TEST_CASE ("facade : les pads ne donnent rien", "[facade][slice13]")
{
    Translator t;
    CHECK (t.translate (mk2::Event::pad (0, true, 2000)).empty());
    CHECK (t.translate (mk2::Event::pad (0, false, 0)).empty());
    CHECK (t.translate (mk2::Event::pad (16, true, 2000)).empty()); // hors bornes
    CHECK (t.releaseAll().empty());
}

TEST_CASE ("facade : tout relacher rend un relachement par bouton et par bouton de scene tenus", "[facade][slice13]")
{
    Translator t;
    t.translate (mk2::Event::button (mk2::Button::shift, true));
    t.translate (mk2::Event::button (mk2::Button::display3, true));
    t.translate (mk2::Event::button (mk2::Button::groupB, true));
    t.translate (mk2::Event::button (mk2::Button::rec, true));
    CHECK (t.held().rec);
    t.translate (mk2::Event::button (mk2::Button::rec, false));
    CHECK_FALSE (t.held().rec);

    CHECK (list (t.releaseAll()) == std::vector<Control> { { cc::shift, 0 }, { cc::sceneFirst + 2, 0 } });
    CHECK (t.releaseAll().empty());
}

TEST_CASE ("facade : REC faible au repos, plein tant qu'il est tenu", "[facade][leds]")
{
    const auto rest = facade::leds (Status {}, Held {});
    CHECK (rest.buttons[(std::size_t) mk2::Button::rec] == facade::ledRest);

    Held held;
    held.rec = true;
    CHECK (facade::leds (Status {}, held).buttons[(std::size_t) mk2::Button::rec] == mk2::ledMax);
}

TEST_CASE ("facade : LED, la banque courante en blanc, les autres GROUP eteints", "[facade][leds][slice13]")
{
    Status status;
    for (int bank = 0; bank < 8; ++bank)
    {
        status.bank = bank;
        const auto state = facade::leds (status, Held {});
        for (int g = 0; g < 8; ++g)
            CHECK (state.groups[(std::size_t) g] == (g == bank ? facade::bankFull : mk2::Rgb {}));
    }
}

TEST_CASE ("facade : LED des boutons de scene, plein en place, faible utilisee, eteint vierge", "[facade][leds][slice13]")
{
    // Banque C : RISER C (rang 2 x 8 + 3 = 19, index 18) en B, CRUSH C utilisee, FILTER A utilisee ailleurs.
    Status status;
    status.bank = 2;
    status.scene = { -1, 18 };
    status.sceneMask = std::uint64_t { 1 } | std::uint64_t { 1 } << 18 | std::uint64_t { 1 } << (16 + 5);
    const auto state = facade::leds (status, Held {});
    CHECK (sceneLed (state, 3) == mk2::ledMax);      // en place
    CHECK (sceneLed (state, 6) == facade::ledRest);  // utilisee
    CHECK (sceneLed (state, 1) == 0);                // FILTER C vierge : la A ne compte pas ici
    for (const auto& p : state.pads)
        CHECK (p == mk2::Rgb {});                    // pads eteints

    status.bank = 3; // banque D au bouton GROUP : RISER C reste en B mais n'est pas de cette banque
    const auto other = facade::leds (status, Held {});
    for (int b = 1; b <= 8; ++b)
        CHECK (sceneLed (other, b) == 0);

    status.bank = 2;
    status.scene = { -1, -1 }; // scene liberee : RISER C, verrouillee, retombe en faible
    CHECK (sceneLed (facade::leds (status, Held {}), 3) == facade::ledRest);

    status.scene = { 18, -1 }; // l'emplacement A ne s'affiche pas
    CHECK (sceneLed (facade::leds (status, Held {}), 3) == facade::ledRest);
}

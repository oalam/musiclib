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

    std::size_t pad (int label)
    {
        return (std::size_t) mk2::padIndex (label);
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
        { mk2::Button::masterPush, 25 }, { mk2::Button::shift, 26 }, { mk2::Button::groupA, 27 },
        { mk2::Button::groupB, 28 },     { mk2::Button::rec, 29 },   { mk2::Button::erase, 30 },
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
    CHECK (t.translate (mk2::Event::button (mk2::Button::groupC, true)).empty());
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

TEST_CASE ("facade : pads en CC 32 a 47, une fois a la frappe et une au relachement", "[facade]")
{
    Translator t;
    // index 0 = pad 13 (en haut a gauche) : CC 32 + 12
    CHECK (list (t.translate (mk2::Event::pad (0, true, 2000))) == std::vector<Control> { { 44, 127 } });
    CHECK (t.translate (mk2::Event::pad (0, true, 2500)).empty()); // pression qui change
    CHECK (list (t.translate (mk2::Event::pad (0, false, 0))) == std::vector<Control> { { 44, 0 } });
    CHECK (t.translate (mk2::Event::pad (0, false, 0)).empty());
    // index 12 = pad 1 (en bas a gauche)
    CHECK (list (t.translate (mk2::Event::pad (12, true, 2000))) == std::vector<Control> { { 32, 127 } });
    CHECK (t.translate (mk2::Event::pad (16, true, 2000)).empty()); // hors bornes
}

TEST_CASE ("facade : tout relacher rend un relachement par bouton et par pad tenus", "[facade]")
{
    Translator t;
    t.translate (mk2::Event::button (mk2::Button::shift, true));
    t.translate (mk2::Event::button (mk2::Button::groupB, true));
    t.translate (mk2::Event::button (mk2::Button::rec, true));
    t.translate (mk2::Event::button (mk2::Button::rec, false));
    t.translate (mk2::Event::pad (12, true, 2000)); // pad 1
    CHECK (t.held().b);
    CHECK_FALSE (t.held().a);
    CHECK_FALSE (t.held().rec);

    CHECK (list (t.releaseAll()) == std::vector<Control> { { cc::shift, 0 }, { cc::buttonB, 0 }, { cc::padFirst, 0 } });
    CHECK (t.releaseAll().empty());
    CHECK_FALSE (t.held().b);
    // le pad est bien relache : la frappe suivante compte
    CHECK (list (t.translate (mk2::Event::pad (12, true, 2000))) == std::vector<Control> { { 32, 127 } });
}

TEST_CASE ("facade : REC faible au repos, plein tant qu'il est tenu", "[facade][leds]")
{
    const auto rest = facade::leds (Status {}, Held {});
    CHECK (rest.buttons[(std::size_t) mk2::Button::rec] == facade::ledRest);

    Held held;
    held.rec = true;
    CHECK (facade::leds (Status {}, held).buttons[(std::size_t) mk2::Button::rec] == mk2::ledMax);
}

TEST_CASE ("facade : GROUP E a H choisissent la page, les pads montrent ses 16 scenes", "[facade][leds][scenes]")
{
    facade::Translator t;
    CHECK (list (t.translate (mk2::Event::button (mk2::Button::groupF, true))) == std::vector<Control> { { cc::pageFirst + 1, facade::pressedValue } });
    CHECK (list (t.translate (mk2::Event::button (mk2::Button::groupF, false))).empty()); // rien au relachement
    CHECK (list (t.releaseAll()).empty());

    Status status;
    status.page = 1;
    status.scene = { 0, 16 + 13 };                                      // A:01 (page 1), B:30 (page 2)
    status.sceneMask = std::uint64_t { 1 } | std::uint64_t { 1 } << (16 + 5) | std::uint64_t { 1 } << (16 + 13);
    const auto state = facade::leds (status, Held {});
    CHECK (state.groups[5] == facade::sideFull[0]);          // GROUP F : page courante
    CHECK (state.groups[4] == mk2::Rgb {});
    CHECK (state.pads[pad (14)] == facade::sideFull[1]);     // scene 30 en B, dans la page
    CHECK (state.pads[pad (6)] == facade::sceneGroupDim[1]); // scene 22, utilisee
    CHECK (state.pads[pad (1)] == mk2::Rgb {});              // la scene 01 est sur une autre page
}

TEST_CASE ("facade : LED des scenes, groupes faibles et emplacements en deux teintes", "[facade][leds][scenes]")
{
    // A:01, B:14 ; scenes 1, 6 et 14 verrouillees, 15 aussi mais nulle part en place
    Status status;
    status.scene = { 0, 13 };
    status.sceneMask = 1u | 1u << 5 | 1u << 13 | 1u << 14;

    const auto state = facade::leds (status, Held {});
    CHECK (state.pads[pad (1)] == facade::sideFull[0]);       // scene en A : blanc
    CHECK (state.pads[pad (14)] == facade::sideFull[1]);      // scene en B : magenta
    CHECK (state.pads[pad (6)] == facade::sceneGroupDim[1]);  // STUTTER, faible
    CHECK (state.pads[pad (15)] == facade::sceneGroupDim[3]); // FILTERS, faible
    CHECK (state.pads[pad (2)] == mk2::Rgb {});               // scene vide
    CHECK (state.groups[0] == facade::sideRest[0]);
    CHECK (state.groups[1] == facade::sideRest[1]);
    CHECK (state.groups[2] == mk2::Rgb {});

    status.heldSide = 1;
    Held held;
    held.b = true;
    const auto heldB = facade::leds (status, held);
    CHECK (heldB.pads[pad (14)] == facade::sideFull[1]);
    CHECK (heldB.pads[pad (1)] == facade::sceneGroupDim[0]); // A n'est pas tenu : couleur du groupe
    CHECK (heldB.groups[1] == facade::sideFull[1]);
}

TEST_CASE ("facade : un emplacement vide eteint son bouton de groupe", "[facade][leds][scenes]")
{
    Status status;
    status.scene = { -1, 2 };
    const auto state = facade::leds (status, Held {});
    CHECK (state.groups[0] == mk2::Rgb {});
    CHECK (state.groups[1] == facade::sideRest[1]);
    CHECK (state.pads[pad (3)] == facade::sideFull[1]);
}

TEST_CASE ("facade : la meme scene en A et en B s'affiche a la teinte de A", "[facade][leds][scenes]")
{
    Status status;
    status.scene = { 4, 4 };
    CHECK (facade::leds (status, Held {}).pads[pad (5)] == facade::sideFull[0]);
}

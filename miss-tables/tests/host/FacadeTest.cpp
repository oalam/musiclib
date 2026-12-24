#include "host/Facade.h"

#include "engine/TableBank.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;
using misstables::host::Facade;

namespace
{
    // Tourne l'encodeur et ecrit le reglage dans le patch, comme le fait l'hote.
    bool turn(Facade& facade, Patch& patch, int encoder, int steps, bool fine = false)
    {
        const auto change = facade.turn(encoder, steps, fine, patch);
        if (change)
            patch.params[static_cast<std::size_t>(change->id)] = change->value;
        return change.has_value();
    }

    float value(const Patch& patch, int id) { return patch.params[static_cast<std::size_t>(id)]; }

    void goTo(Facade& facade, std::string_view module)
    {
        for (int i = 0; i < facade.moduleCount() && facade.moduleName() != module; ++i)
            facade.stepModule(1);
        REQUIRE(facade.moduleName() == module);
    }
}

TEST_CASE("facade : les modules dans l'ordre des pads, chacun garde sa page", "[facade]")
{
    Facade facade;
    CHECK(facade.moduleCount() == 14);
    CHECK(facade.moduleName() == "OP 1");
    CHECK(facade.page().module == "OP1");
    facade.stepPage(1);
    CHECK(facade.page().module == "OP1ENV");
    facade.stepPage(1);
    CHECK(facade.page().module == "OP1MUT");
    facade.stepPage(1); // en boucle
    CHECK(facade.page().module == "OP1");
    facade.stepPage(-2);
    CHECK(facade.page().module == "OP1ENV");

    facade.stepModule(1);
    CHECK(facade.page().module == "OP2");
    facade.stepModule(-1); // OP 1 montre encore la page qu'il avait
    CHECK(facade.page().module == "OP1ENV");
    facade.stepModule(-1); // en boucle : le dernier module
    CHECK(facade.moduleName() == "BUS");
    facade.stepModule(-2);
    CHECK(facade.moduleName() == "LFO");
    CHECK(facade.page().module == "LFO1");
    facade.stepPage(-1);
    CHECK(facade.page().module == "LFO4");

    const char* order[] = {"LFO", "FX", "BUS", "OP 1", "OP 2", "OP 3", "OP 4", "SRC", "MATRIX", "MIXER", "FILTER", "RESO", "AMP", "ENV"};
    for (const char* name : order)
    {
        CHECK(facade.moduleName() == name);
        facade.stepModule(1);
    }
}

TEST_CASE("facade : un reglage continu parcourt sa plage en 1024 pas, borne aux deux bouts", "[facade]")
{
    Facade facade;
    Patch patch = defaultPatch();
    const int position = param::ofOp(0, op::position); // encodeur 3 de la page OP1, de 0 a 1
    REQUIRE(facade.page().ids[2] == position);

    REQUIRE(turn(facade, patch, 2, 8));
    CHECK(value(patch, position) == Approx(8.0 / 1024.0));
    for (int i = 0; i < 127; ++i)
        turn(facade, patch, 2, 8);
    CHECK(value(patch, position) == Approx(1.0f));
    CHECK_FALSE(turn(facade, patch, 2, 8)); // en butee : rien a ecrire
    REQUIRE(turn(facade, patch, 2, -8, true)); // fin : 8 fois moins
    CHECK(value(patch, position) == Approx(1.0 - 1.0 / 1024.0));
    for (int i = 0; i < 200; ++i)
        turn(facade, patch, 2, -8);
    CHECK(value(patch, position) == 0.0f);

    CHECK_FALSE(turn(facade, patch, 8, 8)); // pas de neuvieme encodeur
    facade.stepPage(1);                      // OP1ENV : la huitieme case est vide
    REQUIRE(facade.page().ids[7] < 0);
    CHECK_FALSE(turn(facade, patch, 7, 8));
}

TEST_CASE("facade : une frequence se regle en octaves, une duree d'enveloppe finement au debut", "[facade]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "FILTER");
    const int cutoff = param::ofFilter(0, flt::cutoff);
    REQUIRE(facade.page().ids[1] == cutoff);
    patch.params[static_cast<std::size_t>(cutoff)] = 20000.0f;
    for (int i = 0; i < 64; ++i) // la moitie de la course : le milieu en octaves, 632 Hz
        turn(facade, patch, 1, -8);
    CHECK(value(patch, cutoff) == Approx(632.46).epsilon(0.01));
    for (int i = 0; i < 80; ++i)
        turn(facade, patch, 1, -8);
    CHECK(value(patch, cutoff) == 20.0f);

    goTo(facade, "AMP");
    REQUIRE(facade.page().ids[1] == param::ampAttack);
    patch.params[static_cast<std::size_t>(param::ampAttack)] = 0.0f;
    for (int i = 0; i < 32; ++i) // un quart de la course : 10 s / 64
        turn(facade, patch, 1, 8);
    CHECK(value(patch, param::ampAttack) == Approx(10.0 / 64.0).epsilon(0.01));
    for (int i = 0; i < 100; ++i)
        turn(facade, patch, 1, 8);
    CHECK(value(patch, param::ampAttack) == 10.0f);
}

TEST_CASE("facade : un reglage a choix avance d'un cran tous les 64 pas", "[facade]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "LFO");
    const int shape = param::ofLfo(0, lfo::shape);
    REQUIRE(facade.page().ids[0] == shape);
    for (int i = 0; i < 7; ++i)
        CHECK_FALSE(turn(facade, patch, 0, 8)); // 56 pas : pas encore un cran
    CHECK(turn(facade, patch, 0, 8, true));    // le reglage fin ne ralentit pas un choix
    CHECK(value(patch, shape) == static_cast<float>(lfo::triangle));
    for (int i = 0; i < 7; ++i)
        turn(facade, patch, 0, 8);
    CHECK_FALSE(turn(facade, patch, 0, -8)); // demi-tour : le cran entame est abandonne
    CHECK(value(patch, shape) == static_cast<float>(lfo::triangle));
    for (int i = 0; i < 100; ++i)
        turn(facade, patch, 0, 8);
    CHECK(value(patch, shape) == static_cast<float>(lfo::shapeCount - 1)); // borne

    // Une table se choisit parmi celles de la banque.
    goTo(facade, "OP 1");
    const int table = param::ofOp(0, op::table);
    REQUIRE(facade.page().ids[1] == table);
    for (int i = 0; i < 8 * 600; ++i)
        turn(facade, patch, 1, 8);
    CHECK(value(patch, table) == static_cast<float>(tableBank().count() - 1));

    // Le mutant d'un operateur se choisit sur sa page OPnMUT, un cran tous les 64 pas.
    facade.stepPage(2);
    REQUIRE(facade.page().module == "OP1MUT");
    const int mutant = param::ofOp(0, op::proc1Type);
    REQUIRE(facade.page().ids[0] == mutant);
    REQUIRE(facade.page().ids[1] == param::ofOp(0, op::proc1Amount));
    for (int i = 0; i < 8; ++i)
        turn(facade, patch, 0, 8);
    CHECK(value(patch, mutant) == 1.0f);
}

TEST_CASE("facade : case d'effet, la valeur sans touche, l'effet avec Ctrl ; reglages du bus", "[facade]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "FX");
    const int valueId = param::ofFx(0, efx::value), typeId = param::ofFx(0, efx::type);
    REQUIRE(facade.page().ids[0] == valueId);

    for (int i = 0; i < 8; ++i) // 64 pas avec Ctrl : l'effet suivant
        turn(facade, patch, 0, 8, false);
    CHECK(value(patch, typeId) == 0.0f); // sans les touches, le type ne bouge pas
    const float moved = value(patch, valueId);
    CHECK(moved > 0.0f);
    for (int i = 0; i < 8; ++i)
    {
        const auto change = facade.turn(0, 8, false, patch, true);
        if (change)
            patch.params[static_cast<std::size_t>(change->id)] = change->value;
    }
    CHECK(value(patch, typeId) == static_cast<float>(efx::filt));
    CHECK(value(patch, valueId) == moved);

    goTo(facade, "OP 1"); // hors d'une case d'effet, Ctrl ne fait rien
    CHECK_FALSE(facade.turn(1, 8, false, patch, true).has_value());

    // Bus : rangs au-dela de la table des parametres, valeurs par defaut sans objet "bus".
    goTo(facade, "BUS");
    REQUIRE(facade.page().ids[1] == icon::busFirst + bus::delayFeedback);
    const auto change = facade.turn(1, 8, false, patch);
    REQUIRE(change.has_value());
    CHECK(change->id == icon::busFirst + bus::delayFeedback);
    CHECK(change->value == Approx(0.5 + 0.95 * 8.0 / 1024.0));
    patch.bus = defaultBus();
    (*patch.bus)[bus::delayRise] = 11.0f;
    for (int i = 0; i < 7; ++i) // 56 pas : pas encore un cran
        CHECK_FALSE(facade.turn(2, 8, false, patch).has_value());
    const auto rise = facade.turn(2, 64, false, patch);
    REQUIRE(rise.has_value());
    CHECK(rise->value == 12.0f); // borne
}

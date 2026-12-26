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
    CHECK(facade.moduleCount() == 15);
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
    facade.stepModule(-3);
    CHECK(facade.moduleName() == "LFO");
    CHECK(facade.page().module == "LFO1");
    facade.stepPage(-1);
    CHECK(facade.page().module == "LFO4");

    const char* order[] = {"LFO", "STEPS", "FX", "BUS", "OP 1", "OP 2", "OP 3", "OP 4", "SRC", "MATRIX", "MIXER", "FILTER", "RESO", "AMP", "ENV"};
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
    const int position = param::ofOp(0, op::position); // encodeur 2 de la page OP1, de 0 a 1
    REQUIRE(facade.page().ids[1] == position);

    REQUIRE(turn(facade, patch, 1, 8));
    CHECK(value(patch, position) == Approx(8.0 / 1024.0));
    for (int i = 0; i < 127; ++i)
        turn(facade, patch, 1, 8);
    CHECK(value(patch, position) == Approx(1.0f));
    CHECK_FALSE(turn(facade, patch, 1, 8)); // en butee : rien a ecrire
    REQUIRE(turn(facade, patch, 1, -8, true)); // fin : 8 fois moins
    CHECK(value(patch, position) == Approx(1.0 - 1.0 / 1024.0));
    for (int i = 0; i < 200; ++i)
        turn(facade, patch, 1, -8);
    CHECK(value(patch, position) == 0.0f);

    CHECK_FALSE(turn(facade, patch, 8, 8)); // pas de neuvieme encodeur
    facade.stepPage(1);                      // OP1ENV : la cinquieme case est vide
    REQUIRE(facade.page().ids[4] < 0);
    CHECK_FALSE(turn(facade, patch, 4, 8));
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
    REQUIRE(facade.page().ids[0] == param::ampAttack);
    patch.params[static_cast<std::size_t>(param::ampAttack)] = 0.0f;
    for (int i = 0; i < 32; ++i) // un quart de la course : 10 s / 64
        turn(facade, patch, 0, 8);
    CHECK(value(patch, param::ampAttack) == Approx(10.0 / 64.0).epsilon(0.01));
    for (int i = 0; i < 100; ++i)
        turn(facade, patch, 0, 8);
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

    // Sans dossier de tables, une table se choisit parmi celles d'usine
    // (le parcours des fichiers : TableBankTest).
    goTo(facade, "OP 1");
    const int table = param::ofOp(0, op::table);
    REQUIRE(facade.page().ids[0] == table);
    for (int i = 0; i < 8 * 600; ++i)
        turn(facade, patch, 0, 8);
    CHECK(value(patch, table) == static_cast<float>(factoryTableCount() - 1));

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

TEST_CASE("facade : la case LEN de la page LFO regle le nombre de pas, un cran par pas", "[facade][steps]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "LFO");
    facade.stepPage(1); // LFO2
    REQUIRE(facade.page().ids[6] == icon::stepFirst + lfo::lengthId(1));
    CHECK(facade.page().names[6] == "LEN");

    // Sans liste (0 pas) : rien vers la gauche, un cran vers la droite pose le premier pas.
    CHECK_FALSE(facade.turn(6, -Facade::notch, false, patch));
    CHECK_FALSE(facade.turn(6, Facade::notch - 1, false, patch));
    auto change = facade.turn(6, 1, false, patch);
    REQUIRE(change);
    CHECK(change->id == icon::stepFirst + lfo::lengthId(1));
    CHECK(change->value == 1.0f);
    setStep(patch, change->id - icon::stepFirst, change->value);
    change = facade.turn(6, 3 * Facade::notch, true, patch); // Maj sans effet
    REQUIRE(change);
    CHECK(change->value == 4.0f);
    setStep(patch, lfo::lengthId(1), 64.0f);
    CHECK_FALSE(facade.turn(6, Facade::notch, false, patch));
}

TEST_CASE("facade : le module STEPS suit les LFO en forme step, 8 pas par page", "[facade][steps]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "STEPS");
    CHECK_FALSE(facade.follow(patch));
    CHECK(facade.page().module == "STEPS"); // aucun LFO a pas : page vide
    for (int e = 0; e < 8; ++e)
        CHECK_FALSE(facade.turn(e, Facade::notch, false, patch));

    // LFO 2 en step, 12 pas : 2 pages. LFO 4 en step sans liste : 1 page.
    patch.params[static_cast<std::size_t>(param::ofLfo(1, lfo::shape))] = static_cast<float>(lfo::step);
    patch.params[static_cast<std::size_t>(param::ofLfo(3, lfo::shape))] = static_cast<float>(lfo::step);
    setStep(patch, lfo::lengthId(1), 12.0f);
    CHECK(facade.follow(patch));
    CHECK(facade.page().module == "STEP2 1-8");
    CHECK(facade.page().names[7] == "8");
    facade.stepPage(1);
    CHECK(facade.page().module == "STEP2 9-16");
    CHECK(facade.page().ids[0] == icon::stepFirst + lfo::stepId(1, 8));
    facade.stepPage(1);
    CHECK(facade.page().module == "STEP4 1-8");
    facade.stepPage(1);
    CHECK(facade.page().module == "STEP2 1-8");

    // La page montree reste quand la liste s'allonge ; elle recule quand elle disparait.
    facade.stepPage(1);
    setStep(patch, lfo::lengthId(1), 20.0f);
    CHECK_FALSE(facade.follow(patch));
    CHECK(facade.page().module == "STEP2 9-16");
    setStep(patch, lfo::lengthId(1), 4.0f);
    CHECK(facade.follow(patch));
    CHECK(facade.page().module == "STEP4 1-8");

    // Vu d'un autre module, la page affichee ne change pas.
    goTo(facade, "LFO");
    patch.params[static_cast<std::size_t>(param::ofLfo(3, lfo::shape))] = static_cast<float>(lfo::sine);
    CHECK_FALSE(facade.follow(patch));
    goTo(facade, "STEPS");
    CHECK(facade.page().module == "STEP2 1-8");
}

TEST_CASE("facade : un pas tourne par demi-ton entier, au centieme en reglage fin", "[facade][steps]")
{
    Facade facade;
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::ofLfo(0, lfo::shape))] = static_cast<float>(lfo::step);
    setStep(patch, lfo::lengthId(0), 3.0f);
    goTo(facade, "STEPS");
    facade.follow(patch);
    const int second = icon::stepFirst + lfo::stepId(0, 1);
    const auto apply = [&](int encoder, int steps, bool fine)
    {
        const auto change = facade.turn(encoder, steps, fine, patch);
        if (change)
            setStep(patch, change->id - icon::stepFirst, change->value);
        return change.has_value();
    };

    CHECK_FALSE(apply(1, Facade::notch - 1, false));
    CHECK(apply(1, 1, false));
    CHECK(icon::valueOf(patch, second) == 1.0f);
    CHECK(apply(1, 6 * Facade::notch, false));
    CHECK(icon::valueOf(patch, second) == 7.0f);

    // Fin : un centieme tous les notch / fineDivider pas.
    CHECK(apply(1, 25 * Facade::notch / Facade::fineDivider, true));
    CHECK(icon::valueOf(patch, second) == 7.25f);
    // Un cran entier repart du demi-ton le plus proche.
    CHECK(apply(1, -Facade::notch, false));
    CHECK(icon::valueOf(patch, second) == 6.0f);

    // Bornes, et rien au-dela du nombre de pas.
    CHECK(apply(1, -40 * Facade::notch, false));
    CHECK(icon::valueOf(patch, second) == -24.0f);
    CHECK_FALSE(apply(1, -Facade::notch, false));
    CHECK_FALSE(apply(3, Facade::notch, false));
    CHECK_FALSE(facade.turn(1, Facade::notch, false, patch, true)); // Ctrl : sans effet
}

TEST_CASE("facade : les pages de SRC suivent le modele, MDL garde la page commune", "[facade][source]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "SRC");
    facade.follow(patch); // OFF : la page commune seule
    CHECK(facade.page().module == "SRC");
    CHECK_FALSE(facade.follow(patch)); // meme modele : rien ne change
    facade.stepPage(1);
    CHECK(facade.page().module == "SRC");

    // MDL d'un cran : le modele KICK ajoute sa page, la facade reste sur la page commune.
    REQUIRE(turn(facade, patch, 0, Facade::notch));
    CHECK(value(patch, param::srcModel) == static_cast<float>(src::kick));
    CHECK(facade.follow(patch)); // la page commune de KICK : a redessiner et a suivre
    CHECK(facade.page().module == "SRC");
    CHECK(facade.page().ids[0] == param::srcModel);
    facade.stepPage(1);
    CHECK(facade.page().module == "KICK");
    CHECK(facade.page().names[0] == "ATTACK");
    REQUIRE(turn(facade, patch, 0, Facade::course / 4));
    CHECK(value(patch, param::srcHarmonics) == Approx(0.75f));

    // Un autre patch charge pendant qu'on regarde la page du modele : la page de meme rang.
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::swarm);
    CHECK(facade.follow(patch));
    CHECK(facade.page().module == "SWARM");
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::off);
    CHECK(facade.follow(patch));
    CHECK(facade.page().module == "SRC");

    // Vu d'un autre module, le changement de pages ne redessine rien.
    goTo(facade, "AMP");
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::grain);
    CHECK_FALSE(facade.follow(patch));
    goTo(facade, "SRC");
    CHECK(facade.page().module == "SRC"); // elle etait sur la page commune : elle y reste
    facade.stepPage(-1);
    CHECK(facade.page().module == "GRAIN");
}

TEST_CASE("facade : d'un modele de Plaits a un autre, MDL ne remet aucune case aux defauts", "[facade][source]")
{
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::kick);
    patch.params[static_cast<std::size_t>(param::srcHarmonics)] = 0.9f;
    CHECK(Facade::alongWith({param::srcModel, static_cast<float>(src::snare)}, patch).empty());
    CHECK(Facade::alongWith({param::srcModel, static_cast<float>(src::off)}, patch).empty());
    CHECK(Facade::alongWith({param::srcLevel, 0.3f}, patch).empty());
}

TEST_CASE("facade : TUNE par demi-ton entier, au centieme en reglage fin, par octave avec Ctrl", "[facade][source][swarmer]")
{
    Facade facade;
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::swarmer);
    goTo(facade, "SRC");
    facade.follow(patch);
    while (facade.page().module != "SWARMER 1/1")
        facade.stepPage(1);
    REQUIRE(facade.page().names[0] == "TUNE");
    const auto ctrl = [&](int steps) {
        const auto change = facade.turn(0, steps, false, patch, true);
        if (change)
            patch.params[static_cast<std::size_t>(change->id)] = change->value;
        return change.has_value();
    };

    // Un cran, un demi-ton ; rien avant le cran.
    CHECK_FALSE(turn(facade, patch, 0, Facade::notch - 1));
    REQUIRE(turn(facade, patch, 0, 1));
    CHECK(value(patch, param::srcPitch) == 1.0f);
    REQUIRE(turn(facade, patch, 0, -3 * Facade::notch));
    CHECK(value(patch, param::srcPitch) == -2.0f);
    // Reglage fin : un centieme tous les notch / 8 pas.
    REQUIRE(turn(facade, patch, 0, 3 * Facade::notch / Facade::fineDivider, true));
    CHECK(value(patch, param::srcPitch) == Approx(-1.97f));
    // Retour au cran : le demi-ton voisin dans le sens du geste, sans sauter par-dessus.
    REQUIRE(turn(facade, patch, 0, Facade::notch));
    CHECK(value(patch, param::srcPitch) == -1.0f);
    patch.params[static_cast<std::size_t>(param::srcPitch)] = -1.97f;
    REQUIRE(turn(facade, patch, 0, -Facade::notch));
    CHECK(value(patch, param::srcPitch) == -2.0f);

    // Ctrl (FUNC sur le Digitone) : d'octave en octave, sur les multiples de 12.
    REQUIRE(ctrl(Facade::notch));
    CHECK(value(patch, param::srcPitch) == 0.0f);
    REQUIRE(ctrl(2 * Facade::notch));
    CHECK(value(patch, param::srcPitch) == 24.0f);
    patch.params[static_cast<std::size_t>(param::srcPitch)] = 7.0f;
    REQUIRE(ctrl(-Facade::notch));
    CHECK(value(patch, param::srcPitch) == 0.0f);
    // Bornes : -48 et +48.
    REQUIRE(ctrl(10 * Facade::notch));
    CHECK(value(patch, param::srcPitch) == 48.0f);
    CHECK_FALSE(turn(facade, patch, 0, Facade::notch));
    REQUIRE(ctrl(-20 * Facade::notch));
    CHECK(value(patch, param::srcPitch) == -48.0f);

    // M.OCT : trois crans. DET : toute la course en 1024 pas.
    REQUIRE(turn(facade, patch, 4, Facade::notch));
    CHECK(value(patch, param::ofSourceCase(4)) == 0.5f);
    patch.params[static_cast<std::size_t>(param::ofSourceCase(2))] = 0.0f;
    REQUIRE(turn(facade, patch, 2, Facade::course / 2));
    CHECK(value(patch, param::ofSourceCase(2)) == Approx(0.5f));

    // PIT, la meme hauteur sur la page commune d'un modele de Plaits : memes regles.
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::kick);
    patch.params[static_cast<std::size_t>(param::srcPitch)] = 0.0f;
    facade.follow(patch);
    while (facade.page().module != "SRC")
        facade.stepPage(1);
    REQUIRE(facade.page().names[1] == "PIT");
    REQUIRE(turn(facade, patch, 1, Facade::notch));
    CHECK(value(patch, param::srcPitch) == 1.0f);
    const auto octave = facade.turn(1, Facade::notch, false, patch, true);
    REQUIRE(octave);
    CHECK(octave->value == 12.0f);
}

TEST_CASE("facade : points de page et encodeur touche, sur tous les modules", "[facade][source][marks]")
{
    Facade facade;
    Patch patch = defaultPatch();
    // Slice 14.A : le cadre sur tous les modules, un point par page que stepPage parcourt.
    goTo(facade, "AMP");
    CHECK(facade.touch(7));
    CHECK(facade.marks().pages == 1);
    CHECK(facade.marks().touched == 7);
    goTo(facade, "OP 1");
    CHECK(facade.marks().touched == -1);
    CHECK(facade.marks().pages == 3);
    CHECK(facade.marks().current == 0);
    facade.stepPage(1);
    CHECK(facade.marks().current == 1);
    goTo(facade, "LFO");
    CHECK(facade.marks().pages == 4);
    goTo(facade, "ENV");
    CHECK(facade.marks().pages == 3);

    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::fmDrum);
    facade.follow(patch);
    goTo(facade, "SRC");
    CHECK(facade.touched() == -1); // changer de module relache
    // Quatre pages de machine puis la page commune : cinq points.
    CHECK(facade.marks().pages == 5);
    const int shown = facade.marks().current;
    facade.stepPage(1);
    CHECK(facade.marks().current == (shown + 1) % 5);
    while (facade.page().module != "SRC")
        facade.stepPage(1);
    CHECK(facade.marks().current == 4);

    // Page commune d'une machine : MDL en A, LVL en H, le reste vide.
    CHECK(facade.touch(0));
    CHECK_FALSE(facade.touch(0)); // deja touche : rien a redessiner
    CHECK(facade.marks().touched == 0);
    CHECK_FALSE(facade.touch(1)); // case vide : l'encodeur A reste touche
    CHECK(facade.touched() == 0);
    CHECK(facade.touch(7));
    CHECK(facade.marks().touched == 7);
    CHECK(facade.release());
    CHECK_FALSE(facade.release());
    CHECK(facade.marks().touched == -1);

    // Changer de page relache ; un changement de pages sous la page montree aussi.
    CHECK(facade.touch(0));
    facade.stepPage(1);
    CHECK(facade.touched() == -1);
    CHECK(facade.touch(1));
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::kick);
    CHECK(facade.follow(patch));
    CHECK(facade.touched() == -1);
    CHECK(facade.marks().pages == 2);
}

TEST_CASE("facade : PIT du resonateur, comme TUNE : demi-ton, centieme avec Maj, octave avec Ctrl", "[facade][marks]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "RESO");
    int pit = -1;
    for (int i = 0; i < 8; ++i)
        if (facade.page().ids[static_cast<std::size_t>(i)] == param::resoPitch)
            pit = i;
    REQUIRE(pit >= 0);
    CHECK_FALSE(turn(facade, patch, pit, Facade::notch - 1)); // pas encore un cran
    REQUIRE(turn(facade, patch, pit, 1));
    CHECK(value(patch, param::resoPitch) == 1.0f);
    REQUIRE(turn(facade, patch, pit, Facade::notch / Facade::fineDivider, true));
    CHECK(value(patch, param::resoPitch) == Approx(1.01f));
    // Hors d'un demi-ton juste, le cran rejoint le voisin dans le sens du geste.
    REQUIRE(turn(facade, patch, pit, Facade::notch));
    CHECK(value(patch, param::resoPitch) == 2.0f);
    const auto octave = facade.turn(pit, Facade::notch, false, patch, true);
    REQUIRE(octave);
    CHECK(octave->value == 12.0f);
    // Bornes : -24 et +24.
    REQUIRE(turn(facade, patch, pit, 40 * Facade::notch));
    CHECK(value(patch, param::resoPitch) == 24.0f);
}

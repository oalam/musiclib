#include "host/Facade.h"

#include "engine/TableBank.h"
#include "tests/engine/Helpers.h"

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

    float value(const Patch& patch, int id) { return icon::valueOf(patch, id); }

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
    CHECK(facade.moduleCount() == 16);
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
    facade.stepModule(-1); // en boucle : le dernier module, le menu des reglages des effets
    CHECK(facade.moduleName() == "FXSET");
    CHECK(facade.page().module == "BUS");
    facade.stepModule(-4);
    CHECK(facade.moduleName() == "LFO");
    CHECK(facade.page().module == "LFO1");
    facade.stepPage(-1);
    CHECK(facade.page().module == "LFO4");

    const char* order[] = {"LFO", "STEPS", "MOD", "FX", "FXSET", "OP 1", "OP 2", "OP 3", "OP 4", "SRC", "MATRIX", "MIXER", "FILTER", "RESO", "AMP", "ENV"};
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
    CHECK(facade.continuousAt(1, patch)); // commandes de la MK2 : le geste accelere y vaut
    CHECK_FALSE(facade.continuousAt(8, patch));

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
    REQUIRE(facade.page().ids[0] == cutoff);
    patch.params[static_cast<std::size_t>(cutoff)] = 20000.0f;
    for (int i = 0; i < 64; ++i) // la moitie de la course : le milieu en octaves, 632 Hz
        turn(facade, patch, 0, -8);
    CHECK(value(patch, cutoff) == Approx(632.46).epsilon(0.01));
    for (int i = 0; i < 80; ++i)
        turn(facade, patch, 0, -8);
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
    REQUIRE(facade.page().ids[4] == shape); // WAVE, 5e case (slice 32)
    CHECK_FALSE(facade.continuousAt(4, patch)); // a crans : les pas bruts de la MK2
    for (int i = 0; i < 7; ++i)
        CHECK_FALSE(turn(facade, patch, 4, 8)); // 56 pas : pas encore un cran
    CHECK(turn(facade, patch, 4, 8, true));    // le reglage fin ne ralentit pas un choix
    CHECK(value(patch, shape) == static_cast<float>(lfo::triangle));
    for (int i = 0; i < 7; ++i)
        turn(facade, patch, 4, 8);
    CHECK_FALSE(turn(facade, patch, 4, -8)); // demi-tour : le cran entame est abandonne
    CHECK(value(patch, shape) == static_cast<float>(lfo::triangle));
    for (int i = 0; i < 100; ++i)
        turn(facade, patch, 4, 8);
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
    Patch patch = testing::bare(defaultPatch());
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

    // Effet a un seul sens (DIST) : bute a 0, sans creuser sous 0, et 1024 pas pour 0 a 1.
    patch.params[static_cast<std::size_t>(typeId)] = static_cast<float>(efx::dist);
    patch.params[static_cast<std::size_t>(valueId)] = 0.0f;
    turn(facade, patch, 0, -512, false);
    CHECK(value(patch, valueId) == 0.0f);
    turn(facade, patch, 0, 256, false);
    CHECK(value(patch, valueId) == Catch::Approx(0.25f));
    turn(facade, patch, 0, 1024, false);
    CHECK(value(patch, valueId) == 1.0f);
    patch.params[static_cast<std::size_t>(valueId)] = -0.5f; // patch creuse avant le correctif
    turn(facade, patch, 0, 8, false);
    CHECK(value(patch, valueId) == Catch::Approx(8.0f / 1024.0f));
    // Effet a deux sens (FILT) : la course va toujours de -1 a 1.
    patch.params[static_cast<std::size_t>(typeId)] = static_cast<float>(efx::filt);
    patch.params[static_cast<std::size_t>(valueId)] = 0.0f;
    turn(facade, patch, 0, -256, false);
    CHECK(value(patch, valueId) == Catch::Approx(-0.5f));
    patch.params[static_cast<std::size_t>(valueId)] = moved;

    goTo(facade, "OP 1"); // hors d'une case d'effet, Ctrl ne fait rien
    CHECK_FALSE(facade.turn(1, 8, false, patch, true).has_value());

    // Bus : rangs au-dela de la table des parametres, valeurs par defaut sans objet "bus".
    // Slice 26.B : la reinjection sur la page FX.DLY, a sa place des Elektron ; la montee sur la page BUS.
    patch.params[static_cast<std::size_t>(typeId)] = static_cast<float>(efx::dly);
    facade.follow(patch);
    facade.openFxPages();
    REQUIRE(facade.page().module == "FX.DLY");
    REQUIRE(facade.page().ids[3] == icon::busFirst + bus::delayFeedback);
    const auto change = facade.turn(3, 8, false, patch);
    REQUIRE(change.has_value());
    CHECK(change->id == icon::busFirst + bus::delayFeedback);
    CHECK(change->value == Approx(0.5 + 0.95 * 8.0 / 1024.0));
    facade.stepPage(1);
    REQUIRE(facade.page().module == "BUS");
    REQUIRE(facade.page().ids[0] == icon::busFirst + bus::delayRise);
    patch.bus = defaultBus();
    (*patch.bus)[bus::delayRise] = 11.0f;
    for (int i = 0; i < 7; ++i) // 56 pas : pas encore un cran
        CHECK_FALSE(facade.turn(0, 8, false, patch).has_value());
    const auto rise = facade.turn(0, 64, false, patch);
    REQUIRE(rise.has_value());
    CHECK(rise->value == 12.0f); // borne
}

TEST_CASE("facade : la case LEN de la page LFOnB regle le nombre de pas, un cran par pas", "[facade][steps]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "LFO");
    CHECK(facade.marks().pages == 4); // aucun LFO a pas : pas de page LFOnB
    patch.params[static_cast<std::size_t>(param::ofLfo(1, lfo::shape))] = static_cast<float>(lfo::step);
    facade.follow(patch);
    CHECK(facade.marks().pages == 5);
    facade.stepPage(1); // LFO2
    facade.stepPage(1); // LFO2B (slice 32 : LEN a quitte la page LFO2)
    REQUIRE(facade.page().module == "LFO2B");
    REQUIRE(facade.page().ids[0] == icon::stepFirst + lfo::lengthId(1));
    CHECK(facade.page().names[0] == "LEN");

    // Sans liste (0 pas) : rien vers la gauche, un cran vers la droite pose le premier pas.
    CHECK_FALSE(facade.turn(0, -Facade::notch, false, patch));
    CHECK_FALSE(facade.turn(0, Facade::notch - 1, false, patch));
    auto change = facade.turn(0, 1, false, patch);
    REQUIRE(change);
    CHECK(change->id == icon::stepFirst + lfo::lengthId(1));
    CHECK(change->value == 1.0f);
    setStep(patch, change->id - icon::stepFirst, change->value);
    change = facade.turn(0, 3 * Facade::notch, true, patch); // Maj sans effet
    REQUIRE(change);
    CHECK(change->value == 4.0f);
    setStep(patch, lfo::lengthId(1), 64.0f);
    CHECK_FALSE(facade.turn(0, Facade::notch, false, patch));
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

namespace
{
    // Tourne un encodeur du module MOD et applique le changement comme l'hote :
    // la profondeur dans les parametres, source et destination par setRoute.
    bool turnRoute(Facade& facade, Patch& patch, int encoder, int steps, bool ctrl, bool option, bool fine = false)
    {
        const auto change = facade.turn(encoder, steps, fine, patch, ctrl, option);
        if (!change)
            return false;
        if (icon::isRouteSource(change->id))
        {
            const int r = change->id - icon::routeSourceFirst;
            setRoute(patch, r, static_cast<int>(change->value), patch.routes[static_cast<std::size_t>(r)].dest);
        }
        else if (icon::isRouteDest(change->id))
        {
            const int r = change->id - icon::routeDestFirst;
            setRoute(patch, r, patch.routes[static_cast<std::size_t>(r)].source, static_cast<int>(change->value));
        }
        else
            patch.params[static_cast<std::size_t>(change->id)] = change->value;
        return true;
    }
}

TEST_CASE("facade : MOD, quatre pages de 8 routes, apres STEPS et avant FX", "[facade][route]")
{
    Facade facade;
    goTo(facade, "STEPS");
    facade.stepModule(1);
    CHECK(facade.moduleName() == "MOD");
    CHECK(facade.routing());
    CHECK(facade.page().module == "MOD1 1-8");
    CHECK(facade.marks().pages == 4);
    for (int k = 0; k < 8; ++k)
        CHECK(facade.page().ids[static_cast<std::size_t>(k)] == param::ofRoute(k));
    facade.stepPage(-1);
    CHECK(facade.page().module == "MOD4 25-32");
    CHECK(facade.page().ids[7] == param::ofRoute(31));
    facade.stepModule(1);
    CHECK(facade.moduleName() == "FX");
    CHECK(!facade.routing());
}

TEST_CASE("facade : l'exemple du cadrage, le LFO 2 ouvre le filtre 1 par la route 3", "[facade][route]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "MOD");
    const Route& route = patch.routes[2];

    // Route libre : ni profondeur ni destination a regler.
    CHECK(!turnRoute(facade, patch, 2, Facade::course, false, false));
    CHECK(!turnRoute(facade, patch, 2, Facade::notch, false, true));
    CHECK(!turnRoute(facade, patch, 2, Facade::notch, true, true));
    CHECK(!turnRoute(facade, patch, 2, -Facade::notch, true, false)); // deja a NONE : borne

    // Ctrl + encodeur : la source, un cran tous les `notch` pas. La route nait vers op1.level, a 0.
    CHECK(!turnRoute(facade, patch, 2, Facade::notch - 1, true, false));
    CHECK(turnRoute(facade, patch, 2, 1, true, false));
    CHECK(route.source == source::env1);
    CHECK(route.dest == param::ofOp(0, op::level));
    CHECK(value(patch, param::ofRoute(2)) == 0.0f);
    CHECK(turnRoute(facade, patch, 2, 4 * Facade::notch, true, false));
    CHECK(route.source == source::lfo2);

    // Ctrl + Alt + encodeur : module voisin, a son premier reglage. OP1 a FILTER1 : 6 crans.
    CHECK(turnRoute(facade, patch, 2, 6 * Facade::notch, true, true));
    CHECK(route.dest == param::ofFilter(0, flt::cutoff));
    CHECK(route.source == source::lfo2);
    // Alt + encodeur : reglage voisin dans le module.
    CHECK(turnRoute(facade, patch, 2, Facade::notch, false, true));
    CHECK(route.dest == param::ofFilter(0, flt::res));
    CHECK(turnRoute(facade, patch, 2, -Facade::notch, false, true));
    CHECK(route.dest == param::ofFilter(0, flt::cutoff));
    CHECK(!turnRoute(facade, patch, 2, -Facade::notch, false, true)); // borne au premier reglage
    CHECK(turnRoute(facade, patch, 2, 100 * Facade::notch, false, true));
    CHECK(route.dest == param::filterWidth); // borne au dernier : la largeur du pied / largeur (slice 24)

    // Sans touche : la profondeur, de -1 a 1 sur la course ; Maj : 8 fois plus fin.
    CHECK(turnRoute(facade, patch, 2, Facade::course / 4, false, false));
    CHECK(value(patch, param::ofRoute(2)) == Approx(0.5f));
    CHECK(turnRoute(facade, patch, 2, -Facade::course / 4, false, false, true));
    CHECK(value(patch, param::ofRoute(2)) == Approx(0.4375f));
    CHECK(turnRoute(facade, patch, 2, -2 * Facade::course, false, false));
    CHECK(value(patch, param::ofRoute(2)) == -1.0f);

    // Retirer : la source ramenee a NONE, la case redevient libre.
    CHECK(turnRoute(facade, patch, 2, -100 * Facade::notch, true, false));
    CHECK(route.source == source::none);
    CHECK(route.dest == -1);
    CHECK(value(patch, param::ofRoute(2)) == 0.0f);
    // Les autres routes n'ont pas bouge.
    CHECK(patch.routes[0].source == source::none);
    CHECK(patch.routes[3].source == source::none);
}

TEST_CASE("facade : destinations d'une route, bornees, sans sa propre profondeur ni les durees", "[facade][route]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "MOD");
    setRoute(patch, 0, source::lfo1, -1);
    const Route& route = patch.routes[0];

    // Bornes des modules : OP1 au debut, ACCENT a la fin. La source OFF n'a
    // aucune case a proposer mais garde PIT et LVL.
    CHECK(!turnRoute(facade, patch, 0, -Facade::notch, true, true));
    CHECK(turnRoute(facade, patch, 0, 100 * Facade::notch, true, true));
    CHECK(route.dest == param::accentThreshold);
    CHECK(!turnRoute(facade, patch, 0, Facade::notch, true, true));

    // Dans le module ROUTE, la route 1 ne se propose pas sa propre profondeur.
    setRoute(patch, 0, source::lfo1, param::ofRoute(1));
    CHECK(!turnRoute(facade, patch, 0, -Facade::notch, false, true));
    CHECK(route.dest == param::ofRoute(1));
    setRoute(patch, 1, source::lfo1, param::ofRoute(2));
    CHECK(turnRoute(facade, patch, 1, -Facade::notch, false, true));
    CHECK(patch.routes[1].dest == param::ofRoute(0)); // la 2 saute la sienne

    // Les durees ne sont pas proposees : dans AMP, SUS puis LVL.
    setRoute(patch, 0, source::lfo1, param::ampSustain);
    CHECK(turnRoute(facade, patch, 0, Facade::notch, false, true));
    CHECK(route.dest == param::ampLevel);
    CHECK(turnRoute(facade, patch, 0, -Facade::notch, false, true));
    CHECK(route.dest == param::ampSustain);
    CHECK(!turnRoute(facade, patch, 0, -Facade::notch, false, true));

    // Les cases de la source suivent le modele : une machine ne propose que les siennes.
    setRoute(patch, 0, source::lfo1, param::srcPitch);
    CHECK(turnRoute(facade, patch, 0, Facade::notch, false, true));
    CHECK(route.dest == param::srcLevel); // modele OFF : aucune case
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::swarmer);
    setRoute(patch, 0, source::lfo1, param::srcPitch);
    CHECK(turnRoute(facade, patch, 0, Facade::notch, false, true));
    CHECK(route.dest == param::ofSourceCase(1)); // SWARMER : cases 2 a 8
    CHECK(turnRoute(facade, patch, 0, 7 * Facade::notch, false, true));
    CHECK(route.dest == param::srcLevel);

    // Alt hors du module MOD : rien.
    goTo(facade, "AMP");
    CHECK(!facade.turn(0, Facade::course, false, patch, false, true).has_value());
}

TEST_CASE("facade : une destination lue du fichier et non proposee reste, le premier cran rejoint la voisine", "[facade][route]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "MOD");
    setRoute(patch, 0, source::lfo1, param::ampDecay); // une duree : jouee, affichee, hors du defilement
    CHECK(turnRoute(facade, patch, 0, Facade::notch, false, true));
    CHECK(patch.routes[0].dest == param::ampSustain);
    setRoute(patch, 0, source::lfo1, param::ampRelease);
    CHECK(turnRoute(facade, patch, 0, -Facade::notch, false, true));
    CHECK(patch.routes[0].dest == param::ampSustain);
}

TEST_CASE("facade : gestes de page, defaut d'un reglage, page aux defauts, a l'etat sauve, au hasard", "[facade][gestures]")
{
    const auto write = [](Patch& patch, const std::vector<Facade::Change>& changes)
    {
        for (const auto& change : changes)
        {
            if (icon::isLevel(change.id)) // niveau du patch (slice 22.B), hors des params
            {
                patch.levelDb = change.value;
                continue;
            }
            REQUIRE(change.id < param::count);
            patch.params[static_cast<std::size_t>(change.id)] = change.value;
        }
    };
    Facade facade;
    goTo(facade, "AMP"); // ATK DEC SUS REL / - - VOL LVL
    const Patch saved = defaultPatch();
    Patch patch = saved;
    patch.params[param::ampAttack] = 0.5f;
    patch.params[param::ampRelease] = 1.5f;
    patch.params[param::ampLevel] = 0.25f;

    // Encodeur + NO : le reglage a son defaut ; rien s'il y est deja, rien sur une case vide.
    const auto one = facade.reset(0, patch);
    REQUIRE(one.has_value());
    CHECK(one->id == param::ampAttack);
    CHECK(one->value == icon::infoOf(param::ampAttack).def);
    CHECK_FALSE(facade.reset(1, patch).has_value());
    CHECK_FALSE(facade.reset(4, patch).has_value());

    // Page aux defauts : les trois reglages deplaces, eux seuls.
    Patch cleared = patch;
    const auto defaults = facade.pageDefaults(patch);
    CHECK(defaults.size() == 3);
    write(cleared, defaults);
    for (const int id : facade.page().ids)
        if (id >= 0)
            CHECK(value(cleared, id) == icon::infoOf(id).def);

    // Etat sauve : la page revient au patch lu sur le disque, les autres pages ne bougent pas.
    Patch disk = saved;
    disk.params[param::ampDecay] = 0.9f;
    patch.params[param::ofOp(0, op::ratio)] = 3.0f;
    Patch back = patch;
    write(back, facade.pageSaved(patch, disk));
    CHECK(value(back, param::ampDecay) == 0.9f);
    CHECK(value(back, param::ampAttack) == value(disk, param::ampAttack));
    CHECK(value(back, param::ampLevel) == value(disk, param::ampLevel));
    CHECK(value(back, param::ofOp(0, op::ratio)) == 3.0f);
    CHECK(facade.pageSaved(back, disk).empty());

    // Hasard : nouveau a chaque appui, dans la plage, le niveau en derniere case epargne.
    std::uint32_t state = 7u;
    const auto first = facade.pageRandom(patch, state);
    const auto second = facade.pageRandom(patch, state);
    REQUIRE(first.size() == 4);
    REQUIRE(second.size() == 4);
    bool differs = false;
    for (std::size_t k = 0; k < 4; ++k)
    {
        const ParamInfo& info = icon::infoOf(first[k].id);
        CHECK(first[k].id != param::ampLevel);
        CHECK(first[k].value >= info.min);
        CHECK(first[k].value <= info.max);
        differs = differs || first[k].value != second[k].value;
    }
    CHECK(differs);

    // Le hasard epargne les choix de modele ou de type : MUT1 et MUT2, TYP, MDL.
    goTo(facade, "OP 1");
    facade.stepPage(-1); // OP1MUT : MUT1 AMT1 - - / MUT2 AMT2 - -
    REQUIRE(facade.page().module == "OP1MUT");
    for (int round = 0; round < 20; ++round)
        for (const auto& change : facade.pageRandom(patch, state))
            CHECK((change.id == param::ofOp(0, op::proc1Amount) || change.id == param::ofOp(0, op::proc2Amount)));
    goTo(facade, "FILTER");
    for (int round = 0; round < 20; ++round)
        for (const auto& change : facade.pageRandom(patch, state))
        {
            CHECK(change.id != param::ofFilter(0, flt::type));
            const ParamInfo& info = icon::infoOf(change.id);
            CHECK(change.value >= info.min);
            CHECK(change.value <= info.max);
            if (!info.continuous)
                CHECK(change.value == std::round(change.value));
        }

    // Une table tiree au hasard est une table d'usine.
    goTo(facade, "OP 1");
    facade.stepPage(1);
    REQUIRE(facade.page().module == "OP1");
    for (int round = 0; round < 20; ++round)
        for (const auto& change : facade.pageRandom(patch, state))
            if (change.id == param::ofOp(0, op::table))
                CHECK(change.value < static_cast<float>(factoryTableCount()));

    // Route libre : aucun geste n'y touche.
    goTo(facade, "MOD");
    CHECK(facade.pageRandom(patch, state).empty());
    CHECK(facade.pageDefaults(patch).empty());
    CHECK_FALSE(facade.reset(0, patch).has_value());
}

TEST_CASE("facade : un geste de page qui change le modele de la source entraine ses cases", "[facade][gestures][source]")
{
    Facade facade;
    Patch saved = defaultPatch();
    Patch patch = saved;
    // Le patch joue est passe a un autre modele, cases deplacees.
    patch.params[param::srcModel] = saved.params[param::srcModel] == 1.0f ? 2.0f : 1.0f;
    for (int c = 0; c < numSourceCases; ++c)
        patch.params[static_cast<std::size_t>(param::ofSourceCase(c))] = 0.77f;
    facade.follow(patch);
    goTo(facade, "SRC");
    while (facade.page().ids[0] != param::srcModel) // la page commune, MDL en premiere case
        facade.stepPage(1);
    Patch back = patch;
    for (const auto& change : facade.pageSaved(patch, saved))
        back.params[static_cast<std::size_t>(change.id)] = change.value;
    CHECK(value(back, param::srcModel) == value(saved, param::srcModel));
    for (int c = 0; c < numSourceCases; ++c)
        CHECK(value(back, param::ofSourceCase(c)) == value(saved, param::ofSourceCase(c)));
}

namespace
{
    // Va sur la page `name` du module MATRIX (slice 8.G).
    void toMatrixPage(Facade& facade, std::string_view name)
    {
        for (int i = 0; i < facade.moduleCount() && facade.moduleName() != "MATRIX"; ++i)
            facade.stepModule(1);
        for (int i = 0; i < 4 && facade.page().module != name; ++i)
            facade.stepPage(1);
    }

    // Applique un changement de la facade comme le fait l'hote.
    void applyMatrix(Patch& patch, const Facade::Change& change)
    {
        const int slot = patch.matrices.nearest(patch.params[static_cast<std::size_t>(param::matrixPosition)]);
        if (icon::isMatrixType(change.id))
            setMatrix(patch, slot, mtx::typeFirst + (change.id - icon::matrixTypeFirst), change.value);
        else if (icon::isMatrix(change.id))
            setMatrix(patch, slot, change.id - icon::matrixFirst, change.value);
    }
}

TEST_CASE("module MATRIX : quatre pages, POS puis les cases et les sorties", "[facade][matrix]")
{
    Facade facade;
    toMatrixPage(facade, "MATRIX");
    REQUIRE(facade.moduleName() == "MATRIX");
    CHECK(facade.marks().pages == 4);
    facade.stepPage(1);
    CHECK(facade.page().module == "MATRIXA");
    CHECK(facade.page().ids[1] == icon::matrixFirst + cellIndex(0, 1)); // case 2 : OP 1 vers OP 2
    CHECK(facade.page().ids[4] == icon::matrixFirst + cellIndex(1, 0)); // case 5 : OP 2 vers OP 1
    CHECK(facade.page().names[1] == "1>2");
    facade.stepPage(1);
    CHECK(facade.page().module == "MATRIXB");
    CHECK(facade.page().ids[7] == icon::matrixFirst + cellIndex(3, 3));
    facade.stepPage(1);
    CHECK(facade.page().module == "MATRIXOUT");
    CHECK(facade.page().ids[3] == icon::matrixFirst + mtx::outFirst + 3);
    CHECK(facade.page().ids[4] == -1);
}

TEST_CASE("page MATRIXA : l'encodeur regle la profondeur, Ctrl le type", "[facade][matrix]")
{
    Facade facade;
    Patch patch = defaultPatch(); // matrice par defaut : PARA en A
    toMatrixPage(facade, "MATRIXA");
    const int id = icon::matrixFirst + cellIndex(0, 1);
    // Toute la course : de 0 a 1, bornee.
    auto change = facade.turn(1, Facade::course / 2, false, patch);
    REQUIRE(change);
    CHECK(change->id == id);
    CHECK(change->value == Approx(0.5f));
    applyMatrix(patch, *change);
    CHECK(icon::valueOf(patch, id) == Approx(0.5f));
    change = facade.turn(1, Facade::course, false, patch);
    REQUIRE(change);
    CHECK(change->value == 1.0f);
    // Ctrl : PHASE, SYNC, RING, bornes aux deux bouts.
    CHECK_FALSE(facade.turn(1, -Facade::notch, false, patch, true));
    change = facade.turn(1, Facade::notch, false, patch, true);
    REQUIRE(change);
    CHECK(change->id == icon::matrixTypeFirst + cellIndex(0, 1));
    CHECK(change->value == static_cast<float>(CellType::sync));
    applyMatrix(patch, *change);
    change = facade.turn(1, 5 * Facade::notch, false, patch, true);
    REQUIRE(change);
    CHECK(change->value == static_cast<float>(CellType::ring));
    applyMatrix(patch, *change);
    CHECK_FALSE(facade.turn(1, Facade::notch, false, patch, true));
    // Alt : rien sur une case de la matrice.
    CHECK_FALSE(facade.turn(1, Facade::notch, false, patch, false, true));
}

TEST_CASE("page MATRIXOUT : niveau de sortie a l'encodeur, pas de type, epargne par le hasard", "[facade][matrix]")
{
    Facade facade;
    Patch patch = defaultPatch();
    toMatrixPage(facade, "MATRIXOUT");
    const int id = icon::matrixFirst + mtx::outFirst;
    REQUIRE(icon::valueOf(patch, id) == 1.0f); // PARA : les quatre sortent
    const auto change = facade.turn(0, -Facade::course / 4, false, patch);
    REQUIRE(change);
    CHECK(change->id == id);
    CHECK(change->value == Approx(0.75f));
    CHECK_FALSE(facade.turn(0, Facade::notch, false, patch, true));
    std::uint32_t state = 1;
    CHECK(facade.pageRandom(patch, state).empty());
    // Encodeur + NO : le niveau revient a 0, son defaut.
    const auto reset = facade.reset(0, patch);
    REQUIRE(reset);
    CHECK(reset->value == 0.0f);
}

TEST_CASE("pages de la matrice : rien sans emplacement pris", "[facade][matrix]")
{
    Facade facade;
    Patch patch = defaultPatch();
    patch.matrices = {};
    toMatrixPage(facade, "MATRIXA");
    CHECK_FALSE(facade.turn(1, Facade::course / 2, false, patch));
    CHECK_FALSE(facade.turn(1, Facade::notch, false, patch, true));
    CHECK(facade.pageDefaults(patch).empty());
}

TEST_CASE("facade : huit zones, l'appui repete passe a l'exemplaire ou au module suivant", "[facade][zones]")
{
    Facade facade;
    const char* names[] = {"OP", "MATRIX", "SRC", "FILTER", "AMP", "ENV", "LFO", "FX"};
    for (int z = 0; z < Facade::zoneCount; ++z)
        CHECK(Facade::zoneName(z) == names[z]);
    CHECK(Facade::zoneName(8).empty());
    CHECK(facade.zone() == 0);

    // OP : d'un operateur au suivant, chacun garde sa page.
    facade.stepPage(1); // OP1ENV
    facade.pressZone(0);
    CHECK(facade.page().module == "OP2");
    facade.pressZone(0);
    facade.pressZone(0);
    CHECK(facade.page().module == "OP4");
    facade.pressZone(0); // en boucle
    CHECK(facade.page().module == "OP1ENV");

    // FILTER : filtre 1 et sa page 2 (pied / largeur, slice 24), filtre 2,
    // resonateur, puis retour au filtre 1.
    facade.pressZone(3);
    CHECK(facade.zone() == 3);
    CHECK(facade.page().module == "FILTER1");
    facade.pressZone(3);
    CHECK(facade.page().module == "FILTER1B");
    facade.pressZone(3);
    CHECK(facade.page().module == "FILTER2");
    facade.pressZone(3);
    CHECK(facade.page().module == "RESO");
    facade.pressZone(3);
    CHECK(facade.page().module == "FILTER1");

    // ENV : une seule entree, ses trois enveloppes en boucle.
    facade.pressZone(5);
    CHECK(facade.page().module == "ENV1");
    facade.pressZone(5);
    facade.pressZone(5);
    CHECK(facade.page().module == "ENV3");
    facade.pressZone(5);
    CHECK(facade.page().module == "ENV1");

    // LFO : LFO 1 a 4, STEPS, MOD ; MOD garde ses pages pour stepPage.
    facade.pressZone(6);
    for (int i = 0; i < 4; ++i)
        facade.pressZone(6);
    CHECK(facade.moduleName() == "STEPS");
    facade.pressZone(6);
    CHECK(facade.page().module == "MOD1 1-8");
    facade.stepPage(1);
    CHECK(facade.page().module == "MOD2 9-16");

    // Une zone retrouve le module qu'elle montrait, a sa page.
    facade.pressZone(4);
    CHECK(facade.moduleName() == "AMP");
    facade.pressZone(4); // une seule page : rien ne bouge
    CHECK(facade.moduleName() == "AMP");
    facade.pressZone(6);
    CHECK(facade.page().module == "MOD2 9-16");
    facade.pressZone(6);
    CHECK(facade.page().module == "LFO1");

    // Le clavier du Mac et les zones se melent : la zone suit le module affiche.
    facade.stepModule(1); // STEPS
    CHECK(facade.zone() == 6);
    facade.stepModule(2); // FX
    CHECK(facade.zone() == 7);
    facade.pressZone(7);
    CHECK(facade.moduleName() == "FXSET");

    facade.pressZone(9); // hors des huit zones et de la zone MOD elargie (8, 33.C.2) : rien
    facade.pressZone(-1);
    CHECK(facade.moduleName() == "FXSET");
}

TEST_CASE("facade : le menu des reglages suit la chaine d'effets, la page BUS en dernier", "[facade][fx]")
{
    Facade facade;
    Patch patch = testing::bare(defaultPatch());
    const auto put = [&patch](int c, efx::Type type) { patch.params[static_cast<std::size_t>(param::ofFx(c, efx::type))] = static_cast<float>(type); };
    const auto walk = [&facade]
    {
        std::string all;
        const int count = facade.marks().pages;
        for (int i = 0; i < count; ++i)
        {
            all += facade.page().module + " ";
            facade.stepPage(1);
        }
        return all;
    };

    // Chaine vide : la page BUS seule.
    facade.follow(patch);
    facade.openFxPages();
    CHECK(facade.fxPagesOpen());
    CHECK(facade.zone() == 7);
    CHECK(walk() == "BUS ");

    // Ordre des cases ; KILL, LOFI et GAIN n'ont pas de page ; un effet pose deux fois ne compte qu'une fois.
    put(0, efx::dist);
    put(1, efx::kill);
    put(2, efx::comb);
    put(3, efx::lofi);
    put(4, efx::dist);
    put(5, efx::gain);
    put(7, efx::dly);
    CHECK_FALSE(facade.follow(patch)); // la page BUS reste a l'ecran, devenue la derniere
    CHECK(facade.page().module == "BUS");
    CHECK(facade.marks().current == 3);
    facade.openFxPages();
    CHECK(walk() == "FX.DIST FX.COMB FX.DLY BUS ");

    // La page montree reste quand la chaine change autour d'elle.
    facade.stepPage(1);
    REQUIRE(facade.page().module == "FX.COMB");
    put(0, efx::off);
    put(1, efx::flng);
    CHECK_FALSE(facade.follow(patch)); // FX.FLNG FX.COMB FX.DIST FX.DLY BUS : FX.COMB reste a l'ecran
    CHECK(facade.page().module == "FX.COMB");
    put(2, efx::off); // son effet quitte la chaine : la page de meme rang
    CHECK(facade.follow(patch));
    CHECK(facade.page().module == "FX.DIST");

    // Bouton FX seul : retour aux 8 cases ; depuis une autre zone aussi.
    facade.closeFxPages();
    CHECK(facade.page().module == "FX");
    CHECK_FALSE(facade.fxPagesOpen());
    facade.closeFxPages(); // hors du menu : rien
    CHECK(facade.page().module == "FX");
    facade.openFxPages();
    CHECK(facade.page().module == "FX.FLNG"); // toujours le premier effet reglable
    facade.pressZone(7);
    CHECK(facade.page().module == "FX");
    facade.openFxPages();
    facade.pressZone(4);
    facade.pressZone(7);
    CHECK(facade.page().module == "FX");
    facade.stepPage(1); // le module FX n'a plus que ses 8 cases
    CHECK(facade.page().module == "FX");
}

TEST_CASE("facade : la note du peigne avance d'un demi-ton par cran", "[facade][fx]")
{
    Facade facade;
    Patch patch = testing::bare(defaultPatch());
    patch.params[static_cast<std::size_t>(param::ofFx(2, efx::type))] = static_cast<float>(efx::comb);
    facade.follow(patch);
    facade.openFxPages();
    REQUIRE(facade.page().module == "FX.COMB");
    REQUIRE(facade.page().ids[0] == param::fxCombNote);
    CHECK_FALSE(facade.continuousAt(0, patch));
    CHECK(facade.continuousAt(1, patch)); // FMAX
    CHECK_FALSE(facade.turn(0, Facade::notch - 1, false, patch));
    const auto change = facade.turn(0, 1 + 4 * Facade::notch, false, patch);
    REQUIRE(change);
    CHECK(change->value == 10.0f); // de fa 2 (5) a la# 2 : l'exemple du cadrage
    patch.params[static_cast<std::size_t>(param::fxCombNote)] = 36.0f;
    CHECK_FALSE(facade.turn(0, Facade::notch, false, patch)); // borne a do 5
}

TEST_CASE("facade : changer de zone relache l'encodeur touche", "[facade][zones]")
{
    Facade facade;
    REQUIRE(facade.touch(1));
    facade.pressZone(1);
    CHECK(facade.touched() == -1);
    CHECK(facade.page().module == "MATRIX");
    facade.pressZone(1);
    CHECK(facade.page().module == "MATRIXA");
}

TEST_CASE("facade : le choix d'un effet saute OFF et les effets deja poses (slice 30)", "[facade][fx][chain]")
{
    Facade facade;
    Patch patch = defaultPatch(); // DIST LOFI EQ CLIP CHOR DLY REV GAIN
    goTo(facade, "FX");
    const int typeId = param::ofFx(0, efx::type);
    const auto notch = [&](int steps)
    {
        const auto change = facade.turn(0, steps, false, patch, true);
        if (change)
            patch.params[static_cast<std::size_t>(change->id)] = change->value;
        return change.has_value();
    };
    // Depuis DIST (rang 10), vers le haut : GATE, DROP, FLNG, LFO ; butee (CLIP et EQ sont poses).
    REQUIRE(notch(64));
    CHECK(value(patch, typeId) == static_cast<float>(efx::gate));
    while (notch(64)) {}
    CHECK(value(patch, typeId) == static_cast<float>(efx::lfo));
    // Vers le bas : les effets des autres cases sont sautes, OFF n'est jamais atteint.
    while (notch(-64))
    {
        const int now = static_cast<int>(value(patch, typeId));
        CHECK(now != efx::off);
        for (int c = 1; c < efx::cases; ++c)
            CHECK(now != static_cast<int>(value(patch, param::ofFx(c, efx::type))));
    }
    CHECK(value(patch, typeId) == static_cast<float>(efx::filt)); // FILT (rang 1) est hors chaine depuis la slice 31 : butee sur lui
}

// ---- Slice 32 : DEST et DEP sur la page LFOn ------------------------------

TEST_CASE("facade : DEST et DEP de la page LFO reglent la route principale du LFO (slice 32)", "[facade][lfo][routes]")
{
    Facade facade;
    Patch patch = defaultPatch();
    goTo(facade, "LFO");
    REQUIRE(facade.page().ids[3] == icon::lfoDestFirst);
    REQUIRE(facade.page().ids[7] == icon::lfoDepthFirst);
    CHECK(facade.page().names[3] == "DEST");
    CHECK(facade.page().names[7] == "DEP");
    REQUIRE(icon::mainRoute(patch, 0) == -1);
    CHECK(icon::valueText(icon::lfoDestFirst, patch) == "---");
    CHECK(icon::longName(icon::lfoDestFirst, "DEST", patch) == "LFO1 DESTINATION");
    CHECK(icon::longName(icon::lfoDepthFirst + 1, "DEP", patch) == "LFO2 DEPTH");

    // Sans route : DEP ne fait rien, DEST vers le bas non plus.
    CHECK_FALSE(turnRoute(facade, patch, 7, 256, false, false));
    CHECK_FALSE(turnRoute(facade, patch, 3, -Facade::notch, false, false));
    // Un cran vers le haut ouvre la premiere route libre : source LFO1, profondeur 0.
    CHECK_FALSE(turnRoute(facade, patch, 3, Facade::notch - 1, false, false));
    REQUIRE(turnRoute(facade, patch, 3, 1, false, false));
    const int r = icon::mainRoute(patch, 0);
    REQUIRE(r >= 0);
    const auto route = static_cast<std::size_t>(r);
    CHECK(patch.routes[route].source == source::lfo1);
    CHECK(patch.params[static_cast<std::size_t>(param::ofRoute(r))] == 0.0f);
    CHECK(icon::valueText(icon::lfoDestFirst, patch) != "---");

    // Chaque cran change la cible, sans validation ; la liste traverse les modules.
    const int first = patch.routes[route].dest;
    REQUIRE(turnRoute(facade, patch, 3, Facade::notch, false, false));
    CHECK(patch.routes[route].dest != first);
    std::vector<int> modules;
    for (int i = 0; i < 400; ++i)
    {
        turnRoute(facade, patch, 3, Facade::notch, false, false);
        const int group = destGroupOf(patch.routes[route].dest);
        if (std::find(modules.begin(), modules.end(), group) == modules.end())
            modules.push_back(group);
        REQUIRE(patch.routes[route].dest != param::ofRoute(r)); // jamais sa propre profondeur
    }
    CHECK(modules.size() > 4);
    CHECK_FALSE(turnRoute(facade, patch, 3, Facade::notch, false, false)); // butee en haut

    // DEP regle la profondeur de cette route, comme un reglage continu.
    REQUIRE(turnRoute(facade, patch, 7, 256, false, false));
    CHECK(patch.params[static_cast<std::size_t>(param::ofRoute(r))] > 0.0f);
    CHECK(icon::valueOf(patch, icon::lfoDepthFirst) == patch.params[static_cast<std::size_t>(param::ofRoute(r))]);

    // Une seconde route du meme LFO, posee dans MOD : la page le compte, DEST garde la premiere.
    int other = -1;
    for (int k = 0; k < numRoutes && other < 0; ++k)
        if (patch.routes[static_cast<std::size_t>(k)].source == source::none)
            other = k;
    REQUIRE(other > r);
    setRoute(patch, other, source::lfo1, param::ofFilter(0, flt::cutoff));
    CHECK(icon::lfoRoutes(patch, 0) == 2);
    CHECK(icon::mainRoute(patch, 0) == r);

    // Tout en bas : « --- », la route principale est liberee ; la seconde devient la principale.
    for (int i = 0; i < 600 && icon::mainRoute(patch, 0) == r; ++i)
        turnRoute(facade, patch, 3, -Facade::notch, false, false);
    CHECK(patch.routes[route].source == source::none);
    CHECK(patch.params[static_cast<std::size_t>(param::ofRoute(r))] == 0.0f);
    CHECK(icon::mainRoute(patch, 0) == other);

    // La page LFO2 vise le LFO 2 ; les gestes de page (hasard, retour au patch sauve) ne touchent ni DEST ni DEP.
    facade.stepPage(1);
    CHECK(facade.page().ids[3] == icon::lfoDestFirst + 1);
    for (const auto& change : facade.pageSaved(patch, defaultPatch()))
        CHECK(change.id < icon::lfoDestFirst);
}

TEST_CASE("facade : viser en tournant, la case d'une autre page devient la cible du LFO (slice 32.B)", "[facade][lfo][routes]")
{
    // Applique les reglages d'une visee comme l'hote : source et cible par setRoute.
    const auto apply = [](Patch& patch, const std::vector<Facade::Change>& changes)
    {
        for (const auto& change : changes)
        {
            const bool source = icon::isRouteSource(change.id);
            REQUIRE((source || icon::isRouteDest(change.id)));
            const int r = change.id - (source ? icon::routeSourceFirst : icon::routeDestFirst);
            const Route now = patch.routes[static_cast<std::size_t>(r)];
            setRoute(patch, r, source ? static_cast<int>(change.value) : now.source, source ? now.dest : static_cast<int>(change.value));
        }
    };
    Facade facade;
    Patch patch = defaultPatch();
    const int cutoff = param::ofFilter(0, flt::cutoff);

    // Hors d'une page LFOn : rien a armer.
    goTo(facade, "FILTER");
    CHECK_FALSE(facade.aim());
    CHECK_FALSE(facade.aimHeld());
    CHECK_FALSE(facade.aimAt(0, patch));

    // Page LFO2 : la visee arme le LFO 2, et tient d'une page a l'autre.
    goTo(facade, "LFO");
    facade.stepPage(1);
    REQUIRE(facade.page().ids[3] == icon::lfoDestFirst + 1);
    REQUIRE(facade.aim());
    CHECK_FALSE(facade.aim());
    CHECK(facade.aiming() == 1);
    // La case DEST elle-meme n'est pas une cible : la visee reste armee.
    CHECK_FALSE(facade.aimAt(3, patch));
    CHECK(facade.aiming() == 1);
    goTo(facade, "FILTER");
    CHECK(facade.aiming() == 1);
    int encoder = -1;
    for (int e = 0; e < 8 && encoder < 0; ++e)
        if (facade.page().ids[static_cast<std::size_t>(e)] == cutoff)
            encoder = e;
    REQUIRE(encoder >= 0);

    // Sans route : la premiere route libre s'ouvre sur le LFO 2, puis prend la cible.
    REQUIRE(icon::mainRoute(patch, 1) == -1);
    const auto opened = facade.aimAt(encoder, patch);
    REQUIRE(opened);
    REQUIRE(opened->size() == 2);
    apply(patch, *opened);
    const int r = icon::mainRoute(patch, 1);
    REQUIRE(r >= 0);
    CHECK(patch.routes[static_cast<std::size_t>(r)].dest == cutoff);
    CHECK(patch.params[static_cast<std::size_t>(param::ofRoute(r))] == 0.0f);
    // Retour a la page du LFO vise ; la touche encore tenue ne vise plus rien.
    CHECK(facade.moduleName() == "LFO");
    CHECK(facade.page().ids[3] == icon::lfoDestFirst + 1);
    CHECK(facade.aiming() == -1);
    CHECK(facade.aimHeld());
    CHECK_FALSE(facade.aimAt(0, patch));
    CHECK_FALSE(facade.aim());
    REQUIRE(facade.endAim());
    CHECK_FALSE(facade.aimHeld());
    CHECK_FALSE(facade.endAim());

    // Route deja ouverte : seule la cible change, la profondeur est gardee.
    patch.params[static_cast<std::size_t>(param::ofRoute(r))] = 0.5f;
    REQUIRE(facade.aim());
    goTo(facade, "AMP");
    std::optional<std::vector<Facade::Change>> moved;
    for (int e = 0; e < 8 && !moved; ++e)
        moved = facade.aimAt(e, patch);
    REQUIRE(moved);
    REQUIRE(moved->size() == 1);
    CHECK(moved->front().id == icon::routeDestFirst + r);
    apply(patch, *moved);
    CHECK(patch.routes[static_cast<std::size_t>(r)].dest != cutoff);
    CHECK(patch.params[static_cast<std::size_t>(param::ofRoute(r))] == 0.5f);
    CHECK(facade.moduleName() == "LFO");
    facade.endAim();
    // Rejouee sur la cible deja en service : la visee aboutit sans rien ecrire.
    const int dest = patch.routes[static_cast<std::size_t>(r)].dest;
    REQUIRE(facade.aim());
    goTo(facade, "AMP");
    std::optional<std::vector<Facade::Change>> same;
    for (int e = 0; e < 8 && !same; ++e)
        if (facade.page().ids[static_cast<std::size_t>(e)] == dest)
            same = facade.aimAt(e, patch);
    REQUIRE(same);
    CHECK(same->empty());
    facade.endAim();

    // Relachee sans viser : la page reste ou elle est.
    goTo(facade, "LFO");
    REQUIRE(facade.aim());
    goTo(facade, "AMP");
    REQUIRE(facade.endAim());
    CHECK(facade.moduleName() == "AMP");
}

TEST_CASE("facade : zone MOD elargie, ENV puis LFO, STEPS et MOD en boucle (33.C.2)", "[facade][zones]")
{
    host::Facade facade;
    facade.pressZone(host::Facade::modZone); // depuis OP : la zone LFO au depart
    CHECK(facade.page().module == "LFO1");
    std::vector<std::string> seen;
    for (int press = 0; press < 12 && (seen.empty() || facade.page().module != "LFO1"); ++press)
    {
        facade.pressZone(host::Facade::modZone);
        seen.push_back(facade.page().module);
    }
    // LFO2 a LFO4, STEPS, MOD (sa page affichee), puis ENV1 a ENV3, puis retour a LFO1.
    REQUIRE(seen.size() == 9);
    CHECK(seen[0] == "LFO2");
    CHECK(seen[2] == "LFO4");
    CHECK(seen[5] == "ENV1");
    CHECK(seen[7] == "ENV3");
    CHECK(seen[8] == "LFO1");
    facade.pressZone(5); // ENV par son bouton, puis une autre zone
    facade.pressZone(0);
    facade.pressZone(host::Facade::modZone); // revient a la zone LFO, vue la derniere par ce bouton
    CHECK(facade.zone() == 6);
}

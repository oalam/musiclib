#include "engine/Patch.h"
#include "engine/Params.h"

#include "engine/Wavetable.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

TEST_CASE("un patch se lit par les noms de ses parametres")
{
    const auto p = parsePatch(R"({
        "name": "essai",
        "params": { "op2.ratio": 2.0, "op1.table": "saw", "amp.level": 0.5 },
        "matrices": [ { "preset": "STACK" }, null,
                      { "cells": [ { "from": 2, "to": 1, "depth": 0.3, "type": "ring" } ], "out": [1, 0, 0.5, 0] } ]
    })");
    CHECK(p.name == "essai");
    CHECK(p.params[static_cast<std::size_t>(param::ofOp(1, op::ratio))] == 2.0f);
    CHECK(p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] == static_cast<float>(findFactoryTable("saw")));
    CHECK(p.params[static_cast<std::size_t>(param::ampLevel)] == 0.5f);
    // non cite : valeur par defaut
    CHECK(p.params[static_cast<std::size_t>(param::ofOp(0, op::ratio))] == 1.0f);

    CHECK(p.matrices.usedCount() == 2);
    CHECK_FALSE(p.matrices.slots[1].used);
    const auto& third = p.matrices.slots[2].state;
    CHECK(third.depth[static_cast<std::size_t>(cellIndex(1, 0))] == Approx(0.3f));
    CHECK(third.type[static_cast<std::size_t>(cellIndex(1, 0))] == CellType::ring);
    CHECK(third.out[2] == 0.5f);
}

TEST_CASE("le patch par defaut joue PARA")
{
    const auto p = defaultPatch();
    CHECK(p.matrices.usedCount() == 1);
    CHECK(p.matrices.at(1.0f).out[3] == 1.0f);
}

TEST_CASE("un patch fautif leve PatchError")
{
    CHECK_THROWS_AS(parsePatch("{ pas du json"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op9.ratio": 1 } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op1.ratio": 99 } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op1.table": "inconnue" } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op1.ratio": "saw" } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "matrices": [ { "preset": "INCONNU" } ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "matrices": [ { "cells": [ { "from": 5, "to": 1, "depth": 0.1 } ] } ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "matrices": [ { "cells": [ { "from": 2, "to": 1, "depth": 2 } ] } ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "matrices": [ { "out": [1, 0] } ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "matrices": [null,null,null,null,null,null,null,null,null] })"), PatchError);
    CHECK_THROWS_AS(loadPatchFile("/nulle/part/patch.json"), PatchError);
}

TEST_CASE("les patchs du depot se lisent")
{
    const std::filesystem::path dir = MISSTABLES_PATCHES;
    CHECK(loadPatchFile(dir / "para.json").name == "para");
    CHECK(loadPatchFile(dir / "stack.json").name == "stack");
    CHECK(loadPatchFile(dir / "glide.json").matrices.usedCount() == 3);
}

TEST_CASE("le mode de phase d'un operateur se cite par son nom")
{
    const Patch p = parsePatch(R"({ "params": { "op2.phase": "FREE", "op3.phase": "RESET" } })");
    CHECK(p.params[static_cast<std::size_t>(param::ofOp(1, op::phase))] == phaseFree);
    CHECK(p.params[static_cast<std::size_t>(param::ofOp(2, op::phase))] == phaseReset);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op1.phase": "LIBRE" } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op1.ratio": "FREE" } })"), PatchError);
}

TEST_CASE("un patch porte ses routes de modulation")
{
    const Patch p = parsePatch(R"({
        "params": { "lfo1.shape": "ramp", "lfo1.mode": "TRG", "lfo1.speed": -8, "lfo1.mult": "FIX64", "env2.decay": 0.5, "macro3": 0.5 },
        "routes": [ { "source": "lfo1", "dest": "matrix.position", "depth": 0.25 },
                    null,
                    { "source": "macro3", "dest": "route1.depth", "depth": -0.5 } ] })");
    CHECK(p.routes[0].source == source::lfo1);
    CHECK(p.routes[0].dest == param::matrixPosition);
    CHECK(p.params[static_cast<std::size_t>(param::ofRoute(0))] == 0.25f);
    CHECK(p.routes[1].source == source::none);
    CHECK(p.routes[2].dest == param::ofRoute(0));
    CHECK(p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::shape))] == static_cast<float>(lfo::ramp));
    CHECK(p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::mode))] == static_cast<float>(lfo::trg));
    CHECK(p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::mult))] == static_cast<float>(lfo::multSteps + 6));
    CHECK(p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::speed))] == -8.0f);

    CHECK_THROWS_AS(parsePatch(R"({ "routes": [ { "source": "lfo9", "dest": "amp.level", "depth": 0.1 } ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "routes": [ { "source": "lfo1", "dest": "op1.table", "depth": 0.1 } ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "routes": [ { "source": "lfo1", "dest": "amp.level", "depth": 2 } ] })"), PatchError);
}

TEST_CASE("un patch porte une liste de formes par operateur")
{
    const Patch p = parsePatch(R"({ "wavelists": {
        "op1": [ { "table": "sine" }, null, { "table": "harmo", "cycle": 64 }, { "table": "square" } ],
        "op3": [ null, null ] } })");
    REQUIRE(p.wavelists[0] != nullptr);
    CHECK(p.wavelists[0]->frames() == 3); // l'emplacement vide est saute
    CHECK(p.wavelists[1] == nullptr);
    CHECK(p.wavelists[2] == nullptr); // que des vides : pas de liste

    const auto bin = [](const Wavetable& t, int frame, int k) {
        return std::abs(t.spectrum()[static_cast<std::size_t>(frame * Wavetable::bins + k)]);
    };
    const auto& harmo = factoryTable(findFactoryTable("harmo"));
    CHECK(bin(*p.wavelists[0], 0, 2) < 1.0e-3f);                          // sinus
    CHECK(bin(*p.wavelists[0], 1, 64) == Approx(bin(harmo, 63, 64)));     // le 64e cycle de harmo
    CHECK(bin(*p.wavelists[0], 2, 3) > 100.0f);                           // carre
}

TEST_CASE("une liste de formes fautive leve PatchError")
{
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": [ ] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": { "op5": [ { "table": "saw" } ] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": { "op1": [ { "table": "inconnue" } ] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": { "op1": [ { "table": "saw", "cycle": 2 } ] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": { "op1": [ { "table": "harmo", "cycle": 0 } ] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": { "op1": [ { "cycle": 1 } ] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "wavelists": { "op1": [null,null,null,null,null,null,null,null,null] } })"), PatchError);
}

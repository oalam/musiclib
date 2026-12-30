#include "engine/Patch.h"
#include "engine/Effects.h"
#include "engine/Params.h"
#include "engine/Source.h"

#include "engine/Wavetable.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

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
    CHECK(loadPatchFile(dir / "essais" / "para.json").name == "para");
    CHECK(loadPatchFile(dir / "essais" / "stack.json").name == "stack");
    CHECK(loadPatchFile(dir / "essais" / "glide.json").matrices.usedCount() == 3);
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

TEST_CASE("sauver : seuls les reglages changes s'ecrivent, par leur nom, le reste du texte est garde")
{
    const std::string text = R"({
        "name": "essai",
        "params": { "op2.ratio": 2.0, "op1.table": "saw", "filter1.cutoff": 400 },
        "routes": [ { "source": "lfo1", "dest": "op1.position", "depth": 0.25 } ],
        "matrices": [ { "preset": "STACK" } ]
    })";
    Patch edited = parsePatch(text);
    const auto set = [&edited](int id, float v) { edited.params[static_cast<std::size_t>(id)] = v; };
    set(param::ofOp(1, op::ratio), 3.5f);
    set(param::ofOp(0, op::table), static_cast<float>(findFactoryTable("sine")));
    set(param::ofLfo(0, lfo::shape), static_cast<float>(lfo::square));
    set(param::ampAttack, 0.1f);
    set(param::ofRoute(0), -0.5f);

    const std::string out = updatePatchJson(text, edited);
    CHECK(out.find("\"op2.ratio\": 3.5") != std::string::npos);
    CHECK(out.find("\"op1.table\": \"sine\"") != std::string::npos);
    CHECK(out.find("\"lfo1.shape\": \"square\"") != std::string::npos);
    CHECK(out.find("\"amp.attack\": 0.1,") != std::string::npos); // le nombre le plus court, pas 0.10000000149
    CHECK(out.find("\"depth\": -0.5") != std::string::npos);      // la profondeur dans sa route
    CHECK(out.find("route1.depth") == std::string::npos);
    CHECK(out.find("\"filter1.cutoff\": 400") != std::string::npos); // non touche : garde
    CHECK(out.find("amp.decay") == std::string::npos);               // non touche, absent : reste absent
    CHECK(out.find("STACK") != std::string::npos);
    CHECK(out.find("\"name\"") < out.find("\"params\""));            // ordre des cles garde

    const Patch back = parsePatch(out);
    CHECK(back.params == edited.params);
    CHECK(back.name == "essai");

    // Un patch sans fichier : texte vide d'objet, le nom et les reglages s'y ajoutent.
    Patch fresh = defaultPatch();
    fresh.name = "neuf";
    fresh.params[static_cast<std::size_t>(param::ampLevel)] = 0.5f;
    const Patch read = parsePatch(updatePatchJson("{}", fresh));
    CHECK(read.name == "neuf");
    CHECK(read.params == fresh.params);

    CHECK_THROWS_AS(updatePatchJson("{ pas du json", edited), PatchError);
}

TEST_CASE("sauver : aller-retour sur tous les patchs du depot")
{
    const std::filesystem::path dir = MISSTABLES_PATCHES;
    int seen = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(dir))
    {
        if (entry.path().extension() != ".json")
            continue;
        INFO(entry.path().string());
        std::ifstream file(entry.path());
        std::ostringstream text;
        text << file.rdbuf();
        const auto tables = dir.parent_path() / "tables";
        const Patch read = parsePatch(text.str(), tables);

        // Rien de change : les memes reglages a la relecture.
        CHECK(parsePatch(updatePatchJson(text.str(), read, tables), tables).params == read.params);

        // Tous les reglages continus deplaces, sauf les profondeurs de route
        // (elles vivent dans les routes) : relus a l'identique.
        Patch edited = read;
        const auto& table = paramTable();
        for (std::size_t i = 0; i < table.size(); ++i)
            if (table[i].continuous)
                edited.params[i] = table[i].min + 0.37f * (table[i].max - table[i].min);
        const Patch back = parsePatch(updatePatchJson(text.str(), edited, tables), tables);
        CHECK(back.params == edited.params);
        CHECK(back.matrices.usedCount() == read.matrices.usedCount());
        ++seen;
    }
    CHECK(seen >= 60);
}

TEST_CASE("sauver : les reglages du bus changes vont dans l'objet bus")
{
    Patch edited = parsePatch(R"({ "name": "b", "bus": { "delay.feedback": 0.6 } })");
    REQUIRE(edited.bus.has_value());
    (*edited.bus)[bus::delayTime] = 8.0f;
    (*edited.bus)[bus::delayPing] = 1.0f;
    (*edited.bus)[bus::reverbTime] = 5.5f;
    const std::string out = updatePatchJson(R"({ "name": "b", "bus": { "delay.feedback": 0.6 } })", edited);
    CHECK(out.find("\"delay.time\": 8") != std::string::npos); // en 128es de mesure (slice 26.E)
    CHECK(out.find("\"delay.ping\": \"ON\"") != std::string::npos);
    CHECK(out.find("\"reverb.time\": 5.5") != std::string::npos);
    CHECK(out.find("\"delay.feedback\": 0.6") != std::string::npos);
    CHECK(parsePatch(out).bus == edited.bus);

    // Un patch sans bus, non touche : toujours sans bus.
    Patch plain = parsePatch(R"({ "name": "p" })");
    CHECK(updatePatchJson(R"({ "name": "p" })", plain).find("bus") == std::string::npos);
    plain.bus = defaultBus();
    (*plain.bus)[bus::reverbHpf] = 120.0f;
    const Patch back = parsePatch(updatePatchJson(R"({ "name": "p" })", plain));
    REQUIRE(back.bus.has_value());
    CHECK((*back.bus)[bus::reverbHpf] == 120.0f);
}

TEST_CASE("les pas d'un LFO se lisent en demi-tons")
{
    const Patch p = parsePatch(R"({ "params": { "lfo2.shape": "step", "op3.pitch": -5 },
                                    "steps": { "lfo2": [0, 7, 12, -24] } })");
    CHECK(p.params[static_cast<std::size_t>(param::ofLfo(1, lfo::shape))] == static_cast<float>(lfo::step));
    CHECK(p.params[static_cast<std::size_t>(param::ofOp(2, op::pitch))] == -5.0f);
    CHECK(p.steps[1].count == 4);
    CHECK(p.steps[1].values[1] == Catch::Approx(7.0f / 24.0f));
    CHECK(p.steps[1].values[3] == -1.0f);
    CHECK(p.steps[0].count == 0);
}

TEST_CASE("une liste de pas fautive leve PatchError")
{
    CHECK_THROWS_AS(parsePatch(R"({ "steps": [0, 7] })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "steps": { "lfo5": [0] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "steps": { "lfo1": [] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "steps": { "lfo1": [0, 25] } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "steps": { "lfo1": [0, "do"] } })"), PatchError);
    std::string many = R"({ "steps": { "lfo1": [0)";
    for (int i = 0; i < 64; ++i)
        many += ", 0";
    CHECK_THROWS_AS(parsePatch(many + "] } }"), PatchError);
}

TEST_CASE("sauver un patch garde ses pas")
{
    const std::string text = R"({ "params": { "lfo1.shape": "step" }, "steps": { "lfo1": [0, 3, 7] } })";
    Patch p = parsePatch(text);
    p.params[static_cast<std::size_t>(param::ofOp(0, op::pitch))] = 7.0f;
    const Patch back = parsePatch(updatePatchJson(text, p));
    CHECK(back.steps[0].count == 3);
    CHECK(back.params[static_cast<std::size_t>(param::ofOp(0, op::pitch))] == 7.0f);
}

TEST_CASE("pas regles en jeu : nombre borne de 1 a 64, valeur en demi-tons bornee a 24", "[steps]")
{
    Patch p = defaultPatch();
    setStep(p, lfo::lengthId(1), 3.0f);
    setStep(p, lfo::stepId(1, 2), 7.0f);
    CHECK(p.steps[1].count == 3);
    CHECK(p.steps[1].values[2] == Catch::Approx(7.0f / 24.0f));
    CHECK(stepOf(p, lfo::lengthId(1)) == 3.0f);
    CHECK(stepOf(p, lfo::stepId(1, 2)) == 7.0f);
    CHECK(p.steps[0].count == 0); // les autres LFO ne bougent pas

    setStep(p, lfo::stepId(1, 0), 40.0f);
    CHECK(stepOf(p, lfo::stepId(1, 0)) == 24.0f);
    setStep(p, lfo::stepId(1, 0), -7.25f);
    CHECK(stepOf(p, lfo::stepId(1, 0)) == -7.25f);
    setStep(p, lfo::lengthId(1), 0.0f);
    CHECK(p.steps[1].count == 1);
    setStep(p, lfo::lengthId(1), 99.0f);
    CHECK(p.steps[1].count == lfo::maxSteps);

    // Raccourcir puis rallonger retrouve les valeurs.
    setStep(p, lfo::lengthId(1), 2.0f);
    setStep(p, lfo::lengthId(1), 3.0f);
    CHECK(stepOf(p, lfo::stepId(1, 2)) == 7.0f);

    // Hors des rangs : sans effet.
    const Patch before = p;
    setStep(p, -1, 5.0f);
    setStep(p, lfo::stepIds, 5.0f);
    CHECK(p.steps[3].values == before.steps[3].values);
    CHECK(stepOf(p, lfo::stepIds) == 0.0f);
}

TEST_CASE("sauver un patch ecrit la liste de pas changee et garde les autres", "[steps]")
{
    const std::string text = R"({ "steps": { "lfo1": [0, 3, 7], "lfo3": [0.123456, -12] } })";
    Patch p = parsePatch(text);
    setStep(p, lfo::stepId(0, 1), 5.0f);
    setStep(p, lfo::lengthId(0), 4.0f);
    setStep(p, lfo::stepId(0, 3), -0.5f);
    setStep(p, lfo::lengthId(1), 2.0f);
    setStep(p, lfo::stepId(1, 1), 12.0f);
    const std::string out = updatePatchJson(text, p);
    CHECK(out.find("0.123456") != std::string::npos); // liste non touchee : telle qu'ecrite
    CHECK(out.find("-0.5") != std::string::npos);
    CHECK(out.find("5.0") == std::string::npos);      // un pas entier s'ecrit sans virgule
    const Patch back = parsePatch(out);
    CHECK(back.steps[0].count == 4);
    CHECK(stepOf(back, lfo::stepId(0, 3)) == -0.5f);
    CHECK(stepOf(back, lfo::stepId(0, 1)) == 5.0f);
    CHECK(stepOf(back, lfo::stepId(0, 2)) == 7.0f);
    CHECK(back.steps[1].count == 2);
    CHECK(stepOf(back, lfo::stepId(1, 1)) == 12.0f);
    CHECK(back.steps[2].count == 2);
    CHECK(back.steps[2].values[0] == Catch::Approx(0.123456f / 24.0f));

    // Sans objet "steps" au depart, et rien d'ecrit quand rien ne change.
    Patch fresh = parsePatch("{}");
    CHECK(updatePatchJson("{}", fresh).find("steps") == std::string::npos);
    setStep(fresh, lfo::lengthId(3), 2.0f);
    setStep(fresh, lfo::stepId(3, 1), 7.0f);
    const Patch written = parsePatch(updatePatchJson("{}", fresh));
    CHECK(written.steps[3].count == 2);
    CHECK(stepOf(written, lfo::stepId(3, 1)) == 7.0f);
}

TEST_CASE("cases de la source : lues par leur rang ou par leur nom, une seule fois", "[source]")
{
    const Patch p = parsePatch(R"({
        "params": { "source.m7": 0.3, "source.m1": 0.2, "source.timbre": 0.9, "source.model": "KICK" },
        "routes": [ { "source": "lfo1", "dest": "source.m7", "depth": 0.5 },
                    { "source": "lfo2", "dest": "source.m2", "depth": 0.1 } ] })");
    CHECK(p.params[static_cast<std::size_t>(param::ofSourceCase(6))] == 0.3f);
    CHECK(p.params[static_cast<std::size_t>(param::srcHarmonics)] == 0.2f);
    CHECK(p.params[static_cast<std::size_t>(param::srcTimbre)] == 0.9f);
    CHECK(p.params[static_cast<std::size_t>(param::srcMorph)] == 0.5f);             // absente : son defaut
    CHECK(p.params[static_cast<std::size_t>(param::ofSourceCase(7))] == 0.0f);
    CHECK(p.routes[0].dest == param::ofSourceCase(6));
    CHECK(p.routes[1].dest == param::srcTimbre);

    CHECK_THROWS_AS(parsePatch(R"({ "params": { "source.m1": 0.2, "source.harmonics": 0.4 } })"), PatchError); // deux fois la case 1
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "source.model": "KICK", "source.sdep": 0.3 } })"), PatchError); // nom d'aucune case du modele
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "source.m33": 0.3 } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "source.m7": 1.5 } })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "routes": [ { "source": "lfo1", "dest": "source.sdep", "depth": 0.1 } ] })"), PatchError);
}

TEST_CASE("sauver : une case de la source s'ecrit sous un seul nom", "[source]")
{
    const std::string text = R"({ "params": { "source.model": "GRAIN", "source.m1": 0.2, "source.m9": 0.1, "source.morph": 0.7 } })";
    Patch edited = parsePatch(text);
    edited.params[static_cast<std::size_t>(param::srcHarmonics)] = 0.6f;
    edited.params[static_cast<std::size_t>(param::ofSourceCase(8))] = 0.4f;
    edited.params[static_cast<std::size_t>(param::ofSourceCase(11))] = 0.25f;
    edited.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::swarm); // de Plaits a Plaits : les cases sont gardees

    const std::string out = updatePatchJson(text, edited);
    CHECK(out.find("\"source.harmonics\": 0.6") != std::string::npos); // le nom de Plaits de la case 1...
    CHECK(out.find("source.m1\"") == std::string::npos);               // ... a la place de l'autre forme
    CHECK(out.find("\"source.m9\": 0.4") != std::string::npos);
    CHECK(out.find("\"source.m12\": 0.25") != std::string::npos);
    CHECK(out.find("\"source.morph\": 0.7") != std::string::npos);     // non touchee : gardee
    CHECK(out.find("\"source.model\": \"SWARM\"") != std::string::npos);
    CHECK(parsePatch(out).params == edited.params);
}

TEST_CASE("SWARMER : un patch de machine se lit et s'ecrit par ses noms de case", "[source][swarmer]")
{
    // source.model est lu d'abord, quel que soit l'ordre des cles ; une case absente prend le defaut de la machine.
    const std::string text = R"({ "params": { "source.det": 0.25, "source.moct": 0.5, "source.model": "SWARMER", "source.pitch": -12 },
        "routes": [ { "source": "lfo1", "dest": "source.det", "depth": 0.2 } ] })";
    const Patch p = parsePatch(text);
    const auto at = [&](int c) { return p.params[static_cast<std::size_t>(param::ofSourceCase(c))]; };
    CHECK(p.params[static_cast<std::size_t>(param::srcModel)] == static_cast<float>(src::swarmer));
    CHECK(p.params[static_cast<std::size_t>(param::srcPitch)] == -12.0f);
    CHECK(at(2) == 0.25f);                         // DET : page 1, encodeur C
    CHECK(at(4) == 0.5f);                          // M.OCT
    CHECK(at(1) == Catch::Approx(80.0f / 127.0f)); // SWRM absent : la scie
    CHECK(at(3) == Catch::Approx(100.0f / 127.0f));
    CHECK(p.routes[0].dest == param::ofSourceCase(2));
    CHECK(parsePatch(R"({ "params": { "source.model": "SWARMER", "source.m3": 0.25 } })").params[static_cast<std::size_t>(param::ofSourceCase(2))] == 0.25f);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "source.model": "SWARMER", "source.sdep": 0.3 } })"), PatchError);

    // A l'ecriture : le nom de patch de la case.
    Patch edited = p;
    edited.params[static_cast<std::size_t>(param::ofSourceCase(6))] = 0.5f; // ANIM
    const std::string out = updatePatchJson(text, edited);
    CHECK(out.find("\"source.anim\": 0.5") != std::string::npos);
    CHECK(out.find("\"source.det\": 0.25") != std::string::npos);
    CHECK(out.find("source.m7") == std::string::npos);
    const Patch again = parsePatch(out);
    CHECK(again.params == edited.params);
}

TEST_CASE("FM DRUM : ses noms de case, dont ceux qui accolent la lettre de l'operateur", "[source][fmdrum]")
{
    const std::string text = R"({ "params": { "source.model": "FM DRUM", "source.sdep": 0.32, "source.deca": 0.25, "source.decb": 0.5,
                                              "source.dec": 0.75, "source.body": 0.6, "source.algo": 0.5 } })";
    const Patch p = parsePatch(text);
    const auto at = [&](int c) { return p.params[static_cast<std::size_t>(param::ofSourceCase(c))]; };
    CHECK(p.params[static_cast<std::size_t>(param::srcModel)] == static_cast<float>(src::fmDrum));
    CHECK(at(2) == 0.32f);
    CHECK(at(9) == 0.25f);
    CHECK(at(13) == 0.5f);
    CHECK(at(17) == 0.75f);
    CHECK(at(19) == 0.6f);
    CHECK(at(3) == 0.5f);
    // Une case absente prend le defaut de la machine : NDEC, WDTH.
    CHECK(at(25) == srccase::def(sourceInfo(src::fmDrum), 25));
    CHECK(at(29) == 1.0f);
    // Un nom d'une autre machine est refuse.
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "source.model": "FM DRUM", "source.swrm": 0.3 } })"), PatchError);
}

TEST_CASE("route : poser, changer, liberer une route en jeu", "[patch][route]")
{
    Patch p = defaultPatch();
    const auto depth = [&p](int r) { return p.params[static_cast<std::size_t>(param::ofRoute(r))]; };
    // Une source sur une route libre : elle nait vers op1.level, profondeur 0.
    p.params[static_cast<std::size_t>(param::ofRoute(2))] = 0.7f; // reste d'un patch : oublie a la naissance
    setRoute(p, 2, source::lfo2, -1);
    CHECK(p.routes[2].source == source::lfo2);
    CHECK(p.routes[2].dest == param::ofOp(0, op::level));
    CHECK(depth(2) == 0.0f);
    // Destination et source changent, la profondeur reste.
    p.params[static_cast<std::size_t>(param::ofRoute(2))] = 0.4f;
    setRoute(p, 2, source::lfo2, param::ofFilter(0, flt::cutoff));
    setRoute(p, 2, source::env1, param::ofFilter(0, flt::cutoff));
    CHECK(p.routes[2].source == source::env1);
    CHECK(p.routes[2].dest == param::ofFilter(0, flt::cutoff));
    CHECK(depth(2) == 0.4f);
    // Une destination qui n'est pas un reglage continu est refusee : l'ancienne reste.
    setRoute(p, 2, source::env1, param::ofOp(0, op::table));
    setRoute(p, 2, source::env1, param::count);
    CHECK(p.routes[2].dest == param::ofFilter(0, flt::cutoff));
    // Hors bornes : sans effet.
    setRoute(p, numRoutes, source::lfo1, param::ampLevel);
    setRoute(p, -1, source::lfo1, param::ampLevel);
    setRoute(p, 2, source::count, param::ampLevel);
    CHECK(p.routes[2].source == source::env1);
    // NONE libere la route : destination et profondeur oubliees.
    setRoute(p, 2, source::none, param::ofFilter(0, flt::cutoff));
    CHECK(p.routes[2].source == source::none);
    CHECK(p.routes[2].dest == -1);
    CHECK(depth(2) == 0.0f);
}

TEST_CASE("sauver : la liste des routes est recrite en entier des qu'une source ou une destination change", "[patch][route]")
{
    const std::string text = R"({
        "name": "essai",
        "params": { "op2.ratio": 2.0 },
        "routes": [ { "source": "lfo1", "dest": "op1.position", "depth": 0.25 },
                    { "source": "env1", "dest": "amp.level", "depth": 0.5 } ]
    })";
    Patch edited = parsePatch(text);
    // Route 2 liberee, route 4 posee : un trou au milieu, rien apres la derniere.
    setRoute(edited, 1, source::none, -1);
    setRoute(edited, 3, source::lfo2, param::ofFilter(0, flt::cutoff));
    edited.params[static_cast<std::size_t>(param::ofRoute(3))] = 0.4f;
    const std::string out = updatePatchJson(text, edited);
    // Nombre de fois ou `word` parait dans `in`.
    const auto count = [](const std::string& in, std::string_view word)
    {
        int n = 0;
        for (auto at = in.find(word); at != std::string::npos; at = in.find(word, at + word.size()))
            ++n;
        return n;
    };
    CHECK(count(out, "\"source\"") == 2);
    CHECK(count(out, "null") == 2); // routes 2 et 3 libres, au milieu
    CHECK(out.find("\"dest\": \"op1.position\"") < out.find("null"));
    CHECK(out.find("null") < out.find("\"dest\": \"filter1.cutoff\""));
    CHECK(out.find("\"source\": \"lfo2\"") != std::string::npos);
    CHECK(out.find("\"depth\": 0.4") != std::string::npos);
    CHECK(out.find("amp.level") == std::string::npos); // la route liberee est oubliee
    CHECK(out.find("route4.depth") == std::string::npos); // la profondeur vit dans sa route
    CHECK(out.find("\"op2.ratio\": 2.0") != std::string::npos);

    // Aller-retour : relu, le texte rend les routes et les profondeurs reglees.
    const Patch back = parsePatch(out);
    for (std::size_t r = 0; r < back.routes.size(); ++r)
    {
        CHECK(back.routes[r].source == edited.routes[r].source);
        CHECK(back.routes[r].dest == edited.routes[r].dest);
        CHECK(back.params[static_cast<std::size_t>(param::ofRoute(static_cast<int>(r)))]
              == edited.params[static_cast<std::size_t>(param::ofRoute(static_cast<int>(r)))]);
    }
    // Sauver ce qui vient d'etre sauve ne change rien.
    CHECK(updatePatchJson(out, back) == out);

    // Seule la profondeur a bouge : la liste garde sa forme, la profondeur change en place.
    Patch deeper = parsePatch(text);
    deeper.params[static_cast<std::size_t>(param::ofRoute(1))] = -0.5f;
    const std::string kept = updatePatchJson(text, deeper);
    CHECK(count(kept, "\"source\"") == 2);
    CHECK(kept.find("null") == std::string::npos);
    CHECK(kept.find("\"depth\": -0.5") != std::string::npos);

    // Toutes les routes liberees : la cle disparait.
    Patch none = parsePatch(text);
    setRoute(none, 0, source::none, -1);
    setRoute(none, 1, source::none, -1);
    CHECK(updatePatchJson(text, none).find("routes") == std::string::npos);

    // Une route posee sur un patch sans liste ; une case de machine s'ecrit sous son nom.
    const std::string bare = R"({ "params": { "source.model": "SWARMER" } })";
    Patch fresh = parsePatch(bare);
    setRoute(fresh, 0, source::macro1, param::ofSourceCase(1));
    fresh.params[static_cast<std::size_t>(param::ofRoute(0))] = 0.3f;
    const std::string written = updatePatchJson(bare, fresh);
    const Patch reread = parsePatch(written);
    CHECK(reread.routes[0].source == source::macro1);
    CHECK(reread.routes[0].dest == param::ofSourceCase(1));
    CHECK(written.find("source.m2") == std::string::npos);
}

TEST_CASE("matrice en jeu : case, sortie et type de l'emplacement regle", "[patch][matrix]")
{
    // Slice 8.G : PARA en A, STACK en B ; la position 2 designe B.
    Patch p = parsePatch(R"({ "name": "essai", "params": { "matrix.position": 2.0 },
                              "matrices": [ { "preset": "PARA" }, { "preset": "STACK" } ] })");
    const int c21 = cellIndex(1, 0); // OP 2 vers OP 1, 0,5 dans STACK
    CHECK(matrixOf(p, c21) == Approx(0.5f));
    setMatrix(p, 1, c21, 0.8f);
    CHECK(matrixOf(p, c21) == Approx(0.8f));
    CHECK(p.matrices.slots[0].state.depth[static_cast<std::size_t>(c21)] == 0.0f); // A n'a pas bouge
    setMatrix(p, 1, c21, 3.0f);
    CHECK(matrixOf(p, c21) == 1.0f); // borne
    setMatrix(p, 1, mtx::typeFirst + c21, static_cast<float>(CellType::ring));
    CHECK(matrixOf(p, mtx::typeFirst + c21) == static_cast<float>(CellType::ring));
    setMatrix(p, 1, mtx::typeFirst + c21, 9.0f);
    CHECK(p.matrices.slots[1].state.type[static_cast<std::size_t>(c21)] == CellType::ring); // borne au dernier type
    setMatrix(p, 1, mtx::outFirst + 2, 0.25f);
    CHECK(matrixOf(p, mtx::outFirst + 2) == Approx(0.25f));
    // Sans effet : emplacement libre, hors plage, rang hors de mtx::ids.
    const Patch before = p;
    setMatrix(p, 2, c21, 0.1f);
    setMatrix(p, -1, c21, 0.1f);
    setMatrix(p, numSlots, c21, 0.1f);
    setMatrix(p, 1, mtx::ids, 0.1f);
    setMatrix(p, 1, -1, 0.1f);
    CHECK(p.matrices.slots[1].state.depth == before.matrices.slots[1].state.depth);
    CHECK_FALSE(p.matrices.slots[2].used);
    CHECK(matrixOf(p, mtx::ids) == 0.0f);
}

TEST_CASE("sauver : un emplacement de matrice touche s'ecrit en cases, les autres gardent leur prereglage", "[patch][matrix]")
{
    const std::string text = R"({ "name": "essai", "params": { "matrix.position": 2.0 },
                                   "matrices": [ { "preset": "PARA" }, { "preset": "STACK" } ] })";
    Patch edited = parsePatch(text);
    setMatrix(edited, 1, cellIndex(3, 0), 0.25f); // OP 4 vers OP 1
    setMatrix(edited, 1, mtx::typeFirst + cellIndex(3, 0), static_cast<float>(CellType::ring));
    setMatrix(edited, 1, mtx::outFirst + 1, 0.5f);
    const std::string out = updatePatchJson(text, edited);
    CHECK(out.find("\"PARA\"") != std::string::npos);  // emplacement A intact
    CHECK(out.find("\"STACK\"") == std::string::npos); // emplacement B recrit
    CHECK(out.find("\"ring\"") != std::string::npos);
    const Patch back = parsePatch(out);
    CHECK(back.matrices.slots[1].state.depth == edited.matrices.slots[1].state.depth);
    CHECK(back.matrices.slots[1].state.out == edited.matrices.slots[1].state.out);
    CHECK(back.matrices.slots[1].state.type[static_cast<std::size_t>(cellIndex(3, 0))] == CellType::ring);
    CHECK(back.matrices.slots[0].state.out == edited.matrices.slots[0].state.out);
    // Rien de touche : le texte des matrices ne bouge pas.
    CHECK(updatePatchJson(text, parsePatch(text)).find("\"STACK\"") != std::string::npos);
}

TEST_CASE("sauver : un patch sans liste de matrices ecrit sa matrice par defaut en emplacement A", "[patch][matrix]")
{
    const std::string text = R"({ "name": "essai", "params": { "op2.ratio": 2.0 } })";
    Patch edited = parsePatch(text);
    setMatrix(edited, 0, cellIndex(1, 0), 0.5f); // OP 2 module OP 1
    setMatrix(edited, 0, mtx::outFirst + 1, 0.0f);
    const Patch back = parsePatch(updatePatchJson(text, edited));
    CHECK(back.matrices.usedCount() == 1);
    CHECK(back.matrices.slots[0].state.depth == edited.matrices.slots[0].state.depth);
    CHECK(back.matrices.slots[0].state.out == edited.matrices.slots[0].state.out);
}

TEST_CASE("le niveau du patch se lit et se sauve a la racine, hors des params")
{
    // ARBITRAGES.md, slice 22.B.
    CHECK(parsePatch(R"({ "name": "p" })").levelDb == 0.0f);
    Patch patch = parsePatch(R"({ "name": "p", "level": -6 })");
    CHECK(patch.levelDb == -6.0f);
    CHECK_THROWS_AS(parsePatch(R"({ "level": 13 })"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({ "level": "fort" })"), PatchError);
    // Non touche : le texte ne change pas ; touche : la cle suit.
    Patch plain = parsePatch(R"({ "name": "p" })");
    CHECK(updatePatchJson(R"({ "name": "p" })", plain).find("level") == std::string::npos);
    plain.levelDb = 4.5f;
    CHECK(parsePatch(updatePatchJson(R"({ "name": "p" })", plain)).levelDb == 4.5f);
    patch.levelDb = 0.0f;
    CHECK(parsePatch(updatePatchJson(R"({ "name": "p", "level": -6 })", patch)).levelDb == 0.0f);
}

TEST_CASE("ancien patch : un second pose dans une case devient un reglage hors case", "[fx]")
{
    // Slice 26.A : jusqu'a la v0.78, COMB2, DIST2... se posaient dans une case.
    const std::string text = R"({
        "params": { "fx1.type": "DIST", "fx1.value": 0.5, "fx2.type": "DIST2", "fx2.value": 0.54,
                    "fx3.type": "COMB2", "fx3.value": 0.3, "fx4.type": "CHOR2", "fx4.value": 0.7,
                    "fx5.type": "GATE2", "fx5.value": 0.1, "fx6.type": "NOISE2", "fx6.value": 0.05,
                    "fx7.type": "FLNG2", "fx7.value": 0.9, "fx8.type": "LFO2", "fx8.value": 0.6875 },
        "routes": [ { "source": "macro1", "dest": "fx4.value", "depth": 0.2 },
                    { "source": "macro2", "dest": "fx2.value", "depth": 0.2 },
                    { "source": "macro3", "dest": "fx1.value", "depth": 0.1 } ]
    })";
    const Patch p = parsePatch(text);
    const auto at = [&p](int id) { return p.params[static_cast<std::size_t>(id)]; };
    CHECK(at(param::ofFx(0, efx::type)) == static_cast<float>(efx::dist));
    CHECK(at(param::ofFx(0, efx::value)) == 0.5f);
    // Les cases des seconds sont liberees : elles portent un effet de la
    // chaine par defaut (slice 30), a 0, jamais DIST une seconde fois.
    for (int c = 1; c < efx::cases; ++c)
    {
        CHECK(at(param::ofFx(c, efx::type)) != static_cast<float>(efx::off));
        CHECK(at(param::ofFx(c, efx::type)) != static_cast<float>(efx::dist));
        CHECK(at(param::ofFx(c, efx::value)) == 0.0f);
    }
    // La loi du moteur d'avant : le cran de la valeur dans la liste.
    CHECK(paramTable()[param::fxDistType].values[static_cast<std::size_t>(at(param::fxDistType))] == "SFOLD"); // 0,54 x 12 = 6,48
    CHECK(at(param::fxCombNote) == 11.0f);                                                                   // 0,3 x 37 = 11,1
    // Slice 26.G : la vitesse de CHOR2 va au bus, chorus.speed.
    REQUIRE(p.bus.has_value());
    CHECK((*p.bus)[bus::chorusSpeed] == Approx(0.1 * std::pow(50.0, 0.7)));                                  // 1,55 Hz
    CHECK(at(param::fxChorRate) == paramTable()[param::fxChorRate].def);
    CHECK(paramTable()[param::fxGateDiv].values[static_cast<std::size_t>(at(param::fxGateDiv))] == "1/4");
    CHECK(paramTable()[param::fxNoiseType].values[static_cast<std::size_t>(at(param::fxNoiseType))] == "WHT");
    CHECK(paramTable()[param::fxFlngRate].values[static_cast<std::size_t>(at(param::fxFlngRate))] == "1/4");
    CHECK(paramTable()[param::fxLfoRate].values[static_cast<std::size_t>(at(param::fxLfoRate))] == "1/4");   // 0,6875 x 8 = 5,5

    // Routes : celle de CHOR2 est retiree (la vitesse du chorus est au
    // bus, slice 26.G), celle de DIST2 (a crans) aussi, celle d'une vraie
    // case reste.
    CHECK(p.routes[0].source == source::macro3);
    CHECK(p.routes[0].dest == param::ofFx(0, efx::value));
    CHECK(p.routes[1].source == source::none);
    CHECK(p.routes[2].source == source::none);

    // Sauver recrit le fichier sous les nouveaux noms, relu a l'identique.
    const std::string saved = updatePatchJson(text, p);
    CHECK(saved.find("DIST2") == std::string::npos);
    CHECK(saved.find("fx2.type") == std::string::npos);
    CHECK(saved.find("\"fx.dist.type\": \"SFOLD\"") != std::string::npos);
    CHECK(parsePatch(saved).params == p.params);
}

TEST_CASE("ancien patch : le reglage ecrit sous son nouveau nom l'emporte, la premiere case d'un second compte", "[fx]")
{
    const Patch named = parsePatch(R"({ "params": { "fx.dist.type": "HARD", "fx1.type": "DIST2", "fx1.value": 0.95 } })");
    CHECK(named.params[param::fxDistType] == static_cast<float>(fx::dist::hard));
    CHECK(named.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] == static_cast<float>(efx::dist)); // case liberee : la chaine par defaut, a 0
    CHECK(named.params[static_cast<std::size_t>(param::ofFx(0, efx::value))] == 0.0f);

    const Patch twice = parsePatch(R"({ "params": { "fx1.type": "COMB2", "fx1.value": 0.0, "fx2.type": "COMB2", "fx2.value": 0.99 } })");
    CHECK(twice.params[param::fxCombNote] == 0.0f); // do 2, la premiere case
    CHECK(twice.params[static_cast<std::size_t>(param::ofFx(1, efx::type))] == static_cast<float>(efx::lofi)); // la chaine par defaut, a 0
    CHECK(twice.params[static_cast<std::size_t>(param::ofFx(1, efx::value))] == 0.0f);

    // Sans valeur ecrite, la case valait 0 : premier cran.
    const Patch bare = parsePatch(R"({ "params": { "fx1.type": "GATE2" } })");
    CHECK(bare.params[param::fxGateDiv] == 0.0f);
    // Un patch qui ne cite rien garde les defauts : les neutres d'avant.
    CHECK(parsePatch("{}").params[param::fxGateDiv] == 1.0f);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "fx.dist.type": "INCONNU" } })"), PatchError);
}

TEST_CASE("sauver ecrit un reglage de page d'effet au plus court", "[patch][fx]")
{
    // Slice 26.B : un reglage de page n'est ecrit que s'il s'ecarte de son
    // defaut ; revenu au defaut, sa ligne quitte le fichier. L'exemple du
    // cadrage : un peigne sur la# 2 ecrit "fx.comb.note": 10, sur fa 2 rien.
    const std::string text = R"({
        "name": "peigne",
        "params": { "fx3.type": "COMB", "fx3.value": 0.6, "fx.comb.note": 10, "fx.dist.type": "DIODE", "fx.filt.res": 0.2 },
        "bus": { "delay.feedback": 0.7, "reverb.time": 5 }
    })";
    Patch edited = parsePatch(text);
    const auto set = [&edited](int id, float v) { edited.params[static_cast<std::size_t>(id)] = v; };
    set(param::fxCombNote, 5.0f);  // retour a fa 2, le defaut
    set(param::fxGateOpen, 0.5f);  // s'ecarte du defaut
    set(param::fxDistType, static_cast<float>(fx::dist::tube)); // un reglage a crans revient au defaut
    (*edited.bus)[bus::delayFeedback] = 0.5f; // le defaut du bus
    (*edited.bus)[bus::drive] = 0.25f;

    const std::string out = updatePatchJson(text, edited);
    CHECK(out.find("fx.comb.note") == std::string::npos);
    CHECK(out.find("fx.dist.type") == std::string::npos);
    CHECK(out.find("fx.filt.res") == std::string::npos); // ecrit a son defaut dans le fichier : retire aussi
    CHECK(out.find("\"fx.gate.open\": 0.5") != std::string::npos);
    CHECK(out.find("\"fx3.value\": 0.6") != std::string::npos); // une case n'est pas un reglage de page
    CHECK(out.find("delay.feedback") == std::string::npos);
    CHECK(out.find("\"reverb.time\": 5") != std::string::npos);
    CHECK(out.find("\"drive\": 0.25") != std::string::npos);
    const Patch back = parsePatch(out);
    CHECK(back.params == edited.params);
    REQUIRE(back.bus.has_value());
    CHECK(*back.bus == *edited.bus);

    // Le bus revenu tout entier a ses defauts : l'objet reste, vide, et le patch regle toujours le bus.
    (*edited.bus)[bus::reverbTime] = defaultBus()[bus::reverbTime];
    (*edited.bus)[bus::drive] = defaultBus()[bus::drive];
    const Patch emptied = parsePatch(updatePatchJson(text, edited));
    REQUIRE(emptied.bus.has_value());
    CHECK(*emptied.bus == defaultBus());
}

// --- Slice 29.C : table de CC ------------------------------------------------

TEST_CASE("table de CC : lue par nom, refusee si mal formee, ecrite quand elle change", "[patch][cc]")
{
    using namespace misstables;
    const Patch plain = parsePatch(R"({"name": "t"})");
    CHECK_FALSE(plain.cc.has_value());
    CHECK(ccTargetOf(plain, 20) == param::ofFilter(0, flt::cutoff));
    CHECK(ccTargetOf(plain, 21) == param::ofFilter(0, flt::res));
    CHECK(ccTargetOf(plain, 22) == ccmap::level);
    CHECK(ccTargetOf(plain, 23) == -1);

    const std::string text = R"({"name": "t", "cc": {"20": "filter1.res", "102": "bus.reverb.time", "31": "level"}})";
    const Patch patch = parsePatch(text);
    REQUIRE(patch.cc.has_value());
    CHECK(ccTargetOf(patch, 20) == param::ofFilter(0, flt::res));
    CHECK(ccTargetOf(patch, 102) == ccmap::busFirst + bus::reverbTime);
    CHECK(ccTargetOf(patch, 31) == ccmap::level);
    CHECK(ccTargetOf(patch, 21) == -1); // la table du patch remplace celle par defaut

    CHECK_THROWS_AS(parsePatch(R"({"cc": {"70": "filter1.res"}})"), PatchError);   // numero d'un bloc fixe
    CHECK_THROWS_AS(parsePatch(R"({"cc": {"20": "nulle.part"}})"), PatchError);    // reglage inconnu
    CHECK_THROWS_AS(parsePatch(R"({"cc": {"20": "filter1.res", "21": "filter1.res"}})"), PatchError); // cite deux fois
    CHECK_THROWS_AS(parsePatch(R"({"cc": ["filter1.res"]})"), PatchError);

    // Assigner : premiere entree libre, plus petit numero libre ; deja assigne : meme numero.
    Patch edited = plain;
    const int drive = findParam("fx.dist.mix");
    REQUIRE(drive >= 0);
    CHECK(assignCc(edited, drive) == 23);
    CHECK(assignCc(edited, drive) == 23);
    CHECK(assignCc(edited, ccmap::busFirst + bus::delayFeedback) == 24);
    CHECK(assignCc(edited, -1) == -1);
    const Patch back = parsePatch(updatePatchJson(R"({"name": "t"})", edited));
    REQUIRE(back.cc.has_value());
    CHECK(*back.cc == *edited.cc);
    CHECK(ccTargetOf(back, 23) == drive);
    // Retirer, puis table pleine au bout de 16 entrees.
    CHECK(releaseCc(edited, drive) == 23);
    CHECK(ccTargetOf(edited, 23) == -1);
    Patch full = plain;
    int placed = 0;
    for (int id = 0; id < 40; ++id)
        placed += assignCc(full, id) >= 0 ? 1 : 0;
    CHECK(placed == ccmap::entries - 3); // 16 entrees, dont les 3 de la table par defaut
    // Sans changement de table, le texte ne gagne pas d'objet "cc".
    CHECK(updatePatchJson(R"({"name": "t"})", plain).find("\"cc\"") == std::string::npos);
}

// --- Slice 30 : chaine d'effets par defaut ------------------------------------

namespace
{
    std::array<int, misstables::efx::cases> casesOf(const misstables::Patch& p)
    {
        std::array<int, misstables::efx::cases> out{};
        for (int c = 0; c < misstables::efx::cases; ++c)
            out[static_cast<std::size_t>(c)] = static_cast<int>(p.params[static_cast<std::size_t>(misstables::param::ofFx(c, misstables::efx::type))]);
        return out;
    }
}

TEST_CASE("chaine par defaut : un patch qui ne cite aucune case la porte, a 0", "[patch][fx][chain]")
{
    using namespace misstables;
    using E = std::array<int, efx::cases>;
    const E chain{efx::dist, efx::lofi, efx::eq, efx::clip, efx::chor, efx::dly, efx::rev, efx::gain}; // slice 31 : inserts, puis envois, puis GAIN
    CHECK(casesOf(defaultPatch()) == chain);
    const Patch plain = parsePatch(R"({"name": "t", "params": {"amp.level": 0.5}})");
    CHECK(casesOf(plain) == chain);
    for (int c = 0; c < efx::cases; ++c)
        CHECK(plain.params[static_cast<std::size_t>(param::ofFx(c, efx::value))] == 0.0f);

    // Une case citee prend l'effet du patch, les autres la chaine.
    const Patch lofi = parsePatch(R"({"params": {"fx1.type": "LOFI", "fx1.value": 0.3}})");
    // LOFI en case 1 : la case 2 de la chaine (LOFI) prend le premier effet de la chaine absent, DIST.
    CHECK(casesOf(lofi) == E{efx::lofi, efx::dist, efx::eq, efx::clip, efx::chor, efx::dly, efx::rev, efx::gain});
    CHECK(lofi.params[static_cast<std::size_t>(param::ofFx(0, efx::value))] == 0.3f);

    // Doublon : REV cite en case 1, la case 7 de la chaine prend DIST.
    const Patch rev = parsePatch(R"({"params": {"fx1.type": "REV", "fx1.value": 0.4}})");
    CHECK(casesOf(rev) == E{efx::rev, efx::lofi, efx::eq, efx::clip, efx::chor, efx::dly, efx::dist, efx::gain});

    // La case 4 (CLIP, deja pris) prend le dernier effet de la chaine encore absent.
    const Patch many = parsePatch(R"({"params": {"fx1.type": "REV", "fx2.type": "DIST", "fx3.type": "CHOR", "fx5.type": "DLY",
                                                 "fx6.type": "LOFI", "fx7.type": "EQ", "fx8.type": "CLIP"}})");
    CHECK(casesOf(many)[3] == efx::gain);

    // Ancien patch : OFF ecrit en toutes lettres vaut « non citee » ; une valeur sans type n'a pas d'effet.
    const Patch old = parsePatch(R"({"params": {"fx1.type": "OFF", "fx1.value": 0.7, "fx2.value": 0.6}})");
    CHECK(casesOf(old) == chain);
    CHECK(old.params[static_cast<std::size_t>(param::ofFx(0, efx::value))] == 0.0f);
    CHECK(old.params[static_cast<std::size_t>(param::ofFx(1, efx::value))] == 0.0f);
}

TEST_CASE("chaine par defaut : seules les cases qui s'en ecartent sont ecrites", "[patch][fx][chain]")
{
    using namespace misstables;
    const std::string text = R"({"name": "t"})";
    const Patch base = parsePatch(text);
    // Rien de touche : aucune cle fx.
    CHECK(updatePatchJson(text, base).find("fx") == std::string::npos);

    // Une case de la chaine qui joue ecrit son type avec sa valeur.
    Patch edited = base;
    edited.params[static_cast<std::size_t>(param::ofFx(2, efx::value))] = 0.4f; // EQ, case 3
    const std::string saved = updatePatchJson(text, edited);
    CHECK(saved.find("\"fx3.type\": \"EQ\"") != std::string::npos);
    CHECK(saved.find("\"fx3.value\"") != std::string::npos);
    CHECK(saved.find("fx1.") == std::string::npos);
    CHECK(parsePatch(saved).params == edited.params);

    // Revenue a 0 sur l'effet de la chaine : la case quitte le fichier.
    Patch back = edited;
    back.params[static_cast<std::size_t>(param::ofFx(5, efx::value))] = 0.0f;
    CHECK(updatePatchJson(saved, back).find("fx6") == std::string::npos);

    // Un autre effet pose a 0 : son type est ecrit, le texte relu rend les 8 cases.
    Patch swapped = base;
    swapped.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::flng);
    const std::string other = updatePatchJson(text, swapped);
    CHECK(other.find("\"fx1.type\": \"FLNG\"") != std::string::npos);
    CHECK(parsePatch(other).params == swapped.params);

    // Deux cases echangees a 0 : la regle des doublons ne les rendrait pas, les 8 types sont ecrits.
    Patch crossed = base;
    crossed.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::rev);
    crossed.params[static_cast<std::size_t>(param::ofFx(3, efx::type))] = static_cast<float>(efx::chor);
    crossed.params[static_cast<std::size_t>(param::ofFx(1, efx::type))] = static_cast<float>(efx::dist);
    CHECK(parsePatch(updatePatchJson(text, crossed)).params == crossed.params);
}

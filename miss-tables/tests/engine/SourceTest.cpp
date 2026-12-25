#include "engine/Synth.h"

#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

namespace
{
    // La source Plaits seule : les operateurs ne sortent pas.
    Patch sourceOnly(src::Model model)
    {
        Patch p = defaultPatch();
        p.matrices.slots[0].state.out = {0.0f, 0.0f, 0.0f, 0.0f};
        p.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(model);
        return p;
    }
}

TEST_CASE("source OFF : le son ne change pas")
{
    Synth plain;
    Synth off;
    Patch p = defaultPatch();
    p.params[static_cast<std::size_t>(param::srcLevel)] = 1.0f; // sans effet tant que le modele est OFF
    off.loadPatch(p);
    plain.noteOn(57, 1.0f);
    off.noteOn(57, 1.0f);
    CHECK(testing::run(plain, 50) == testing::run(off, 50));
}

TEST_CASE("chaque modele de la source sonne, reste fini, a tous les surechantillonnages")
{
    for (const int os : {1, 2, 4})
        for (int m = src::kick; m < src::modelCount; ++m)
        {
            Synth synth(os);
            synth.loadPatch(sourceOnly(static_cast<src::Model>(m)));
            synth.noteOn(48, 1.0f);
            const auto x = testing::run(synth, 150);
            INFO("modele " << m << ", x" << os);
            CHECK(testing::rms(x) > 0.001f);
            for (const float s : x)
                REQUIRE(std::isfinite(s));
        }
}

TEST_CASE("source.level a 0 se tait, et le niveau suit la valeur")
{
    const auto level = [](float value) {
        Synth synth;
        Patch p = sourceOnly(src::swarm);
        p.params[static_cast<std::size_t>(param::srcLevel)] = value;
        synth.loadPatch(p);
        synth.noteOn(48, 1.0f);
        return testing::rms(testing::run(synth, 300), 4800);
    };
    CHECK(level(0.0f) == 0.0f);
    CHECK(level(0.4f) == Approx(0.5f * level(0.8f)).epsilon(0.2)); // essaim tire au hasard : deux rendus different
}

TEST_CASE("la source suit la note, et passe par le filtre 1")
{
    // NOISE : bruit filtre accorde sur la note ; une octave plus haut, plus d'aigu.
    const auto bright = [](int note, float cutoff) {
        Synth synth;
        Patch p = sourceOnly(src::swarm);
        if (cutoff > 0.0f)
        {
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = cutoff;
        }
        synth.loadPatch(p);
        synth.noteOn(note, 1.0f);
        const auto x = testing::run(synth, 300);
        double d = 0.0;
        for (std::size_t i = 4801; i < x.size(); ++i)
            d += std::abs(static_cast<double>(x[i] - x[i - 1]));
        return static_cast<float>(d) / testing::rms(x, 4800); // pente moyenne : mesure de l'aigu
    };
    CHECK(bright(72, 0.0f) > 1.3f * bright(48, 0.0f));
    CHECK(bright(48, 200.0f) < 0.5f * bright(48, 0.0f));
}

TEST_CASE("une percussion de la source frappe a chaque note")
{
    Synth synth;
    synth.loadPatch(sourceOnly(src::kick));
    synth.noteOn(36, 1.0f);
    const float first = testing::rms(testing::run(synth, 40));
    testing::run(synth, 1500); // 2 s : la frappe est eteinte
    const float quiet = testing::rms(testing::run(synth, 40));
    synth.noteOff(36);
    testing::run(synth, 200);
    synth.noteOn(36, 1.0f);
    const float second = testing::rms(testing::run(synth, 40));
    CHECK(first > 0.01f);
    CHECK(quiet < 0.1f * first);
    CHECK(second == Approx(first).epsilon(0.2));
}

TEST_CASE("FM6 : chaque note frappe, les trois banques different")
{
    const auto strike = [](src::Model model, float patch) {
        Synth synth;
        Patch p = sourceOnly(model);
        p.params[static_cast<std::size_t>(param::srcHarmonics)] = patch;
        synth.loadPatch(p);
        synth.noteOn(48, 1.0f);
        auto x = testing::run(synth, 60);
        synth.noteOff(48);
        testing::run(synth, 200);
        synth.noteOn(48, 1.0f);
        const auto y = testing::run(synth, 60);
        x.insert(x.end(), y.begin(), y.end());
        return x;
    };
    const auto a = strike(src::fm6a, 0.0f);
    const std::vector<float> first(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(a.size() / 2));
    const std::vector<float> second(a.begin() + static_cast<std::ptrdiff_t>(a.size() / 2), a.end());
    CHECK(testing::rms(first) > 0.01f);
    CHECK(testing::rms(second) == Approx(testing::rms(first)).epsilon(0.3));
    CHECK(a != strike(src::fm6b, 0.0f));
    CHECK(a != strike(src::fm6c, 0.0f));
    CHECK(a != strike(src::fm6a, 1.0f)); // source.harmonics choisit le patch
}

TEST_CASE("CHIPTUNE tient son accord sans frappe, STRING s'eteint seule")
{
    const auto tail = [](src::Model model) {
        Synth synth;
        Patch p = sourceOnly(model);
        p.params[static_cast<std::size_t>(param::srcMorph)] = 0.2f;
        synth.loadPatch(p);
        synth.noteOn(60, 1.0f);
        const float head = testing::rms(testing::run(synth, 40));
        testing::run(synth, 3000); // 4 s
        return testing::rms(testing::run(synth, 40)) / head;
    };
    CHECK(tail(src::chiptune) > 0.5f);
    CHECK(tail(src::pluckedString) < 0.1f);
}

TEST_CASE("table des sources : source.model en tire ses valeurs, dans l'ordre de l'enumeration")
{
    const auto& table = sourceTable();
    REQUIRE(static_cast<int>(table.size()) == src::modelCount - 1);
    const ParamInfo& model = paramTable()[static_cast<std::size_t>(param::srcModel)];
    CHECK(model.max == static_cast<float>(table.size()));
    REQUIRE(model.values.size() == table.size() + 1);
    CHECK(model.values[0] == "OFF");
    const char* names[]{"KICK", "SNARE", "HAT", "GRAIN", "SWARM", "SPEECH", "NOISE", "PARTICLE",
                         "CHORD", "ADDITIVE", "STRING", "MODAL", "FM6 A", "FM6 B", "FM6 C", "CHIPTUNE", "STRING MACHINE"};
    for (int m = src::kick; m < src::modelCount; ++m)
    {
        CHECK(table[static_cast<std::size_t>(m - 1)].info.name == names[m - 1]);
        CHECK(model.values[static_cast<std::size_t>(m)] == names[m - 1]);
    }
}

TEST_CASE("libelles de la source : un par reglage du modele en service, rien ailleurs")
{
    CHECK(blockLabel(param::srcHarmonics, src::kick) == "ATTACK");
    CHECK(blockLabel(param::srcMorph, src::kick) == "DECAY");
    CHECK(blockLabel(param::srcTimbre, src::swarm) == "DENSITY");
    CHECK(blockLabel(param::srcAux, src::particle) == "RAW");
    for (int m = src::kick; m < src::modelCount; ++m)
        for (int id = param::srcHarmonics; id <= param::srcAux; ++id)
        {
            // FM6 : les deux sorties sont les memes, source.aux ne sert pas.
            const bool unused = id == param::srcAux && m >= src::fm6a && m <= src::fm6c;
            CHECK(blockLabel(id, m).empty() == unused);
        }
    CHECK(blockLabel(param::srcHarmonics, src::chord) == "CHORD");
    CHECK(blockLabel(param::srcMorph, src::pluckedString) == "DECAY");
    CHECK(blockLabel(param::srcHarmonics, src::fm6b) == "PATCH");
    CHECK(blockLabel(param::srcAux, src::chiptune) == "BASS");
    CHECK(blockLabel(param::srcHarmonics, src::off).empty());
    CHECK(blockLabel(param::srcHarmonics, src::modelCount).empty());
    CHECK(blockLabel(param::srcPitch, src::kick).empty()); // commun a tous les modeles
    CHECK(blockLabel(param::ampLevel, src::kick).empty());
}

TEST_CASE("source : le modele choisi en jeu (setParam) s'entend, note tenue ou note suivante")
{
    for (int m = src::kick; m < src::modelCount; ++m)
    {
        Synth plain;
        Synth edited;
        plain.noteOn(57, 1.0f);
        edited.noteOn(57, 1.0f);
        testing::run(plain, 20);
        testing::run(edited, 20);
        edited.setParam(param::srcModel, static_cast<float>(m));
        INFO("modele " << m);
        CHECK(testing::run(plain, 60) != testing::run(edited, 60));
        plain.noteOff(57);
        edited.noteOff(57);
        testing::run(plain, 200);
        testing::run(edited, 200);
        plain.noteOn(50, 1.0f);
        edited.noteOn(50, 1.0f);
        CHECK(testing::run(plain, 60) != testing::run(edited, 60));
    }
}

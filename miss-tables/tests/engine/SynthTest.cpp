#include "engine/Synth.h"

#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

TEST_CASE("sans note, le synthe se tait")
{
    Synth synth;
    CHECK(synth.activeVoices() == 0);
    CHECK(testing::rms(testing::run(synth, 20)) == 0.0f);
}

TEST_CASE("une note sonne a sa hauteur, a tous les facteurs de surechantillonnage")
{
    float reference = 0.0f;
    for (const int os : {1, 2, 4})
    {
        Synth synth(os);
        CHECK(synth.oversampling() == os);
        synth.loadPatch(testing::singleSine());
        synth.noteOn(69, 1.0f);
        const auto x = testing::run(synth, 150);
        const float level = testing::tone(x, 440.0, sampleRate, 1920);
        CHECK(level > 0.1f);
        CHECK(testing::tone(x, 880.0, sampleRate, 1920) < 0.005f);
        if (os == 1)
            reference = level;
        else
            CHECK(level == Approx(reference).epsilon(0.02));
    }
    CHECK(Synth(3).oversampling() == 1);
}

TEST_CASE("relacher une note libere sa voix")
{
    Synth synth;
    synth.noteOn(60, 0.8f);
    synth.noteOn(64, 0.8f);
    testing::run(synth, 10);
    CHECK(synth.activeVoices() == 2);
    synth.noteOff(60);
    testing::run(synth, 200);
    CHECK(synth.activeVoices() == 1);
    synth.allNotesOff();
    testing::run(synth, 200);
    CHECK(synth.activeVoices() == 0);
}

TEST_CASE("reservoir plein : la voix relachee la plus ancienne cede d'abord")
{
    Synth synth;
    Patch p = defaultPatch();
    p.params[static_cast<std::size_t>(param::ampRelease)] = 5.0f; // une relachee reste active
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(40 + n, 0.8f);
    testing::run(synth, 20);
    synth.noteOff(45); // relachee, mais pas la plus ancienne des voix
    testing::run(synth, 4);
    CHECK(synth.activeVoices() == numVoices);

    synth.noteOn(80, 0.8f); // prend la voix de la 45, pas celle de la 40
    const auto x = testing::run(synth, 300);
    const auto hz = [](int note) { return 440.0 * std::pow(2.0, (note - 69) / 12.0); };
    CHECK(synth.activeVoices() == numVoices);
    // une note tenue sort a 0,45 ; les notes voisines debordent un peu sur la 45
    CHECK(testing::tone(x, hz(40), sampleRate, 1920) > 0.3f);
    CHECK(testing::tone(x, hz(80), sampleRate, 1920) > 0.3f);
    CHECK(testing::tone(x, hz(45), sampleRate, 1920) < 0.15f);
}

TEST_CASE("reservoir plein de voix tenues : la plus ancienne cede")
{
    Synth synth;
    synth.loadPatch(testing::singleSine());
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(48 + n, 0.8f);
    synth.noteOn(100, 0.8f); // vole la voix de la note 48
    testing::run(synth, 4);
    CHECK(synth.activeVoices() == numVoices);
    // la note 48 ne tient plus de voix : la relacher ne libere rien
    synth.noteOff(48);
    testing::run(synth, 200);
    CHECK(synth.activeVoices() == numVoices);
    synth.noteOff(100);
    testing::run(synth, 200);
    CHECK(synth.activeVoices() == numVoices - 1);
}

TEST_CASE("un parametre est borne a sa plage")
{
    Synth synth;
    synth.setParam(param::matrixPosition, 99.0f);
    CHECK(synth.param(param::matrixPosition) == 8.0f);
    synth.setParam(param::ampLevel, -1.0f);
    CHECK(synth.param(param::ampLevel) == 0.0f);
    synth.setParam(-1, 1.0f);
    synth.setParam(param::count, 1.0f);
    CHECK(synth.param(param::count) == 0.0f);
}

TEST_CASE("glisser la position change le timbre sans clic")
{
    Synth synth;
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(1, op::ratio))] = 2.0f;
    p.matrices.slots[1].used = true;
    matrixPreset("STACK", p.matrices.slots[1].state);
    synth.loadPatch(p);
    synth.noteOn(57, 1.0f);
    const auto before = testing::run(synth, 150);
    synth.setParam(param::matrixPosition, 2.0f);
    const auto jump = testing::run(synth, 1);
    const auto after = testing::run(synth, 150);

    CHECK(testing::tone(before, 660.0, sampleRate, 1920) < 0.005f);
    CHECK(testing::tone(after, 660.0, sampleRate, 1920) > 0.01f);
    // Sans clic : dans le bloc du glissement, aucun ecart entre deux echantillons
    // ne depasse ceux du timbre d'arrivee en regime etabli.
    const auto steepest = [](const std::vector<float>& x, float previous) {
        float worst = 0.0f;
        for (const float v : x)
        {
            worst = std::max(worst, std::abs(v - previous));
            previous = v;
        }
        return worst;
    };
    CHECK(steepest(jump, before.back()) <= 1.5f * steepest(after, jump.back()));
}

TEST_CASE("16 voix a plein niveau restent finies")
{
    Synth synth(2);
    Patch p = defaultPatch();
    matrixPreset("STACK FB", p.matrices.slots[0].state);
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(36 + n, 1.0f);
    for (const float s : testing::run(synth, 400))
        REQUIRE(std::isfinite(s));
}

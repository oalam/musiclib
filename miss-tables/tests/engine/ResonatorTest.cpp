#include "engine/Synth.h"

#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

namespace
{
    // Une impulsion courte (scie, 20 ms) dans le resonateur seul.
    Patch struck(float damping = 0.6f)
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(findFactoryTable("saw"));
        p.params[static_cast<std::size_t>(param::ampDecay)] = 0.02f;
        p.params[static_cast<std::size_t>(param::ampSustain)] = 0.0f;
        p.params[static_cast<std::size_t>(param::resoType)] = static_cast<float>(reso::modal);
        p.params[static_cast<std::size_t>(param::resoDamping)] = damping;
        p.params[static_cast<std::size_t>(param::resoMix)] = 1.0f;
        return p;
    }
}

TEST_CASE("resonateur OFF : le son ne change pas, rien ne sonne apres la note")
{
    Synth plain;
    plain.loadPatch(testing::singleSine());
    Synth off;
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::resoMix)] = 1.0f; // sans effet tant que le type est OFF
    off.loadPatch(p);
    plain.noteOn(57, 1.0f);
    off.noteOn(57, 1.0f);
    CHECK(testing::run(plain, 50) == testing::run(off, 50));
    CHECK(off.ringingVoices() == 0);
}

TEST_CASE("le resonateur sonne a la hauteur de la note, apres la fin de la voix")
{
    Synth synth;
    synth.loadPatch(struck());
    synth.noteOn(57, 1.0f); // la 220 Hz
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 120); // 0,2 s en tout : l'impulsion et le relachement sont finis
    CHECK(synth.activeVoices() == 0);
    CHECK(synth.ringingVoices() == 1);
    const auto tail = testing::run(synth, 150);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 0.005f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 5.0f * testing::tone(tail, 233.1, sampleRate)); // pas le demi-ton voisin
    for (const float s : tail)
        REQUIRE(std::isfinite(s));
}

TEST_CASE("resonator.damping regle la duree, et la queue finit par s'arreter")
{
    const auto after = [](float damping) {
        Synth synth;
        synth.loadPatch(struck(damping));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 300); // 0,4 s
        return testing::rms(testing::run(synth, 75));
    };
    CHECK(after(0.8f) > 3.0f * after(0.2f));

    Synth synth;
    synth.loadPatch(struck(0.1f));
    synth.noteOn(57, 1.0f);
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 3000); // 4 s
    CHECK(synth.ringingVoices() == 0);
    CHECK(testing::rms(testing::run(synth, 10)) == 0.0f);
}

TEST_CASE("resonator.pitch decale la resonance, resonator.mix a 0 rend le son direct")
{
    Synth shifted;
    Patch p = struck();
    p.params[static_cast<std::size_t>(param::resoPitch)] = 12.0f;
    shifted.loadPatch(p);
    shifted.noteOn(57, 1.0f);
    testing::run(shifted, 150);
    const auto tail = testing::run(shifted, 150);
    CHECK(testing::tone(tail, 440.0, sampleRate) > 5.0f * testing::tone(tail, 220.0, sampleRate));

    Synth dry;
    Patch q = testing::singleSine();
    q.params[static_cast<std::size_t>(param::resoType)] = static_cast<float>(reso::modal);
    q.params[static_cast<std::size_t>(param::resoMix)] = 0.0f;
    dry.loadPatch(q);
    Synth plain;
    plain.loadPatch(testing::singleSine());
    dry.noteOn(57, 1.0f);
    plain.noteOn(57, 1.0f);
    const auto a = testing::run(dry, 50);
    const auto b = testing::run(plain, 50);
    for (std::size_t i = 0; i < a.size(); ++i)
        REQUIRE(a[i] == Approx(b[i]).margin(1.0e-6));
}

TEST_CASE("16 voix dans le resonateur, avec filtre, restent finies")
{
    Synth synth(2);
    Patch p = struck(0.9f);
    p.params[static_cast<std::size_t>(param::ampSustain)] = 1.0f;
    p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
    p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = 2000.0f;
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(36 + 3 * n, 1.0f);
    for (const float s : testing::run(synth, 400))
        REQUIRE(std::isfinite(s));
    CHECK(synth.ringingVoices() == numVoices);
}

TEST_CASE("table des resonateurs : resonator.type en tire ses valeurs, libelles par type")
{
    const auto& table = resonatorTable();
    REQUIRE(static_cast<int>(table.size()) == reso::typeCount - 1);
    const ParamInfo& type = paramTable()[static_cast<std::size_t>(param::resoType)];
    CHECK(type.max == static_cast<float>(table.size()));
    REQUIRE(type.values.size() == table.size() + 1);
    CHECK(type.values[0] == "OFF");
    CHECK(type.values[reso::modal] == "MODAL");
    CHECK(table[reso::modal - 1].info.name == "MODAL");
    CHECK(blockLabel(param::resoStructure, reso::modal) == "STRUCT");
    CHECK(blockLabel(param::resoPosition, reso::modal) == "POSITION");
    CHECK(blockLabel(param::resoStructure, reso::off).empty());
    CHECK(blockLabel(param::resoMix, reso::modal).empty()); // commun a tous les types
}

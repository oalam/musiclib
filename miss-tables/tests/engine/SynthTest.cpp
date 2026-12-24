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
    // 16 voix au niveau par defaut passent le plein niveau : le limiteur de
    // sortie (slice 7.B) les baisserait. Au dixieme, il reste a 1.
    p.params[static_cast<std::size_t>(param::ampLevel)] *= 0.1f;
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
    // une note tenue sort a 0,045 ; les notes voisines debordent un peu sur la 45
    CHECK(testing::tone(x, hz(40), sampleRate, 1920) > 0.03f);
    CHECK(testing::tone(x, hz(80), sampleRate, 1920) > 0.03f);
    CHECK(testing::tone(x, hz(45), sampleRate, 1920) < 0.015f);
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

namespace
{
    Patch monoPatch(voice::Mode mode, float glide = 0.0f)
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::voiceMode)] = static_cast<float>(mode);
        p.params[static_cast<std::size_t>(param::voiceGlide)] = glide;
        return p;
    }

    double hertz(int note) { return 440.0 * std::pow(2.0, (note - 69) / 12.0); }
}

TEST_CASE("MONO : une seule voix, la derniere note enfoncee l'emporte")
{
    Synth synth;
    synth.loadPatch(monoPatch(voice::mono));
    synth.noteOn(57, 1.0f);
    synth.noteOn(69, 1.0f);
    const auto x = testing::run(synth, 150);
    CHECK(synth.activeVoices() == 1);
    CHECK(testing::tone(x, hertz(69), sampleRate, 1920) > 0.1f);
    CHECK(testing::tone(x, hertz(57), sampleRate, 1920) < 0.005f);
}

TEST_CASE("MONO : relacher la derniere note rend la main a la precedente encore tenue")
{
    Synth synth;
    synth.loadPatch(monoPatch(voice::mono));
    synth.noteOn(57, 1.0f);
    synth.noteOn(69, 1.0f);
    testing::run(synth, 20);
    synth.noteOff(69);
    const auto back = testing::run(synth, 150);
    CHECK(testing::tone(back, hertz(57), sampleRate, 1920) > 0.1f);
    CHECK(testing::tone(back, hertz(69), sampleRate, 1920) < 0.005f);

    // Relacher une note qui n'est plus entendue ne change rien ; la derniere
    // relachee libere la voix.
    synth.noteOn(69, 1.0f);
    synth.noteOff(57);
    testing::run(synth, 20);
    CHECK(synth.activeVoices() == 1);
    synth.noteOff(69);
    testing::run(synth, 200);
    CHECK(synth.activeVoices() == 0);
}

TEST_CASE("LEGATO : une note liee ne relance pas l'enveloppe, une note detachee si")
{
    // Attaque lente : une enveloppe relancee repart de zero et s'entend.
    const auto level = [](voice::Mode mode, bool tied) {
        Synth synth;
        Patch p = monoPatch(mode);
        p.params[static_cast<std::size_t>(param::ampAttack)] = 0.5f;
        synth.loadPatch(p);
        synth.noteOn(57, 1.0f);
        testing::run(synth, 600); // 0,8 s : attaque finie
        if (!tied)
        {
            synth.noteOff(57);
            testing::run(synth, 2);
        }
        synth.noteOn(69, 1.0f);
        return testing::rms(testing::run(synth, 30)); // 40 ms
    };
    const float tied = level(voice::legato, true);
    CHECK(tied > 0.08f); // sinus a 0,2 de crete, au centre : 0,2 x 0,707 x 0,707 = 0,1
    CHECK(level(voice::legato, false) < 0.2f * tied);
    CHECK(level(voice::mono, true) < 0.2f * tied);
}

TEST_CASE("LEGATO : la note liee glisse vers sa hauteur en voice.glide secondes")
{
    Synth synth;
    synth.loadPatch(monoPatch(voice::legato, 0.2f));
    synth.noteOn(57, 1.0f);
    testing::run(synth, 100);
    synth.noteOn(69, 1.0f);
    // Au debut du glissement la hauteur est entre les deux notes.
    const auto early = testing::run(synth, 15); // 20 ms
    CHECK(testing::tone(early, hertz(69), sampleRate) < 0.05f);
    testing::run(synth, 300); // 0,4 s : le double du temps regle
    const auto late = testing::run(synth, 150);
    CHECK(testing::tone(late, hertz(69), sampleRate) > 0.1f);
    CHECK(testing::tone(late, hertz(57), sampleRate) < 0.005f);

    // Sans glissement regle, la note liee est a sa hauteur des le bloc suivant.
    Synth direct;
    direct.loadPatch(monoPatch(voice::legato));
    direct.noteOn(57, 1.0f);
    testing::run(direct, 100);
    direct.noteOn(69, 1.0f);
    CHECK(testing::tone(testing::run(direct, 150), hertz(69), sampleRate) > 0.1f);
}

TEST_CASE("POLY : voice.glide et la pile de notes restent sans effet")
{
    Synth synth;
    Patch p = monoPatch(voice::poly, 0.5f);
    synth.loadPatch(p);
    synth.noteOn(57, 1.0f);
    synth.noteOn(69, 1.0f);
    const auto x = testing::run(synth, 150);
    CHECK(synth.activeVoices() == 2);
    CHECK(testing::tone(x, hertz(57), sampleRate, 1920) > 0.1f);
    CHECK(testing::tone(x, hertz(69), sampleRate, 1920) > 0.1f);
}

TEST_CASE("accent : une note au-dessus du seuil sonne plus fort, de accent::gainDb a amount = 1")
{
    const auto level = [](float velocity, float amount) {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::accentAmount)] = amount;
        synth.loadPatch(p);
        synth.noteOn(69, velocity);
        return testing::tone(testing::run(synth, 150), 440.0, sampleRate, 1920) / velocity;
    };
    const float plain = level(1.0f, 0.0f);
    CHECK(level(1.0f, 1.0f) == Approx(plain * std::pow(10.0f, accent::gainDb / 20.0f)).epsilon(0.02));
    CHECK(level(1.0f, 0.5f) == Approx(plain * std::pow(10.0f, accent::gainDb / 40.0f)).epsilon(0.02));
    CHECK(level(0.7f, 1.0f) == Approx(plain).epsilon(0.02));          // sous le seuil de 100 / 127 = 0,787
}

TEST_CASE("accent : le filtre s'ouvre plus, et sa chute est plus courte")
{
    // Scie dans un passe-bas ferme, sans enveloppe de filtre reglee : seul
    // l'accent l'ouvre. L'energie au-dessus du fondamental le montre.
    const auto bright = [](float amount, int fromBlock) {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(findFactoryTable("saw"));
        p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
        p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = 200.0f;
        p.params[static_cast<std::size_t>(param::ofEnv(0, env::decay))] = 0.4f;
        p.params[static_cast<std::size_t>(param::accentAmount)] = amount;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f); // la 110 Hz
        testing::run(synth, fromBlock);
        const auto x = testing::run(synth, 15);
        return testing::tone(x, 440.0, sampleRate) / testing::tone(x, 110.0, sampleRate);
    };
    CHECK(bright(1.0f, 2) > 2.0f * bright(0.0f, 2)); // a la note : plus ouvert
    // 0,2 s plus tard la chute raccourcie (0,4 s x 0,25 = 0,1 s) est finie.
    CHECK(bright(1.0f, 150) == Approx(bright(0.0f, 150)).epsilon(0.1));
}

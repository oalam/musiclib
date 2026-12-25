#include "engine/Synth.h"

#include "Helpers.h"

#include <algorithm>
#include <cmath>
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
    // Tenue basse apres une chute courte : une enveloppe relancee remonte a
    // fond et s'entend. Elle remonte de la ou elle est, pas de zero (pas de
    // clic sur une voix qui sonne encore).
    const auto level = [](voice::Mode mode, bool tied) {
        Synth synth;
        Patch p = monoPatch(mode);
        p.params[static_cast<std::size_t>(param::ampAttack)] = 0.005f;
        p.params[static_cast<std::size_t>(param::ampDecay)] = 0.1f;
        p.params[static_cast<std::size_t>(param::ampSustain)] = 0.2f;
        synth.loadPatch(p);
        synth.noteOn(57, 1.0f);
        testing::run(synth, 600); // 0,8 s : chute finie, niveau de tenue
        if (!tied)
        {
            synth.noteOff(57);
            testing::run(synth, 2);
        }
        synth.noteOn(69, 1.0f);
        return testing::rms(testing::run(synth, 30)); // 40 ms
    };
    const float tied = level(voice::legato, true);
    CHECK(tied > 0.015f); // sinus a 0,2 de crete x tenue 0,2, au centre : 0,02
    CHECK(tied < 0.03f);
    CHECK(level(voice::legato, false) > 2.0f * tied);
    CHECK(level(voice::mono, true) > 2.0f * tied);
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

// ---- Etat joue (slice 8.D) ----------------------------------------------

namespace
{
    Live liveOf(const Synth& synth)
    {
        Live out;
        synth.live(out);
        return out;
    }
}

TEST_CASE("etat joue : sans voix, rien ne sonne et les reglages suivis rendent le patch", "[live]")
{
    Synth synth;
    Patch p = testing::singleSine();
    p.params[param::ofFilter(0, flt::cutoff)] = 1234.0f;
    synth.loadPatch(p);
    synth.watch(0, param::ofFilter(0, flt::cutoff));
    synth.watch(3, param::count + 2); // hors table (reglage du bus) : pas de valeur
    synth.watch(8, param::ampLevel);  // case inconnue : sans effet

    const Live now = liveOf(synth);
    REQUIRE(!now.sounding);
    REQUIRE(now.ids[0] == param::ofFilter(0, flt::cutoff));
    REQUIRE(now.values[0] == 1234.0f);
    REQUIRE(now.ids[1] == -1);
    REQUIRE(now.ids[3] == param::count + 2);
    REQUIRE(now.values[3] == 0.0f);
    for (const auto& e : now.envs)
        REQUIRE(e.stage == Live::idle);
}

TEST_CASE("etat joue : l'enveloppe de l'ampli passe par ses etapes", "[live]")
{
    Synth synth;
    Patch p = testing::singleSine();
    p.params[param::ampAttack] = 0.05f; // 2 400 echantillons : 37,5 blocs
    p.params[param::ampDecay] = 0.05f;
    p.params[param::ampSustain] = 0.5f;
    p.params[param::ampRelease] = 0.05f;
    synth.loadPatch(p);

    synth.noteOn(60, 1.0f);
    testing::run(synth, 10);
    Live now = liveOf(synth);
    REQUIRE(now.sounding);
    REQUIRE(now.envs[Live::ampEnv].stage == Live::attack);
    REQUIRE(now.envs[Live::ampEnv].level > 0.2f);
    REQUIRE(now.envs[Live::ampEnv].level < 0.35f);
    REQUIRE(now.envs[Live::opEnvFirst].stage != Live::idle); // l'enveloppe de niveau de l'operateur 1 aussi

    testing::run(synth, 200); // chute finie : la tenue
    now = liveOf(synth);
    REQUIRE(now.envs[Live::ampEnv].stage == Live::decay);
    REQUIRE(std::abs(now.envs[Live::ampEnv].level - 0.5f) < 0.01f);

    synth.noteOff(60);
    testing::run(synth, 5);
    now = liveOf(synth);
    REQUIRE(now.sounding);
    REQUIRE(now.envs[Live::ampEnv].stage == Live::release);
    REQUIRE(now.envs[Live::ampEnv].level < 0.5f);

    testing::run(synth, 200);
    REQUIRE(!liveOf(synth).sounding);
}

TEST_CASE("etat joue : la phase du LFO avance et le reglage qu'il module bouge", "[live]")
{
    Synth synth;
    Patch p = testing::singleSine();
    const int cutoff = param::ofFilter(0, flt::cutoff);
    p.params[static_cast<std::size_t>(cutoff)] = 1000.0f;
    p.routes[0] = {source::lfo1, cutoff};
    p.params[param::ofRoute(0)] = 0.2f;
    synth.loadPatch(p);
    synth.watch(1, cutoff);

    synth.noteOn(60, 1.0f);
    float low = 1.0e9f, high = 0.0f;
    float phaseBefore = -1.0f;
    bool moved = false;
    for (int b = 0; b < 750; ++b) // 1 s
    {
        testing::run(synth, 1);
        const Live now = liveOf(synth);
        REQUIRE(now.lfoPhase[0] >= 0.0f);
        REQUIRE(now.lfoPhase[0] < 1.0f);
        moved = moved || (phaseBefore >= 0.0f && now.lfoPhase[0] != phaseBefore);
        phaseBefore = now.lfoPhase[0];
        low = std::min(low, now.values[1]);
        high = std::max(high, now.values[1]);
    }
    REQUIRE(moved);
    REQUIRE(low < 1000.0f);  // la valeur jouee passe des deux cotes de celle du patch
    REQUIRE(high > 1000.0f);
    REQUIRE(synth.param(cutoff) == 1000.0f); // le patch, lui, ne bouge pas
}

TEST_CASE("etat joue : celui de la derniere voix declenchee parmi celles qui sonnent", "[live]")
{
    Synth synth;
    Patch p = testing::singleSine();
    const int cutoff = param::ofFilter(0, flt::cutoff);
    p.params[static_cast<std::size_t>(cutoff)] = 1000.0f;
    p.routes[0] = {source::key, cutoff}; // suivi de clavier : la valeur dit quelle voix est lue
    p.params[param::ofRoute(0)] = 0.5f;
    p.params[param::ampRelease] = 0.01f;
    synth.loadPatch(p);
    synth.watch(0, cutoff);

    synth.noteOn(36, 1.0f); // deux octaves sous le do 4 : la coupure descend
    testing::run(synth, 4);
    const float first = liveOf(synth).values[0];
    REQUIRE(first < 1000.0f);

    synth.noteOn(84, 1.0f); // deux octaves au-dessus : elle monte
    testing::run(synth, 4);
    REQUIRE(liveOf(synth).values[0] > 1000.0f);

    synth.noteOff(84); // la derniere s'eteint : l'etat revient a la note encore tenue
    testing::run(synth, 100);
    const Live now = liveOf(synth);
    REQUIRE(now.sounding);
    REQUIRE(now.values[0] == first);
}

TEST_CASE("MONO : une note jouee sur une voix qui sonne encore ne fait pas de clic")
{
    // Sinus seul, tenu ; la seconde note arrive sans silence. Le plus grand
    // saut entre deux echantillons autour de la reprise reste de l'ordre de
    // celui du sinus lui-meme (avant : enveloppe et phase remises a zero).
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::voiceMode)] = static_cast<float>(voice::mono);
    p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
    p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = 2000.0f;
    Synth synth;
    synth.loadPatch(p);
    synth.noteOn(45, 1.0f);
    const auto before = testing::run(synth, 40);
    float steady = 0.0f;
    for (std::size_t i = before.size() / 2 + 1; i < before.size(); ++i)
        steady = std::max(steady, std::abs(before[i] - before[i - 1]));
    synth.noteOn(52, 1.0f);
    const auto after = testing::run(synth, 4);
    float jump = std::abs(after[0] - before.back());
    for (std::size_t i = 1; i < after.size(); ++i)
        jump = std::max(jump, std::abs(after[i] - after[i - 1]));
    REQUIRE(steady > 0.0f);
    CHECK(jump < 3.0f * steady); // la quinte au-dessus : pente 1,5 fois plus raide, pas davantage
    CHECK(synth.activeVoices() == 1);
}

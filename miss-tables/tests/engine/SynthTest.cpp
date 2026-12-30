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

// Slice 9 : deux parties, un patch chacune, reservoir de voix partage.

namespace
{
    double hzOf(int note) { return 440.0 * std::pow(2.0, (note - 69) / 12.0); }

    // Sinus seul, assez bas pour que le limiteur de sortie reste a 1 avec 16 voix.
    Patch quietSine()
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ampLevel)] *= 0.1f;
        return p;
    }
}

TEST_CASE("deux parties : la partie 2 est eteinte tant qu'elle n'a pas de patch", "[parts]")
{
    Synth synth;
    CHECK(synth.partOn(0));
    CHECK_FALSE(synth.partOn(1));
    synth.noteOn(1, 60, 0.8f);
    CHECK(synth.activeVoices() == 0);
    CHECK(testing::rms(testing::run(synth, 20)) == 0.0f);

    synth.loadPatch(1, testing::singleSine());
    CHECK(synth.partOn(1));
    synth.noteOn(1, 60, 0.8f);
    CHECK(synth.activeVoices(1) == 1);
    CHECK(synth.activeVoices(0) == 0);
    synth.noteOn(7, 60, 0.8f); // rang de partie inconnu : sans effet
    CHECK(synth.activeVoices() == 1);
}

TEST_CASE("deux parties : chaque note sonne dans le patch de sa partie", "[parts]")
{
    Synth synth;
    synth.loadPatch(0, testing::singleSine());
    Patch high = testing::singleSine();
    high.params[static_cast<std::size_t>(param::voicePitch)] = 12.0f; // une octave au-dessus
    synth.loadPatch(1, high);

    synth.noteOn(0, 57, 0.8f); // la 220 Hz
    synth.noteOn(1, 64, 0.8f); // mi 329,6 Hz, joue a 659,3 Hz par le patch de la partie 2
    const auto x = testing::run(synth, 300);
    CHECK(testing::tone(x, hzOf(57), sampleRate, 1920) > 0.05f);
    CHECK(testing::tone(x, hzOf(76), sampleRate, 1920) > 0.05f);
    CHECK(testing::tone(x, hzOf(64), sampleRate, 1920) < 0.005f);
    CHECK(testing::tone(x, hzOf(69), sampleRate, 1920) < 0.005f);

    // Relacher une note d'une partie ne touche pas la meme note de l'autre.
    synth.noteOn(1, 57, 0.8f);
    synth.noteOff(0, 57);
    testing::run(synth, 300);
    CHECK(synth.activeVoices(0) == 0);
    CHECK(synth.activeVoices(1) == 2);
}

TEST_CASE("deux parties : chacune garde un plancher de 4 voix", "[parts]")
{
    Synth synth;
    synth.loadPatch(0, quietSine());
    synth.loadPatch(1, quietSine());
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(0, 36 + n, 0.8f);
    testing::run(synth, 4);
    CHECK(synth.activeVoices(0) == numVoices);

    // La partie 2 prend 12 voix a la partie 1, puis se vole elle-meme.
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(1, 60 + n, 0.8f);
    testing::run(synth, 4);
    CHECK(synth.activeVoices(0) == partFloor);
    CHECK(synth.activeVoices(1) == numVoices - partFloor);
    CHECK(synth.activeVoices() == numVoices);

    // Et dans l'autre sens.
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(0, 36 + n, 0.8f);
    testing::run(synth, 4);
    CHECK(synth.activeVoices(1) == partFloor);
    CHECK(synth.activeVoices(0) == numVoices - partFloor);
}

TEST_CASE("deux parties : 12 notes tenues de chaque cote, aucune partie sous 4 voix", "[parts]")
{
    Synth synth;
    synth.loadPatch(0, quietSine());
    synth.loadPatch(1, quietSine());
    for (int n = 0; n < 12; ++n)
    {
        synth.noteOn(0, 36 + n, 0.8f);
        synth.noteOn(1, 60 + n, 0.8f);
        testing::run(synth, 2);
        CHECK(synth.activeVoices(0) >= std::min(n + 1, partFloor));
        CHECK(synth.activeVoices(1) >= std::min(n + 1, partFloor));
    }
    CHECK(synth.activeVoices() == numVoices);
}

TEST_CASE("deux parties : changer le patch d'une partie ne coupe pas l'autre", "[parts]")
{
    Synth synth;
    synth.loadPatch(0, testing::singleSine());
    synth.loadPatch(1, testing::singleSine());
    synth.noteOn(0, 57, 0.8f);
    synth.noteOn(1, 76, 0.8f);
    testing::run(synth, 50);

    synth.loadPatch(1, testing::singleSine());
    CHECK(synth.activeVoices(1) == 0);
    CHECK(synth.activeVoices(0) == 1);
    const auto x = testing::run(synth, 200);
    CHECK(testing::tone(x, hzOf(57), sampleRate, 1920) > 0.05f);
    CHECK(testing::tone(x, hzOf(76), sampleRate, 1920) < 0.005f);

    synth.noteOn(1, 76, 0.8f);
    synth.loadPatch(0, testing::singleSine());
    CHECK(synth.activeVoices(0) == 0);
    CHECK(synth.activeVoices(1) == 1);
}

TEST_CASE("deux parties : eteindre la partie 2 coupe ses notes, pas celles de la partie 1", "[parts]")
{
    Synth synth;
    synth.loadPatch(1, testing::singleSine());
    synth.noteOn(0, 57, 0.8f);
    synth.noteOn(1, 76, 0.8f);
    testing::run(synth, 20);
    synth.clearPart(1);
    CHECK_FALSE(synth.partOn(1));
    CHECK(synth.activeVoices(1) == 0);
    CHECK(synth.activeVoices(0) == 1);
    synth.clearPart(0); // la partie 1 ne s'eteint pas
    CHECK(synth.partOn(0));
    CHECK(synth.activeVoices(0) == 1);
}

TEST_CASE("deux parties : un reglage ne touche que le patch de sa partie", "[parts]")
{
    Synth synth;
    synth.loadPatch(1, defaultPatch());
    const float before = synth.param(0, param::ampLevel);
    synth.setParam(1, param::ampLevel, 0.25f);
    CHECK(synth.param(1, param::ampLevel) == 0.25f);
    CHECK(synth.param(0, param::ampLevel) == before);
    CHECK(synth.param(param::ampLevel) == before); // sans rang : la partie 1
}

TEST_CASE("deux parties : niveau et panoramique d'une partie", "[parts]")
{
    const auto level = [](float partLevel, float pan, bool right) {
        Synth synth;
        synth.loadPatch(0, quietSine());
        synth.setLevel(0, partLevel);
        synth.setPan(0, pan);
        synth.noteOn(0, 69, 0.8f);
        std::vector<float> out;
        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        for (int b = 0; b < 150; ++b)
        {
            synth.process(l.data(), r.data(), blockSize);
            out.insert(out.end(), right ? r.begin() : l.begin(), right ? r.end() : l.end());
        }
        return testing::tone(out, 440.0, sampleRate, 1920);
    };
    const float full = level(1.0f, 0.0f, false);
    CHECK(full > 0.005f);
    CHECK(level(0.5f, 0.0f, false) == Approx(0.5f * full).epsilon(0.01));
    CHECK(level(1.0f, 1.0f, false) < 0.0001f);                               // tout a droite : rien a gauche
    CHECK(level(1.0f, 1.0f, true) == Approx(level(1.0f, 0.0f, true)).epsilon(0.01)); // et la droite intacte
    CHECK(level(1.0f, -0.5f, true) == Approx(0.5f * level(1.0f, 0.0f, true)).epsilon(0.01));
}

TEST_CASE("deux parties : une partie en MONO ne prend qu'une voix et laisse l'autre jouer", "[parts]")
{
    Synth synth;
    synth.loadPatch(0, testing::singleSine());
    Patch mono = testing::singleSine();
    mono.params[static_cast<std::size_t>(param::voiceMode)] = static_cast<float>(voice::mono);
    synth.loadPatch(1, mono);

    synth.noteOn(0, 48, 0.8f);
    synth.noteOn(0, 52, 0.8f);
    synth.noteOn(1, 72, 0.8f);
    synth.noteOn(1, 76, 0.8f);
    synth.noteOn(1, 79, 0.8f);
    testing::run(synth, 20);
    CHECK(synth.activeVoices(0) == 2);
    CHECK(synth.activeVoices(1) == 1);

    synth.noteOff(1, 79); // rend la main a la 76
    const auto x = testing::run(synth, 200);
    CHECK(synth.activeVoices(1) == 1);
    CHECK(testing::tone(x, hzOf(76), sampleRate, 1920) > 0.03f);
    CHECK(testing::tone(x, hzOf(48), sampleRate, 1920) > 0.03f);
}

TEST_CASE("deux parties : le bus suit le seul patch qui en porte un, la partie 1 en cas de conflit", "[parts][bus]")
{
    // Slice 28.A.
    Synth synth;
    const auto& info = busTable()[0];
    const float def = info.def;
    const float a = def == info.max ? info.min : info.max;
    const float b = 0.5f * (def + a);
    Patch plain = defaultPatch();
    Patch first = defaultPatch();
    first.bus = defaultBus();
    (*first.bus)[0] = a;
    Patch second = defaultPatch();
    second.bus = defaultBus();
    (*second.bus)[0] = b;

    synth.loadPatch(0, plain);
    CHECK(synth.busOwner() == -1);
    synth.loadPatch(1, second); // seul porteur : la partie 2
    CHECK(synth.busOwner() == 1);
    CHECK(synth.bus(0) == b);
    synth.loadPatch(0, first); // conflit : la partie 1
    CHECK(synth.busOwner() == 0);
    CHECK(synth.bus(0) == a);
    synth.loadPatch(0, plain); // la partie 2 redevient seule porteuse
    CHECK(synth.bus(0) == b);
    synth.loadPatch(1, plain); // plus aucun porteur : les defauts
    CHECK(synth.busOwner() == -1);
    CHECK(synth.bus(0) == def);
}

TEST_CASE("deux parties : un objet bus aux defauts compte pour sans bus, une partie eteinte aussi", "[parts][bus]")
{
    Synth synth;
    const auto& info = busTable()[0];
    const float other = info.def == info.max ? info.min : info.max;
    Patch neutral = defaultPatch();
    neutral.bus = defaultBus();
    Patch second = defaultPatch();
    second.bus = defaultBus();
    (*second.bus)[0] = other;

    synth.loadPatch(0, neutral);
    synth.loadPatch(1, second);
    CHECK(synth.busOwner() == 1);
    CHECK(synth.bus(0) == other);
    synth.clearPart(1);
    CHECK(synth.busOwner() == -1);
    CHECK(synth.bus(0) == info.def);
}

TEST_CASE("deux parties : une retouche du bus va au patch qui fait foi et y reste", "[parts][bus]")
{
    Synth synth;
    const auto& info = busTable()[0];
    const float a = info.def == info.max ? info.min : info.max;
    const float edited = 0.5f * (info.def + a);
    Patch plain = defaultPatch();
    Patch second = defaultPatch();
    second.bus = defaultBus();
    (*second.bus)[0] = a;

    synth.loadPatch(0, plain);
    synth.loadPatch(1, second);
    synth.setBus(0, edited, 0); // partie 1 visee, mais la partie 2 fait foi
    CHECK(synth.busOwner() == 1);
    synth.loadPatch(0, plain); // recharger la partie 1 ne perd pas la retouche
    CHECK(synth.bus(0) == edited);

    // Sans porteur : la partie visee le devient.
    Synth bare;
    bare.loadPatch(0, plain);
    bare.loadPatch(1, plain);
    bare.setBus(0, a, 1);
    CHECK(bare.busOwner() == 1);
    bare.loadPatch(0, plain);
    CHECK(bare.bus(0) == a);
}

TEST_CASE("deux parties : l'etat joue est celui de la partie regardee", "[parts][live]")
{
    Synth synth;
    synth.loadPatch(1, defaultPatch());
    synth.watch(0, param::ampLevel);
    synth.setParam(1, param::ampLevel, 0.25f);
    synth.noteOn(0, 60, 0.8f);
    testing::run(synth, 4);

    Live first;
    synth.live(first, 0);
    CHECK(first.sounding);
    Live second;
    synth.live(second, 1);
    CHECK_FALSE(second.sounding);
    CHECK(second.values[0] == 0.25f);
}

TEST_CASE("un pas regle en jeu sonne comme le meme pas lu du patch", "[steps]")
{
    // LFO 1 a pas vers voice.pitch, profondeur 0,5 : le pas en demi-tons.
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::shape))] = static_cast<float>(lfo::step);
    p.routes[0] = {source::lfo1, param::voicePitch};
    p.params[static_cast<std::size_t>(param::ofRoute(0))] = 0.5f;
    p.steps[0].count = 1;

    Patch octave = p;
    octave.steps[0].values[0] = 12.0f / lfo::stepSpan;
    Synth read;
    read.loadPatch(octave);
    read.noteOn(69, 1.0f);

    Synth edited;
    edited.loadPatch(p);
    edited.setStep(lfo::stepId(0, 0), 12.0f);
    edited.noteOn(69, 1.0f);

    const auto a = testing::run(read, 150);
    const auto b = testing::run(edited, 150);
    CHECK(a == b);
    CHECK(testing::tone(b, 880.0, sampleRate, 1920) > 0.1f);

    // En cours de note : le pas change sans relancer la voix. Partie 2 : sans effet sur la 1.
    edited.setStep(1, lfo::stepId(0, 0), 0.0f);
    edited.setStep(lfo::stepId(0, 0), 0.0f);
    const auto c = testing::run(edited, 150);
    CHECK(testing::tone(c, 440.0, sampleRate, 1920) > 0.1f);
    CHECK(testing::tone(c, 880.0, sampleRate, 1920) < 0.01f);
}

TEST_CASE("le niveau du patch monte la sortie de la partie de ses dB")
{
    // ARBITRAGES.md, slice 22.B : +6 dB, la crete double (sous le limiteur).
    const auto peakAt = [](float db)
    {
        Patch patch = defaultPatch();
        patch.levelDb = db;
        Synth synth;
        synth.loadPatch(patch);
        synth.noteOn(57, 0.5f);
        float peak = 0.0f;
        for (int block = 0; block < 100; ++block)
        {
            std::array<float, 64> l{}, r{};
            synth.process(l.data(), r.data(), 64);
            for (const float v : l)
                peak = std::max(peak, std::abs(v));
        }
        return peak;
    };
    const float flat = peakAt(0.0f);
    REQUIRE(flat > 0.0f);
    REQUIRE(flat < 0.4f);
    CHECK(peakAt(6.0f) == Catch::Approx(flat * std::pow(10.0f, 6.0f / 20.0f)).epsilon(0.01));
    CHECK(peakAt(-12.0f) == Catch::Approx(flat * std::pow(10.0f, -12.0f / 20.0f)).epsilon(0.01));
}

// ---- Slice 31.C : plafond de sortie -------------------------------------

namespace
{
    // 16 voix a plein niveau, rendues avec ou sans plafond ; rend le canal gauche.
    std::vector<float> loud(bool ceiling, float db = bus::ceilingDb)
    {
        Synth synth;
        synth.setOutputCeiling(ceiling);
        synth.loadPatch(testing::singleSine());
        synth.setBus(bus::ceiling, db);
        for (int n = 0; n < numVoices; ++n)
            synth.noteOn(40 + n, 1.0f);
        return testing::run(synth, 400);
    }
}

TEST_CASE("plafond de sortie : ferme par defaut, la sortie est celle du limiteur", "[ceiling]")
{
    Synth plain;
    CHECK_FALSE(plain.outputCeiling());
    CHECK(defaultBus()[bus::ceiling] == -6.0f);
    const auto& info = busTable()[bus::ceiling];
    CHECK(info.min == -12.0f);
    CHECK(info.max == 0.0f);
    // Le reglage du bus ne change rien tant que le plafond est ferme (rendu hors ligne).
    CHECK(loud(false, -12.0f) == loud(false, 0.0f));
}

TEST_CASE("plafond de sortie : ouvert, la crete vraie reste sous bus.ceiling", "[ceiling]")
{
    const auto free = loud(false);
    const auto capped = loud(true);
    const auto late = static_cast<std::size_t>(4800);
    CHECK(fx::Ceiling::truePeak(free.data() + late, static_cast<int>(free.size() - late)) > 0.55f); // sans plafond : au-dessus de -6 dBFS
    CHECK(fx::Ceiling::truePeak(capped.data(), static_cast<int>(capped.size())) < 0.5012f * 1.03f); // -6 dBFS
    CHECK(fx::Ceiling::truePeak(capped.data() + late, static_cast<int>(capped.size() - late)) > 0.2f);
    const auto lower = loud(true, -12.0f);
    CHECK(fx::Ceiling::truePeak(lower.data(), static_cast<int>(lower.size())) < 0.2512f * 1.03f);
}

TEST_CASE("plafond de sortie : sous le plafond, le son n'est que retarde", "[ceiling]")
{
    const auto quiet = [](bool ceiling)
    {
        Synth synth;
        synth.setOutputCeiling(ceiling);
        synth.loadPatch(testing::singleSine());
        synth.noteOn(57, 0.8f);
        return testing::run(synth, 100);
    };
    const auto direct = quiet(false);
    const auto delayed = quiet(true);
    const auto late = static_cast<std::size_t>(fx::Ceiling::latency());
    for (std::size_t n = late; n < delayed.size(); ++n)
        REQUIRE(delayed[n] == direct[n - late]);
}

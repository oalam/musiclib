#include "engine/Voice.h"

#include "Helpers.h"
#include "engine/Patch.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

using Catch::Approx;
using namespace misstables;

namespace
{
    std::vector<float> render(Voice& v, const MatrixState& from, const MatrixState& to, int n)
    {
        std::vector<float> l(static_cast<std::size_t>(n), 0.0f);
        std::vector<float> r(static_cast<std::size_t>(n), 0.0f);
        v.render(l.data(), r.data(), n, from, to);
        return l;
    }
}

TEST_CASE("une voix joue sa note puis se libere")
{
    const Patch p = testing::singleSine();
    const MatrixState m = p.matrices.at(1.0f);
    Voice v;
    CHECK_FALSE(v.active());
    v.start(69, 1.0f, p, sampleRate, 1);
    CHECK(v.held());
    const auto x = render(v, m, m, 9600);
    CHECK(testing::tone(x, 440.0, sampleRate, 960) > 0.3f);
    CHECK(testing::tone(x, 880.0, sampleRate, 960) < 0.01f);

    v.release();
    CHECK(v.active());
    CHECK_FALSE(v.held());
    render(v, m, m, 9600);
    CHECK_FALSE(v.active());
}

TEST_CASE("une case de phase ajoute des harmoniques au porteur")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(1, op::ratio))] = 2.0f;
    const MatrixState plain = p.matrices.at(1.0f);
    MatrixState modulated = plain;
    modulated.depth[static_cast<std::size_t>(cellIndex(1, 0))] = 0.5f; // 2 > 1

    Voice a;
    a.start(57, 1.0f, p, sampleRate, 1);
    const auto clean = render(a, plain, plain, 9600);
    Voice b;
    b.start(57, 1.0f, p, sampleRate, 1);
    const auto fm = render(b, modulated, modulated, 9600);

    CHECK(testing::tone(clean, 660.0, sampleRate, 960) < 0.01f);
    CHECK(testing::tone(fm, 660.0, sampleRate, 960) > 0.02f); // bande laterale 220 + 2 * 220
}

TEST_CASE("le glissement de la matrice est continu dans le bloc")
{
    Patch p = testing::singleSine();
    const MatrixState plain = p.matrices.at(1.0f);
    MatrixState modulated = plain;
    modulated.depth[static_cast<std::size_t>(cellIndex(1, 0))] = 1.0f;

    Voice a;
    a.start(57, 1.0f, p, sampleRate, 1);
    render(a, plain, plain, 4800);
    const auto ramp = render(a, plain, modulated, 64);
    for (std::size_t i = 1; i < ramp.size(); ++i)
        REQUIRE(std::abs(ramp[i] - ramp[i - 1]) < 0.2f); // pas de saut
}

TEST_CASE("cycles et reinjection restent bornes")
{
    Patch p = defaultPatch();
    MatrixState m;
    m.depth.fill(1.0f); // toutes les cases a fond, diagonale comprise
    m.out = {1.0f, 1.0f, 1.0f, 1.0f};
    Voice v;
    v.start(40, 1.0f, p, sampleRate, 1);
    const auto x = render(v, m, m, 48000);
    for (const float s : x)
    {
        REQUIRE(std::isfinite(s));
        REQUIRE(std::abs(s) <= 4.0f);
    }
}

namespace
{
    // OP 1 (note 57, 220 Hz) seul entendu, OP 2 au rapport donne ; une case
    // « source > cible » du type et de la profondeur donnes.
    std::vector<float> withCell(float ratio2, int source, int target, CellType type, float depth, int n = 9600)
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(1, op::ratio))] = ratio2;
        MatrixState m = p.matrices.at(1.0f);
        m.depth[static_cast<std::size_t>(cellIndex(source, target))] = depth;
        m.type[static_cast<std::size_t>(cellIndex(source, target))] = type;
        Voice v;
        v.start(57, 1.0f, p, sampleRate, 1);
        return render(v, m, m, n);
    }
}

TEST_CASE("une case anneau a fond remplace la cible par cible x source")
{
    // 220 x 660 : composantes a 440 et 880, plus rien a 220.
    const auto x = withCell(3.0f, 1, 0, CellType::ring, 1.0f);
    CHECK(testing::tone(x, 220.0, sampleRate, 960) < 0.01f);
    CHECK(testing::tone(x, 440.0, sampleRate, 960) > 0.1f);
    CHECK(testing::tone(x, 880.0, sampleRate, 960) > 0.1f);
}

TEST_CASE("une case anneau a mi-course garde la moitie du direct")
{
    const auto full = withCell(3.0f, 1, 0, CellType::phase, 0.0f);
    const auto half = withCell(3.0f, 1, 0, CellType::ring, 0.5f);
    const float direct = testing::tone(full, 220.0, sampleRate, 960);
    CHECK(testing::tone(half, 220.0, sampleRate, 960) == Approx(0.5f * direct).epsilon(0.02));
    CHECK(testing::tone(half, 440.0, sampleRate, 960) > 0.05f);
}

TEST_CASE("l'anneau sur la diagonale donne l'octave, sans tension continue")
{
    const auto x = withCell(1.0f, 0, 0, CellType::ring, 1.0f, 48000);
    CHECK(testing::tone(x, 220.0, sampleRate, 24000) < 0.01f);
    CHECK(testing::tone(x, 440.0, sampleRate, 24000) > 0.1f);
    double mean = 0.0;
    for (std::size_t i = 24000; i < x.size(); ++i)
        mean += static_cast<double>(x[i]);
    CHECK(std::abs(mean / 24000.0) < 0.005);
}

TEST_CASE("un sync a fond cale la cible sur le cycle de la source")
{
    // Cible a 330 Hz, source a 220 Hz : le son devient periodique a 220 Hz.
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::ratio))] = 1.5f;
    const MatrixState plain = p.matrices.at(1.0f);
    MatrixState synced = plain;
    synced.depth[static_cast<std::size_t>(cellIndex(1, 0))] = 1.0f;
    synced.type[static_cast<std::size_t>(cellIndex(1, 0))] = CellType::sync;
    MatrixState partial = synced;
    partial.depth[static_cast<std::size_t>(cellIndex(1, 0))] = 0.5f;

    Voice a;
    a.start(57, 1.0f, p, sampleRate, 1);
    const auto free = render(a, plain, plain, 48000);
    Voice b;
    b.start(57, 1.0f, p, sampleRate, 1);
    const auto hard = render(b, synced, synced, 48000);
    Voice c;
    c.start(57, 1.0f, p, sampleRate, 1);
    const auto soft = render(c, partial, partial, 48000);

    CHECK(testing::tone(free, 330.0, sampleRate, 4800) > 0.3f);
    CHECK(testing::tone(free, 220.0, sampleRate, 4800) < 0.01f);
    CHECK(testing::tone(hard, 220.0, sampleRate, 4800) > 0.1f);
    CHECK(testing::tone(hard, 330.0, sampleRate, 4800) < 0.02f);
    // Dose par la profondeur : a mi-course, ni le son libre ni le hard sync.
    CHECK(soft != free);
    CHECK(soft != hard);
    for (const float s : soft)
        REQUIRE(std::isfinite(s));
}

TEST_CASE("le sync d'un operateur sur lui-meme est sans effet")
{
    CHECK(withCell(1.0f, 0, 0, CellType::sync, 1.0f, 960) == withCell(1.0f, 0, 0, CellType::phase, 0.0f, 960));
}

TEST_CASE("la phase a la note : RESET rejoue la meme attaque, FREE continue")
{
    Patch p = testing::singleSine();
    const MatrixState m = p.matrices.at(1.0f);
    const auto twice = [&](float mode) {
        p.params[static_cast<std::size_t>(param::ofOp(0, op::phase))] = mode;
        Voice v;
        v.start(57, 1.0f, p, sampleRate, 1);
        const auto first = render(v, m, m, 1000); // 1000 echantillons : pas un nombre entier de cycles
        v.kill();
        v.start(57, 1.0f, p, sampleRate, 2);
        return std::pair{first, render(v, m, m, 1000)};
    };
    const auto reset = twice(phaseReset);
    CHECK(reset.first == reset.second);
    const auto free = twice(phaseFree);
    CHECK(free.first != free.second);
}

namespace
{
    // Une note tenue sur une table a balayer ; la position glisse de from a to.
    std::vector<float> sweepTable(const char* table, float morph, float from, float to)
    {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(findFactoryTable(table));
        p.params[static_cast<std::size_t>(param::ofOp(0, op::morph))] = morph;
        p.params[static_cast<std::size_t>(param::ofOp(0, op::position))] = from;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f);
        std::vector<float> out;
        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        constexpr int blocks = 300;
        for (int b = 0; b < blocks; ++b)
        {
            synth.setParam(param::ofOp(0, op::position), from + (to - from) * static_cast<float>(b) / blocks);
            synth.process(l.data(), r.data(), blockSize);
            out.insert(out.end(), l.begin(), l.end());
        }
        return out;
    }

    float distance(const std::vector<float>& a, const std::vector<float>& b)
    {
        std::vector<float> d(a.size());
        for (std::size_t i = 0; i < a.size(); ++i)
            d[i] = a[i] - b[i];
        return testing::rms(d, 4800) / testing::rms(a, 4800);
    }
}

TEST_CASE("morphing spectral : une table aux phases constantes sonne comme en melange")
{
    // harmo garde la phase de chaque harmonique d'un cycle a l'autre : les
    // deux fondus donnent le meme son, au glissement par bloc pres.
    CHECK(distance(sweepTable("harmo", 0.0f, 0.1f, 0.9f), sweepTable("harmo", 1.0f, 0.1f, 0.9f)) < 0.05f);
    CHECK(distance(sweepTable("harmo", 0.0f, 0.4f, 0.4f), sweepTable("harmo", 1.0f, 0.4f, 0.4f)) < 0.01f);
}

TEST_CASE("morphing spectral : une table aux phases mobiles sonne autrement qu'en melange")
{
    const float between = (20.5f / 63.0f);
    CHECK(distance(sweepTable("pwm", 0.0f, between, between), sweepTable("pwm", 1.0f, between, between)) > 0.02f);
    const float onCycle = (20.0f / 63.0f); // sur un cycle : meme son
    CHECK(distance(sweepTable("pwm", 0.0f, onCycle, onCycle), sweepTable("pwm", 1.0f, onCycle, onCycle)) < 0.01f);
}

TEST_CASE("morphing spectral : un balayage ne laisse pas de marche d'un bloc a l'autre")
{
    // Saut d'un echantillon au suivant : pas plus grand balaye que tenu, a
    // peu pres (une marche a chaque bloc le doublerait au moins).
    const auto jump = [](const std::vector<float>& x) {
        float j = 0.0f;
        for (std::size_t i = 4801; i < x.size(); ++i)
            j = std::max(j, std::abs(x[i] - x[i - 1]));
        return j;
    };
    const float held = std::max(jump(sweepTable("fold", 1.0f, 0.2f, 0.2f)), jump(sweepTable("fold", 1.0f, 0.6f, 0.6f)));
    CHECK(jump(sweepTable("fold", 1.0f, 0.2f, 0.6f)) < 1.5f * held);
}

TEST_CASE("le cycle calcule garde la bande du x1 quel que soit le surechantillonnage")
{
    // Slice 27.D : un niveau de plus par doublement de la cadence, borne au
    // dernier niveau.
    for (int mip = 0; mip < Wavetable::levels; ++mip)
    {
        CHECK(Voice::morphLevel(mip, sampleRate) == mip);
        CHECK(Voice::morphLevel(mip, 2.0 * sampleRate) == std::min(mip + 1, Wavetable::levels - 1));
        CHECK(Voice::morphLevel(mip, 4.0 * sampleRate) == std::min(mip + 2, Wavetable::levels - 1));
    }
    // Meme nombre d'harmoniques qu'en x1 pour la meme note : le niveau lu a
    // 110 Hz en x4, monte de deux, est celui du x1.
    CHECK(Voice::morphLevel(Wavetable::levelFor(110.0, 4.0 * sampleRate), 4.0 * sampleRate) == Wavetable::levelFor(110.0, sampleRate));
    CHECK(Voice::morphLevel(Wavetable::levelFor(110.0, 2.0 * sampleRate), 2.0 * sampleRate) == Wavetable::levelFor(110.0, sampleRate));
}

TEST_CASE("le compte des cycles calcules : rien de plus a position tenue, un par bloc en balayage")
{
    // Slice 27.A : Synth::morphCount sert au banc. Un seul operateur sur une
    // table a plusieurs cycles, en morphing spectral.
    const auto counted = [](float from, float to) {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(findFactoryTable("fold"));
        p.params[static_cast<std::size_t>(param::ofOp(0, op::morph))] = 1.0f;
        p.params[static_cast<std::size_t>(param::ofOp(0, op::position))] = from;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f);
        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        constexpr int warm = 20;
        constexpr int blocks = 100;
        std::uint64_t before = 0;
        for (int b = 0; b < warm + blocks; ++b)
        {
            if (b == warm)
                before = synth.morphCount();
            synth.setParam(param::ofOp(0, op::position), from + (to - from) * static_cast<float>(b) / (warm + blocks));
            synth.process(l.data(), r.data(), blockSize);
        }
        return std::pair<std::uint64_t, std::uint64_t>{before, synth.morphCount() - before};
    };
    const auto held = counted(0.3f, 0.3f);
    CHECK(held.first >= 1); // le premier cycle est calcule a l'attaque
    CHECK(held.second == 0);
    const auto swept = counted(0.2f, 0.6f);
    CHECK(swept.second == 100);
}

TEST_CASE("la position parcourt la liste de formes d'un operateur")
{
    // Liste sinus, carre sur OP 1, la 110 Hz : l'harmonique 3 (330 Hz) entre
    // avec la position. La liste l'emporte sur op1.table.
    const auto third = [](float position, float morph) {
        Synth synth;
        Patch p = parsePatch(R"({ "params": { "op1.table": "saw" },
                                  "wavelists": { "op1": [ { "table": "sine" }, { "table": "square" } ] },
                                  "matrices": [ { "out": [1, 0, 0, 0] } ] })");
        p.params[static_cast<std::size_t>(param::ofOp(0, op::position))] = position;
        p.params[static_cast<std::size_t>(param::ofOp(0, op::morph))] = morph;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f);
        const auto out = testing::run(synth, 200);
        return testing::tone(out, 330.0, sampleRate, 4800) / testing::tone(out, 110.0, sampleRate, 4800);
    };
    for (const float morph : {0.0f, 1.0f})
    {
        CHECK(third(0.0f, morph) < 0.01f);
        CHECK(third(1.0f, morph) == Approx(1.0f / 3.0f).epsilon(0.05)); // carre : 1 / 3
        CHECK(third(0.5f, morph) > 0.1f);
        CHECK(third(0.5f, morph) < 0.25f);
    }
}

TEST_CASE("un traitement spectral s'entend sur une table d'un cycle et se module sans marche")
{
    // Scie, la 110 Hz, FORMANT + 1 octave : l'harmonique 2 (220 Hz) prend la
    // place du fondamental de la scie, le fondamental s'eteint.
    const auto render = [](float from, float to) {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(findFactoryTable("saw"));
        p.params[static_cast<std::size_t>(param::ofOp(0, op::proc1Type))] = static_cast<float>(proc::formant);
        p.params[static_cast<std::size_t>(param::ofOp(0, op::proc1Amount))] = from;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f);
        std::vector<float> out;
        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        for (int b = 0; b < 300; ++b)
        {
            synth.setParam(param::ofOp(0, op::proc1Amount), from + (to - from) * static_cast<float>(b) / 300.0f);
            synth.process(l.data(), r.data(), blockSize);
            out.insert(out.end(), l.begin(), l.end());
        }
        return out;
    };
    const auto plain = render(0.0f, 0.0f);
    const auto shifted = render(1.0f, 1.0f);
    CHECK(testing::tone(shifted, 220.0, sampleRate, 4800) > 0.5f * testing::tone(plain, 110.0, sampleRate, 4800));
    // energie gardee, moins le rattrapage de FORMANT vers le haut
    CHECK(testing::rms(shifted, 4800)
          == Approx(testing::rms(plain, 4800) * std::pow(10.0f, -proc::formantTrimDb / 20.0f)).epsilon(0.1));
    CHECK(testing::tone(shifted, 110.0, sampleRate, 4800) < 0.02f * testing::tone(plain, 110.0, sampleRate, 4800));

    const auto jump = [](const std::vector<float>& x) {
        float j = 0.0f;
        for (std::size_t i = 4801; i < x.size(); ++i)
            j = std::max(j, std::abs(x[i] - x[i - 1]));
        return j;
    };
    CHECK(jump(render(0.0f, 1.0f)) < 1.5f * std::max(jump(plain), jump(shifted)));
}

TEST_CASE("un traitement par echantillon s'entend, se module sans clic et laisse la note juste")
{
    const auto render = [](int type, float from, float to) {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::proc1Type))] = static_cast<float>(type);
        p.params[static_cast<std::size_t>(param::ofOp(0, op::proc1Amount))] = from;
        Voice v;
        v.start(45, 1.0f, p, sampleRate, 1); // la 110 Hz
        std::vector<float> l(9600 + 64 + 9600, 0.0f);
        std::vector<float> r(l.size(), 0.0f);
        const Controls controls;
        for (std::size_t at = 0; at < l.size(); at += 64)
        {
            if (at == 9600)
                p.params[static_cast<std::size_t>(param::ofOp(0, op::proc1Amount))] = to;
            v.process(l.data() + at, r.data() + at, 64, p, controls);
        }
        return l;
    };
    const auto part = [](const std::vector<float>& x, std::size_t from, std::size_t n) {
        return std::vector<float>(x.begin() + static_cast<std::ptrdiff_t>(from), x.begin() + static_cast<std::ptrdiff_t>(from + n));
    };
    const auto steepest = [](const std::vector<float>& x) {
        float worst = 0.0f;
        for (std::size_t i = 1; i < x.size(); ++i)
            worst = std::max(worst, std::abs(x[i] - x[i - 1]));
        return worst;
    };
    const auto plain = render(proc::off, 0.0f, 0.0f);
    for (const int type : {proc::fold, proc::pd, proc::reso, proc::drive})
    {
        const auto x = render(type, 0.0f, 0.5f);
        const auto before = part(x, 4800, 4800);
        const auto after = part(x, 9664 + 2400, 7200);
        // Avant : le sinus nu. Apres : des harmoniques en plus (les pairs
        // pour PD et RESO, les impairs pour FOLD et DRIVE).
        CHECK(testing::tone(before, 220.0, sampleRate) + testing::tone(before, 330.0, sampleRate) < 0.005f);
        CHECK(testing::tone(after, 220.0, sampleRate) + testing::tone(after, 330.0, sampleRate) > 0.02f);
        // Le bloc du changement ne saute pas plus que le son d'arrivee.
        CHECK(steepest(part(x, 9599, 66)) <= 1.5f * steepest(after));
        for (const float s : x)
            REQUIRE(std::isfinite(s));
    }
    CHECK(testing::tone(plain, 110.0, sampleRate, 4800) > 0.3f);
}

// --- Slice 24.D : retard et reprise de l'enveloppe 1, pied / largeur en POST --

namespace
{
    float env1Level(const Voice& v)
    {
        Live live;
        v.live(live);
        return live.envs[0].level;
    }

    void advance(Voice& v, const Patch& p, int blocks)
    {
        std::vector<float> l(static_cast<std::size_t>(blockSize)), r(l.size());
        for (int b = 0; b < blocks; ++b)
            v.process(l.data(), r.data(), blockSize, p, Controls{});
    }
}

TEST_CASE("env1.delay : l'enveloppe 1 attend avant son attaque, les autres non")
{
    Patch p = testing::singleSine();
    const auto at = [](int id) { return static_cast<std::size_t>(id); };
    p.params[at(param::env1Delay)] = 0.1f; // 4 800 echantillons
    p.params[at(param::ofEnv(0, env::attack))] = 0.01f;
    p.params[at(param::ofEnv(1, env::attack))] = 0.01f;
    p.params[at(param::ofEnv(0, env::sustain))] = 1.0f; // tenue pleine : le niveau lu ne retombe pas
    p.params[at(param::ofEnv(1, env::sustain))] = 1.0f;
    Voice v;
    v.start(69, 1.0f, p, sampleRate, 1);
    advance(v, p, 4000 / blockSize);
    Live live;
    v.live(live);
    CHECK(live.envs[0].level == 0.0f);
    CHECK(live.envs[1].level > 0.9f);
    advance(v, p, 2000 / blockSize);
    CHECK(env1Level(v) > 0.9f);
}

TEST_CASE("env1.reset : ON repart de zero sur une voix qui sonne, OFF continue")
{
    const auto restart = [](float reset) {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::env1Reset)] = reset;
        p.params[static_cast<std::size_t>(param::ofEnv(0, env::attack))] = 1.0f; // une seconde de montee
        Voice v;
        v.start(69, 1.0f, p, sampleRate, 1);
        advance(v, p, 24000 / blockSize); // a mi-montee
        const float before = env1Level(v);
        v.start(72, 1.0f, p, sampleRate, 2); // la voix sonne encore
        advance(v, p, 1);
        return std::pair{before, env1Level(v)};
    };
    const auto off = restart(0.0f);
    CHECK(off.first == Approx(0.5f).margin(0.02));
    CHECK(off.second > off.first); // continue d'ou elle etait
    const auto on = restart(1.0f);
    CHECK(on.first == Approx(0.5f).margin(0.02));
    CHECK(on.second < 0.01f); // repartie de zero
}

TEST_CASE("filter.bw : en POST le pied / largeur retire ce que la saturation du filtre ajoute, en PRE non")
{
    const auto third = [](float bw) {
        Synth synth;
        Patch p = testing::singleSine();
        const auto at = [](int id) { return static_cast<std::size_t>(id); };
        p.params[at(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
        p.params[at(param::ofFilter(0, flt::drive))] = 1.0f;
        p.params[at(param::filterWidth)] = 0.3f; // bande de 20 a 160 Hz
        p.params[at(param::filterBw)] = bw;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f); // la 110 Hz
        const auto x = testing::run(synth, 200);
        return std::pair{testing::tone(x, 110.0, sampleRate, 4800), testing::tone(x, 330.0, sampleRate, 4800)};
    };
    const auto pre = third(0.0f), post = third(1.0f);
    CHECK(pre.first > 0.01f);
    CHECK(post.first > 0.01f);  // les voix se melangent aussi en POST
    CHECK(pre.second > 0.001f); // l'harmonique 3 nee de la saturation, apres le pied / largeur
    CHECK(post.second < 0.5f * pre.second);
}

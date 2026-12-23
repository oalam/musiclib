#include "engine/Voice.h"

#include "Helpers.h"
#include "engine/Patch.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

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
    v.start(69, 1.0f, p.params.data(), sampleRate, 1);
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
    a.start(57, 1.0f, p.params.data(), sampleRate, 1);
    const auto clean = render(a, plain, plain, 9600);
    Voice b;
    b.start(57, 1.0f, p.params.data(), sampleRate, 1);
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
    a.start(57, 1.0f, p.params.data(), sampleRate, 1);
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
    v.start(40, 1.0f, p.params.data(), sampleRate, 1);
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
        v.start(57, 1.0f, p.params.data(), sampleRate, 1);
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
    a.start(57, 1.0f, p.params.data(), sampleRate, 1);
    const auto free = render(a, plain, plain, 48000);
    Voice b;
    b.start(57, 1.0f, p.params.data(), sampleRate, 1);
    const auto hard = render(b, synced, synced, 48000);
    Voice c;
    c.start(57, 1.0f, p.params.data(), sampleRate, 1);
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
        v.start(57, 1.0f, p.params.data(), sampleRate, 1);
        const auto first = render(v, m, m, 1000); // 1000 echantillons : pas un nombre entier de cycles
        v.kill();
        v.start(57, 1.0f, p.params.data(), sampleRate, 2);
        return std::pair{first, render(v, m, m, 1000)};
    };
    const auto reset = twice(phaseReset);
    CHECK(reset.first == reset.second);
    const auto free = twice(phaseFree);
    CHECK(free.first != free.second);
}

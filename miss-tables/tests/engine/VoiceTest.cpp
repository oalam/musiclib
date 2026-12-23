#include "engine/Voice.h"

#include "Helpers.h"
#include "engine/Patch.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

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

TEST_CASE("une case sync ou anneau est muette dans la slice 1.A")
{
    Patch p = testing::singleSine();
    const MatrixState plain = p.matrices.at(1.0f);
    MatrixState ring = plain;
    ring.depth[static_cast<std::size_t>(cellIndex(1, 0))] = 1.0f;
    ring.type[static_cast<std::size_t>(cellIndex(1, 0))] = CellType::ring;

    Voice a;
    a.start(57, 1.0f, p.params.data(), sampleRate, 1);
    Voice b;
    b.start(57, 1.0f, p.params.data(), sampleRate, 1);
    CHECK(render(a, plain, plain, 960) == render(b, ring, ring, 960));
}

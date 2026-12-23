#include "engine/Wavetable.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>

using Catch::Approx;
using namespace misstables;

TEST_CASE("la table sinus se lit comme un sinus")
{
    const auto& sine = factoryTable(findFactoryTable("sine"));
    for (const float phase : {0.0f, 0.1f, 0.25f, 0.6f, 0.9f})
        CHECK(sine.read(0, 0.0f, phase) == Approx(std::sin(2.0f * std::numbers::pi_v<float> * phase)).margin(1.0e-3));
}

TEST_CASE("le niveau suit la note pour ne pas replier")
{
    CHECK(Wavetable::levelFor(20.0, 48000.0) == 0);
    CHECK(Wavetable::levelFor(20000.0, 48000.0) == Wavetable::levels - 1);
    const int level = Wavetable::levelFor(440.0, 48000.0);
    CHECK(Wavetable::harmonicsAt(level) * 440.0 <= 24000.0);
    CHECK(Wavetable::harmonicsAt(level - 1) * 440.0 > 24000.0);
    // surechantillonne, la meme note garde plus d'harmoniques
    CHECK(Wavetable::levelFor(440.0, 192000.0) < level);
}

TEST_CASE("le spectre de chaque cycle est garde")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    REQUIRE(saw.frames() == 1);
    REQUIRE(saw.spectrum().size() == static_cast<std::size_t>(Wavetable::bins));
    // harmonique k d'une scie : 2 / (pi k), soit |X[k]| = a_k N / 2
    const float expected = 2.0f / (std::numbers::pi_v<float> * 3.0f) * Wavetable::size * 0.5f;
    CHECK(std::abs(saw.spectrum()[3]) == Approx(expected));
}

TEST_CASE("une copie limitee en bande ne contient que ses harmoniques")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const int level = 6; // 16 harmoniques
    std::vector<std::complex<float>> x(Wavetable::size);
    for (int n = 0; n < Wavetable::size; ++n)
        x[static_cast<std::size_t>(n)] = saw.read(level, 0.0f, static_cast<float>(n) / Wavetable::size);
    fft(x, false);
    CHECK(std::abs(x[16]) > 1.0f);
    for (std::size_t k = 17; k < 1024; ++k)
        REQUIRE(std::abs(x[k]) < 0.05f);
}

TEST_CASE("une table a plusieurs cycles se lit par sa position")
{
    std::vector<float> cycles(2 * Wavetable::size);
    for (int n = 0; n < Wavetable::size; ++n)
    {
        const float w = 2.0f * std::numbers::pi_v<float> * static_cast<float>(n) / Wavetable::size;
        cycles[static_cast<std::size_t>(n)] = std::sin(w);
        cycles[static_cast<std::size_t>(Wavetable::size + n)] = std::sin(2.0f * w);
    }
    const auto table = Wavetable::fromCycles(cycles, 2);
    CHECK(table.read(0, 0.0f, 0.25f) == Approx(1.0f).margin(1.0e-3));
    CHECK(table.read(0, 1.0f, 0.125f) == Approx(1.0f).margin(1.0e-3));
    CHECK(table.read(0, 0.5f, 0.125f) == Approx(0.5f * (std::sin(std::numbers::pi_v<float> / 4.0f) + 1.0f)).margin(1.0e-3));
}

TEST_CASE("les tables d'usine se trouvent par leur nom")
{
    CHECK(factoryTableCount() == 6);
    CHECK(findFactoryTable("sinesaw") >= 0);
    CHECK(findFactoryTable("skewsine") >= 0);
    CHECK(findFactoryTable("inconnue") == -1);
    CHECK(factoryTableName(0) == "sine");
}

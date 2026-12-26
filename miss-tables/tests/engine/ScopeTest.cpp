#include "engine/Scope.h"
#include "engine/Synth.h"

#include "Helpers.h"

#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

namespace
{
    // Pousse `blocks` blocs d'un sinus de hauteur `hertz` et d'amplitude `level`.
    void feed(Scope& scope, double hertz, float level, int blocks, std::uint64_t voice, std::uint64_t& at)
    {
        std::array<float, blockSize> x{};
        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < blockSize; ++i, ++at)
                x[static_cast<std::size_t>(i)] = level * static_cast<float>(std::sin(2.0 * std::numbers::pi * hertz * static_cast<double>(at) / sampleRate));
            scope.push(x.data(), x.data(), blockSize, hertz, voice);
        }
    }
}

TEST_CASE("oscilloscope : sans note, rien a tracer")
{
    Scope scope;
    std::array<float, blockSize> silence{};
    scope.push(silence.data(), silence.data(), blockSize, 0.0, 0);
    ScopeFrame frame;
    scope.read(frame);
    CHECK(frame.points == 0);
    CHECK(frame.peak == 0.0f);
}

TEST_CASE("oscilloscope : une periode d'un sinus aigu, un echantillon par colonne, a sa crete")
{
    Scope scope;
    std::uint64_t at = 0;
    feed(scope, 480.0, 0.5f, 20, 1, at); // 48 000 / 480 = 100 echantillons
    ScopeFrame frame;
    scope.read(frame);
    CHECK(frame.points == 100);
    CHECK(frame.hertz == Approx(480.0f));
    CHECK(frame.peak == Approx(0.5f).margin(0.001f));
    for (int c = 0; c < frame.points; ++c)
        CHECK(frame.low[static_cast<std::size_t>(c)] == frame.high[static_cast<std::size_t>(c)]);
}

TEST_CASE("oscilloscope : le trace ne defile pas d'un bloc a l'autre")
{
    Scope scope;
    std::uint64_t at = 0;
    feed(scope, 480.0, 0.5f, 20, 1, at);
    ScopeFrame first;
    scope.read(first);
    // 64 echantillons de plus ne font pas un nombre entier de periodes de 100.
    for (int more = 0; more < 7; ++more)
    {
        feed(scope, 480.0, 0.5f, 1, 1, at);
        ScopeFrame next;
        scope.read(next);
        REQUIRE(next.points == first.points);
        for (int c = 0; c < next.points; ++c)
            CHECK(next.low[static_cast<std::size_t>(c)] == Approx(first.low[static_cast<std::size_t>(c)]).margin(1.0e-4f));
    }
    // La periode part du passage par zero montant de la note.
    CHECK(first.low[0] == Approx(0.0f).margin(1.0e-4f));
    CHECK(first.low[25] == Approx(0.5f).margin(1.0e-4f));
}

TEST_CASE("oscilloscope : une periode grave tient en 256 colonnes, du plus bas au plus haut")
{
    Scope scope;
    std::uint64_t at = 0;
    feed(scope, 30.0, 0.8f, 80, 1, at); // 1 600 echantillons par periode
    ScopeFrame frame;
    scope.read(frame);
    CHECK(frame.points == ScopeFrame::columns);
    CHECK(frame.peak == Approx(0.8f).margin(0.001f));
    for (int c = 0; c < frame.points; ++c)
        CHECK(frame.low[static_cast<std::size_t>(c)] <= frame.high[static_cast<std::size_t>(c)]);
}

TEST_CASE("oscilloscope : sans voix, la queue se trace a la hauteur de la derniere note")
{
    Scope scope;
    std::uint64_t at = 0;
    feed(scope, 480.0, 0.5f, 20, 1, at);
    std::array<float, blockSize> silence{};
    for (int b = 0; b < 20; ++b)
        scope.push(silence.data(), silence.data(), blockSize, 0.0, 0);
    ScopeFrame frame;
    scope.read(frame);
    CHECK(frame.points == 100);
    CHECK(frame.peak == 0.0f);
}

TEST_CASE("oscilloscope : une valeur non numerique donne un trait plat")
{
    Scope scope;
    std::uint64_t at = 0;
    feed(scope, 480.0, 0.5f, 20, 1, at);
    std::array<float, blockSize> bad{};
    bad.fill(std::numeric_limits<float>::quiet_NaN());
    for (int b = 0; b < 4; ++b)
        scope.push(bad.data(), bad.data(), blockSize, 480.0, 1);
    ScopeFrame frame;
    scope.read(frame);
    CHECK(frame.points == 0);
    CHECK(frame.peak == 0.0f);
}

TEST_CASE("oscilloscope du synthe : la partie visee, calee sur la note jouee")
{
    Synth synth;
    synth.loadPatch(testing::singleSine());
    ScopeFrame frame;
    synth.scope(frame, 0);
    CHECK(frame.points == 0);

    synth.noteOn(69, 1.0f);
    testing::run(synth, 150);
    synth.scope(frame, 0);
    CHECK(frame.hertz == Approx(440.0f));
    CHECK(frame.points == 109); // 48 000 / 440 = 109,1
    CHECK(frame.peak > 0.05f);
    CHECK(frame.peak <= Synth::headroom * 1.05f);

    // La partie 2 est eteinte : rien. Un nouveau patch efface le trace.
    synth.scope(frame, 1);
    CHECK(frame.points == 0);
    synth.loadPatch(testing::singleSine());
    synth.scope(frame, 0);
    CHECK(frame.points == 0);
}

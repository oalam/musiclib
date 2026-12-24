#include "engine/Effects.h"

#include "engine/Block.h"
#include "engine/Patch.h"
#include "engine/Synth.h"
#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using Catch::Approx;
using namespace misstables;

namespace
{
    constexpr int frames = 9600; // 0,2 s

    std::array<float, param::count> params()
    {
        return defaultPatch().params;
    }

    void put(std::array<float, param::count>& p, int c, efx::Type type, float value)
    {
        p[static_cast<std::size_t>(param::ofFx(c, efx::type))] = static_cast<float>(type);
        p[static_cast<std::size_t>(param::ofFx(c, efx::value))] = value;
    }

    // Deux sinus (110 Hz et 5 kHz) a -12 dBFS chacun, gauche = droite.
    std::vector<float> dryTone()
    {
        std::vector<float> x(frames);
        for (int n = 0; n < frames; ++n)
            x[static_cast<std::size_t>(n)] = 0.25f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 110.0 * n / sampleRate) +
                                                                      std::sin(2.0 * 3.14159265358979 * 5000.0 * n / sampleRate));
        return x;
    }

    struct Stereo
    {
        std::vector<float> left, right;
    };

    float peak(const std::vector<float>& x)
    {
        float top = 0.0f;
        for (const float v : x)
            top = std::max(top, std::abs(v));
        return top;
    }

    Stereo through(const std::array<float, param::count>& p)
    {
        PartFx fx;
        fx.prepare(sampleRate);
        Stereo s{dryTone(), dryTone()};
        fx.process(s.left.data(), s.right.data(), frames, p);
        return s;
    }
}

TEST_CASE("la table des effets suit l'enumeration et la liste des valeurs de fxN.type", "[fx]")
{
    const auto& table = effectTable();
    REQUIRE(table.size() == static_cast<std::size_t>(efx::typeCount - 1));
    CHECK(table[efx::filt - 1].info.name == "FILT");
    CHECK(table[efx::comb2 - 1].info.name == "COMB2");
    CHECK(table[efx::comb2 - 1].principal == efx::comb);
    CHECK(table[efx::gain - 1].info.name == "GAIN");
    CHECK(table[efx::gain - 1].bipolar);

    const auto& info = paramTable()[static_cast<std::size_t>(param::ofFx(0, efx::type))];
    REQUIRE(info.values.size() == static_cast<std::size_t>(efx::typeCount));
    CHECK(info.values[0] == "OFF");
    CHECK(info.values[efx::noise2] == "NOISE2");
    CHECK(findParam("fx8.value") == param::ofFx(7, efx::value));
    CHECK(findParam("fx.filt.res") == param::fxFiltRes);
    CHECK(blockLabel(param::ofFx(2, efx::value), efx::comb2) == "NOTE");
}

TEST_CASE("toutes cases a OFF, le signal sort intact", "[fx]")
{
    const auto dry = dryTone();
    auto p = params();
    const auto off = through(p);
    CHECK(off.left == dry);
    CHECK(off.right == dry);

    // Une valeur sans type, et un second sans son principal : sans effet.
    p[static_cast<std::size_t>(param::ofFx(0, efx::value))] = 0.8f;
    put(p, 1, efx::comb2, 0.9f);
    put(p, 2, efx::chor2, 0.9f);
    put(p, 3, efx::noise2, 0.9f);
    const auto idle = through(p);
    CHECK(idle.left == dry);
    CHECK(idle.right == dry);
}

TEST_CASE("FILT coupe l'aigu a gauche de sa course et le grave a droite", "[fx]")
{
    auto p = params();
    put(p, 0, efx::filt, -0.8f);
    const auto low = through(p).left;
    CHECK(testing::tone(low, 110.0, sampleRate, 4800) > 0.2f);
    CHECK(testing::tone(low, 5000.0, sampleRate, 4800) < 0.02f);

    put(p, 0, efx::filt, 0.8f);
    const auto high = through(p).left;
    CHECK(testing::tone(high, 110.0, sampleRate, 4800) < 0.02f);
    CHECK(testing::tone(high, 5000.0, sampleRate, 4800) > 0.2f);
}

TEST_CASE("GAIN regle le niveau de la partie, quelle que soit sa case", "[fx]")
{
    const float reference = testing::rms(dryTone(), 4800);
    for (const int c : {0, 7})
    {
        auto p = params();
        put(p, c, efx::gain, -1.0f);
        CHECK(testing::rms(through(p).left, 4800) == Approx(reference * std::pow(10.0f, -12.0f / 20.0f)).epsilon(0.01));
    }
}

TEST_CASE("l'ordre des inserts est celui des cases", "[fx]")
{
    // LOFI puis FILT : la saturation est filtree. FILT puis LOFI : elle recree de l'aigu.
    auto a = params();
    put(a, 0, efx::lofi, 0.4f);
    put(a, 1, efx::filt, -0.8f);
    auto b = params();
    put(b, 0, efx::filt, -0.8f);
    put(b, 1, efx::lofi, 0.4f);
    const auto first = through(a).left;
    const auto second = through(b).left;
    CHECK(first != second);
    // Harmonique 9 du 110 Hz, deux octaves au-dessus de la coupure (241 Hz).
    CHECK(testing::tone(second, 990.0, sampleRate, 4800) > 3.0f * testing::tone(first, 990.0, sampleRate, 4800));
}

TEST_CASE("un effet ne compte qu'une fois : la premiere case l'emporte", "[fx]")
{
    auto once = params();
    put(once, 0, efx::lofi, 0.3f);
    auto twice = once;
    put(twice, 4, efx::lofi, 1.0f);
    CHECK(through(once).left == through(twice).left);
}

TEST_CASE("COMB2 accorde le peigne, NOISE ajoute un souffle sans lien entre gauche et droite", "[fx]")
{
    auto p = params();
    put(p, 0, efx::comb, 0.8f);
    put(p, 1, efx::comb2, 0.0f); // do 2
    const auto low = through(p).left;
    put(p, 1, efx::comb2, 0.99f); // do 5
    CHECK(through(p).left != low);

    auto n = params();
    put(n, 0, efx::noise, 0.8f);
    put(n, 1, efx::noise2, 0.05f); // WHT
    const auto noisy = through(n);
    CHECK(noisy.left != noisy.right);
    CHECK(testing::rms(noisy.left) > testing::rms(dryTone()));
}

TEST_CASE("CHOR elargit : gauche et droite different", "[fx]")
{
    auto p = params();
    put(p, 0, efx::chor, 1.0f);
    const auto wide = through(p);
    CHECK(wide.left != wide.right);
}

TEST_CASE("le limiteur de sortie tient le plein niveau et ne touche pas ce qui est dessous", "[fx][synth]")
{
    // Sous le plein niveau : meme sortie qu'un patch sans effet, au bit pres.
    Synth plain;
    plain.loadPatch(testing::singleSine());
    plain.noteOn(57, 1.0f);
    const auto quiet = testing::run(plain, 60);
    CHECK(peak(quiet) < 1.0f);

    // GAIN a fond sur 8 voix : la somme passerait le plein niveau.
    Patch loud = testing::singleSine();
    put(loud.params, 0, efx::gain, 1.0f);
    loud.params[param::ampLevel] = 1.0f;
    Synth synth;
    synth.loadPatch(loud);
    for (int v = 0; v < 8; ++v)
        synth.noteOn(57, 1.0f);
    const auto x = testing::run(synth, 60);
    CHECK(peak(x) <= 1.0f);
    CHECK(peak(x) > 0.5f);
}

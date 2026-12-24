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
#include <string>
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

    // scale : niveau du son d'essai (1 : deux sinus a -12 dBFS chacun).
    Stereo through(const std::array<float, param::count>& p, float scale = 1.0f)
    {
        PartFx fx;
        fx.prepare(sampleRate);
        Stereo s{dryTone(), dryTone()};
        for (std::size_t n = 0; n < s.left.size(); ++n)
        {
            s.left[n] *= scale;
            s.right[n] *= scale;
        }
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

TEST_CASE("DIST et DIST2 sont dans la table, avec les reglages fx.dist", "[fx][dist]")
{
    const auto& table = effectTable();
    CHECK(table[efx::dist - 1].info.name == "DIST");
    CHECK(table[efx::dist2 - 1].info.name == "DIST2");
    CHECK(table[efx::dist2 - 1].principal == efx::dist);
    CHECK(blockLabel(param::ofFx(0, efx::value), efx::dist2) == "TYPE");
    CHECK(findParam("fx.dist.mix") == param::fxDistMix);
    CHECK(findParam("fx.dist.filter") == param::fxDistFilter);
    CHECK(findParam("fx.dist.freq") == param::fxDistFreq);
    CHECK(findParam("fx.dist.res") == param::fxDistRes);
    CHECK(findParam("fx.dist.shape") == param::fxDistShape);
    CHECK(findParam("fx.dist.bias") == param::fxDistBias);
    const auto& place = paramTable()[static_cast<std::size_t>(param::fxDistFilter)];
    CHECK(place.values == std::vector<std::string>{"OFF", "PRE", "POST"});
    CHECK(paramTable()[static_cast<std::size_t>(param::fxDistFreq)].octaves);
    CHECK(defaultPatch().params[param::fxDistMix] == 1.0f);
}

TEST_CASE("DIST a 0 laisse le son intact, filtre compris", "[fx][dist]")
{
    auto p = params();
    put(p, 0, efx::dist, 0.0f);
    put(p, 1, efx::dist2, 0.54f);
    p[param::fxDistFilter] = static_cast<float>(efx::filterPre);
    p[param::fxDistFreq] = 300.0f;
    p[param::fxDistBias] = 0.5f;
    CHECK(through(p).left == dryTone());
}

TEST_CASE("DIST sature, et son melange a 0 rend le son direct retarde", "[fx][dist]")
{
    const auto dry = dryTone();
    auto p = params();
    put(p, 0, efx::dist, 0.6f);
    put(p, 1, efx::dist2, 2.5f / 12.0f); // HARD
    const auto wet = through(p).left;
    // Harmonique 3 du 110 Hz, absent du son direct.
    CHECK(testing::tone(dry, 330.0, sampleRate, 4800) < 0.002f);
    CHECK(testing::tone(wet, 330.0, sampleRate, 4800) > 0.003f);

    p[param::fxDistMix] = 0.0f;
    const auto direct = through(p).left;
    const int latency = fx::Dist::latency();
    float gap = 0.0f;
    for (std::size_t n = 4800; n < direct.size(); ++n)
        gap = std::max(gap, std::abs(direct[n] - dry[n - static_cast<std::size_t>(latency)]));
    CHECK(gap < 1.0e-6f);
}

TEST_CASE("les 12 types de DIST2 different et tiennent le niveau", "[fx][dist]")
{
    // Son d'essai ramene au niveau d'une note seule (0,06 efficace), celui sur lequel la
    // compensation est reglee : un son plus fort sort plus bas.
    constexpr float level = 0.25f;
    const float reference = level * testing::rms(dryTone(), 4800);
    std::vector<std::vector<float>> outs;
    for (int type = 0; type < fx::dist::types; ++type)
    {
        auto p = params();
        put(p, 0, efx::dist, 0.6f);
        put(p, 1, efx::dist2, (static_cast<float>(type) + 0.5f) / static_cast<float>(fx::dist::types));
        outs.push_back(through(p, level).left);
        const float db = 20.0f * std::log10(testing::rms(outs.back(), 4800) / reference);
        INFO("type " << type << " : " << db << " dB");
        CHECK(std::abs(db) < 2.5f);
    }
    for (std::size_t a = 0; a < outs.size(); ++a)
        for (std::size_t b = a + 1; b < outs.size(); ++b)
            CHECK(outs[a] != outs[b]);
}

TEST_CASE("le filtre de DIST agit avant ou apres la forme", "[fx][dist]")
{
    auto p = params();
    put(p, 0, efx::dist, 0.6f);
    put(p, 1, efx::dist2, 2.5f / 12.0f); // HARD
    p[param::fxDistFreq] = 400.0f;
    const auto open = through(p).left;

    // POST : les harmoniques crees par la forme sont retires (990 Hz = harmonique 9 du 110 Hz).
    p[param::fxDistFilter] = static_cast<float>(efx::filterPost);
    const auto post = through(p).left;
    CHECK(testing::tone(post, 990.0, sampleRate, 4800) < 0.3f * testing::tone(open, 990.0, sampleRate, 4800));

    // PRE : le 5 kHz est retire avant la forme, qui recree des harmoniques du 110 Hz.
    p[param::fxDistFilter] = static_cast<float>(efx::filterPre);
    const auto pre = through(p).left;
    CHECK(pre != post);
    CHECK(testing::tone(pre, 990.0, sampleRate, 4800) > 2.0f * testing::tone(post, 990.0, sampleRate, 4800));

    // Passe-haut POST : le 110 Hz tombe.
    p[param::fxDistFilter] = static_cast<float>(efx::filterPost);
    p[param::fxDistShape] = static_cast<float>(efx::shapeHigh);
    p[param::fxDistFreq] = 2000.0f;
    const auto high = through(p).left;
    CHECK(testing::tone(high, 110.0, sampleRate, 4800) < 0.1f * testing::tone(open, 110.0, sampleRate, 4800));
}

TEST_CASE("DIST entre dans le circuit sans saut", "[fx][dist]")
{
    // Drive pose d'un coup sur un son etabli : le fondu de 5 ms et le lissage evitent le clic.
    PartFx fx;
    fx.prepare(sampleRate);
    auto p = params();
    auto x = dryTone();
    auto y = x;
    fx.process(x.data(), y.data(), frames / 2, p);
    put(p, 0, efx::dist, 0.8f);
    p[param::fxDistFilter] = static_cast<float>(efx::filterPost);
    fx.process(x.data() + frames / 2, y.data() + frames / 2, frames / 2, p);
    const auto dry = dryTone();
    float step = 0.0f, dryStep = 0.0f;
    for (std::size_t n = 1; n < x.size(); ++n)
    {
        step = std::max(step, std::abs(x[n] - x[n - 1]));
        dryStep = std::max(dryStep, std::abs(dry[n] - dry[n - 1]));
    }
    CHECK(step < 2.0f * dryStep);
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

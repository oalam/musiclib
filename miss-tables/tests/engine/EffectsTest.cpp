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
        return testing::bare(defaultPatch()).params;
    }

    // Reglage hors case a crans (slice 26.A), donne comme la valeur de 0 a 1
    // de l'ancien second : le cran que le moteur en tirait.
    void step(std::array<float, param::count>& p, int id, float value, int steps)
    {
        p[static_cast<std::size_t>(id)] = static_cast<float>(std::clamp(static_cast<int>(value * static_cast<float>(steps)), 0, steps - 1));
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
    CHECK(table[efx::comb - 1].info.name == "COMB");
    CHECK(table[efx::lfo - 1].info.name == "LFO");
    CHECK(table[efx::gain - 1].info.name == "GAIN");
    CHECK(table[efx::gain - 1].bipolar);

    const auto& info = paramTable()[static_cast<std::size_t>(param::ofFx(0, efx::type))];
    REQUIRE(info.values.size() == static_cast<std::size_t>(efx::typeCount));
    CHECK(info.values[0] == "OFF");
    CHECK(info.values[efx::noise] == "NOISE");
    // Slice 26 : plus de second dans la liste ; slice 31 : CLIP et EQ, 16 effets apres OFF.
    CHECK(info.values.size() == 17);
    CHECK(info.values[efx::clip] == "CLIP");
    CHECK(info.values[efx::eq] == "EQ");
    CHECK(std::find(info.values.begin(), info.values.end(), "COMB2") == info.values.end());
    CHECK(findParam("fx8.value") == param::ofFx(7, efx::value));
    CHECK(findParam("fx.filt.res") == param::fxFiltRes);
    CHECK(blockLabel(param::ofFx(2, efx::value), efx::comb) == "AMOUNT");
    CHECK(findParam("fx.comb.note") == param::fxCombNote);
    CHECK(findParam("fx.lfo.rate") == param::fxLfoRate);
    CHECK(paramTable()[param::fxCombNote].def == 5.0f); // fa 2
    CHECK(paramTable()[param::fxChorRate].def == Catch::Approx(0.6).margin(0.001));
    CHECK(paramTable()[param::fxNoiseType].values[static_cast<std::size_t>(paramTable()[param::fxNoiseType].def)] == "UP");
    CHECK(paramTable()[param::fxDistType].values.size() == static_cast<std::size_t>(fx::dist::types));
}

TEST_CASE("toutes cases a OFF, le signal sort intact", "[fx]")
{
    const auto dry = dryTone();
    auto p = params();
    const auto off = through(p);
    CHECK(off.left == dry);
    CHECK(off.right == dry);

    // Une valeur sans type, et des reglages hors case sans leur effet : sans effet.
    p[static_cast<std::size_t>(param::ofFx(0, efx::value))] = 0.8f;
    step(p, param::fxCombNote, 0.9f, fx::comb::notes);
    p[param::fxChorRate] = static_cast<float>(fx::chorus::hz(0.9));
    step(p, param::fxNoiseType, 0.9f, fx::noise::types);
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

TEST_CASE("fx.comb.note accorde le peigne, NOISE ajoute un souffle sans lien entre gauche et droite", "[fx]")
{
    auto p = params();
    put(p, 0, efx::comb, 0.8f);
    step(p, param::fxCombNote, 0.0f, fx::comb::notes); // do 2
    const auto low = through(p).left;
    step(p, param::fxCombNote, 0.99f, fx::comb::notes); // do 5
    CHECK(through(p).left != low);

    auto n = params();
    put(n, 0, efx::noise, 0.8f);
    step(n, param::fxNoiseType, 0.05f, fx::noise::types); // WHT
    const auto noisy = through(n);
    CHECK(noisy.left != noisy.right);
    CHECK(testing::rms(noisy.left) > testing::rms(dryTone()));
}

TEST_CASE("CHOR n'est plus un insert : la partie sort intacte, la case donne le niveau de l'envoi", "[fx]")
{
    // Slice 26.G : le chorus est commun, dans le bus (BusTest).
    auto p = params();
    put(p, 0, efx::chor, 0.7f);
    PartFx fx;
    fx.prepare(sampleRate);
    Stereo s{dryTone(), dryTone()};
    std::vector<float> send(static_cast<std::size_t>(frames), -1.0f);
    fx.process(s.left.data(), s.right.data(), frames, p, nullptr, nullptr, 0.0, 0.0, nullptr, send.data());
    CHECK(s.left == dryTone());
    CHECK(s.right == dryTone());
    CHECK(send.back() == Catch::Approx(0.7f)); // la valeur de la case, lissee
}

TEST_CASE("DIST est dans la table, avec les reglages fx.dist", "[fx][dist]")
{
    const auto& table = effectTable();
    CHECK(table[efx::dist - 1].info.name == "DIST");
    CHECK(blockLabel(param::ofFx(0, efx::value), efx::dist) == "DRIVE");
    CHECK(findParam("fx.dist.type") == param::fxDistType);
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
    step(p, param::fxDistType, 0.54f, fx::dist::types);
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
    step(p, param::fxDistType, 2.5f / 12.0f, fx::dist::types); // HARD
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

TEST_CASE("les 12 types de DIST different et tiennent le niveau", "[fx][dist]")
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
        step(p, param::fxDistType, (static_cast<float>(type) + 0.5f) / static_cast<float>(fx::dist::types), fx::dist::types);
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
    step(p, param::fxDistType, 2.5f / 12.0f, fx::dist::types); // HARD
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

// --- Slice 7.D : effets cales sur la clock ---------------------------------

namespace
{
    // 160 BPM : 160 x 24 / 60 = 64 tics par seconde, 750 echantillons par tic.
    constexpr double ticksAt160 = 64.0 / sampleRate;
    constexpr int tickSamples = 750;

    // Un niveau constant de 0,5 passe dans les effets, clock partie de 0.
    std::vector<float> steady(const std::array<float, param::count>& p, int count, double ticksPerSample, double from = 0.0)
    {
        PartFx fx;
        fx.prepare(sampleRate);
        std::vector<float> l(static_cast<std::size_t>(count), 0.5f);
        std::vector<float> r(l);
        fx.process(l.data(), r.data(), count, p, nullptr, nullptr, from, ticksPerSample);
        return l;
    }
}

TEST_CASE("GATE, DROP et FLNG sont dans la table, avec fx.flng.feedback", "[fx][clock]")
{
    const auto& table = effectTable();
    CHECK(table[efx::gate - 1].info.name == "GATE");
    CHECK(table[efx::drop - 1].info.name == "DROP");
    CHECK(table[efx::flng - 1].info.name == "FLNG");
    // Defauts, ceux de miss-track : division 3/16, balayage en 4 mesures.
    CHECK(fx::gate::ticks[static_cast<std::size_t>(paramTable()[param::fxGateDiv].def)] == 18);
    CHECK(fx::flanger::ticks[static_cast<std::size_t>(paramTable()[param::fxFlngRate].def)] == 384);
    const auto& info = paramTable()[param::fxFlngFeedback];
    CHECK(info.name == "fx.flng.feedback");
    CHECK(info.def == Approx(0.6f));
    CHECK(findParam("fx.flng.feedback") == param::fxFlngFeedback);
}

TEST_CASE("GATE ouvre au debut de chaque division et ferme sur le reste", "[fx][clock]")
{
    auto p = params();
    put(p, 0, efx::gate, 1.0f);
    step(p, param::fxGateDiv, 0.1f, fx::gate::divisions); // cran 0 : 1/4 de mesure, 24 tics = 18 000 echantillons
    const int division = 24 * tickSamples;
    const auto out = steady(p, 3 * division, ticksAt160);
    for (int d = 1; d < 3; ++d) // la premiere division sert a l'entree en circuit
    {
        // Ouvert sur le premier quart (4 500 echantillons), ferme ensuite.
        CHECK(out[static_cast<std::size_t>(d * division + 2000)] == Approx(0.5f).margin(0.005));
        CHECK(out[static_cast<std::size_t>(d * division + 4000)] == Approx(0.5f).margin(0.005));
        CHECK(std::abs(out[static_cast<std::size_t>(d * division + 5500)]) < 0.005f);
        CHECK(std::abs(out[static_cast<std::size_t>(d * division + 17000)]) < 0.005f);
    }

    // Division 1/16 (cran 4, 6 tics = 4 500 echantillons), profondeur a moitie.
    put(p, 0, efx::gate, 0.5f);
    step(p, param::fxGateDiv, 0.9f, fx::gate::divisions);
    const auto half = steady(p, 3 * division, ticksAt160);
    CHECK(half[static_cast<std::size_t>(division + 600)] == Approx(0.5f).margin(0.005));
    CHECK(half[static_cast<std::size_t>(division + 3000)] == Approx(0.25f).margin(0.005));
    CHECK(half[static_cast<std::size_t>(division + 4500 + 600)] == Approx(0.5f).margin(0.005));
}

TEST_CASE("sans tempo, les effets cales sont hors circuit", "[fx][clock]")
{
    auto p = params();
    put(p, 0, efx::gate, 1.0f);
    put(p, 1, efx::drop, 1.0f);
    put(p, 2, efx::flng, 1.0f);
    const auto out = steady(p, 20000, 0.0);
    for (const float x : out)
        REQUIRE(x == 0.5f);
}

TEST_CASE("DROP coupe des doubles croches entieres, les memes d'une mesure a l'autre", "[fx][clock]")
{
    auto p = params();
    put(p, 0, efx::drop, 0.5f);
    const int slot = 6 * tickSamples; // une double croche
    const auto out = steady(p, 3 * 16 * slot, ticksAt160);
    int holes = 0;
    for (int s = 0; s < 16; ++s)
    {
        const float first = out[static_cast<std::size_t>((16 + s) * slot + slot / 2)];
        const float second = out[static_cast<std::size_t>((32 + s) * slot + slot / 2)];
        CHECK((std::abs(first) < 0.005f || std::abs(first - 0.5f) < 0.005f)); // coupee ou intacte
        CHECK(second == Approx(first).margin(0.005));
        holes += std::abs(first) < 0.005f ? 1 : 0;
    }
    CHECK(holes > 0);
    CHECK(holes < 16);

    // Monter la valeur ajoute des trous sans deplacer les autres.
    put(p, 0, efx::drop, 1.0f);
    const auto more = steady(p, 3 * 16 * slot, ticksAt160);
    int holesMore = 0;
    for (int s = 0; s < 16; ++s)
    {
        const bool cut = std::abs(more[static_cast<std::size_t>((16 + s) * slot + slot / 2)]) < 0.005f;
        if (std::abs(out[static_cast<std::size_t>((16 + s) * slot + slot / 2)]) < 0.005f)
            CHECK(cut);
        holesMore += cut ? 1 : 0;
    }
    CHECK(holesMore > holes);
}

TEST_CASE("FLNG creuse un peigne qui se deplace avec la position de la clock", "[fx][clock]")
{
    auto p = params();
    put(p, 0, efx::flng, 1.0f);
    step(p, param::fxFlngRate, 0.9f, fx::flanger::rates); // cran 5 : un aller-retour en 1/4 de mesure (24 tics)
    const auto run = [&p](double from) {
        PartFx fx;
        fx.prepare(sampleRate);
        Stereo s{dryTone(), dryTone()};
        fx.process(s.left.data(), s.right.data(), frames, p, nullptr, nullptr, from, ticksAt160);
        return s;
    };
    const Stereo dry{dryTone(), dryTone()};
    const Stereo origin = run(0.0);  // retard long : 6 ms
    const Stereo middle = run(10.0); // pres de la moitie du balayage : retard court
    double fromDry = 0.0, apart = 0.0;
    for (std::size_t n = frames / 2; n < frames; ++n)
    {
        fromDry += std::abs(origin.left[n] - dry.left[n]);
        apart += std::abs(origin.left[n] - middle.left[n]);
        REQUIRE(origin.left[n] == origin.right[n]); // meme retard des deux cotes
    }
    CHECK(fromDry / (frames / 2) > 0.01);
    CHECK(apart / (frames / 2) > 0.01);
    CHECK(peak(origin.left) < 2.0f);
}

TEST_CASE("la position de la clock du moteur avance au tempo", "[fx][clock][synth]")
{
    Synth synth;
    std::array<float, blockSize> l{}, r{};
    CHECK(synth.position() == 0.0);
    for (int i = 0; i < 750; ++i) // 48 000 echantillons a 120 BPM : 2 noires
        synth.process(l.data(), r.data(), blockSize);
    CHECK(synth.position() == Approx(48.0).margin(1.0e-6));
    synth.setTempo(160.0);
    synth.setPosition(0.0);
    for (int i = 0; i < 750; ++i)
        synth.process(l.data(), r.data(), blockSize);
    CHECK(synth.position() == Approx(64.0).margin(1.0e-6));
}

// Slice 7.E : case LFO et routes vers la valeur d'une case.
namespace
{
    // Un sinus de 440 Hz a -12 dBFS sur une mesure a 160 BPM, la clock partant de 0.
    std::vector<float> barThrough(const std::array<float, param::count>& p, double ticksPerSample = ticksAt160)
    {
        constexpr int bar = 72000;
        std::vector<float> l(bar), r(bar);
        for (int n = 0; n < bar; ++n)
            l[static_cast<std::size_t>(n)] = r[static_cast<std::size_t>(n)] =
                0.25f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 440.0 * n / sampleRate));
        PartFx fx;
        fx.prepare(sampleRate);
        fx.process(l.data(), r.data(), bar, p, nullptr, nullptr, 0.0, ticksPerSample);
        return l;
    }

    float level(const std::vector<float>& x, std::size_t from, std::size_t to)
    {
        return testing::rms(std::vector<float>(x.begin() + static_cast<std::ptrdiff_t>(from), x.begin() + static_cast<std::ptrdiff_t>(to)));
    }

    constexpr float quarter = 5.5f / 8.0f; // LFO2, cran 5 : une periode par noire (24 tics, 18 000 echantillons)
}

TEST_CASE("LFO est dans la table, avec fx.lfo.wave et fx.lfo.rate", "[fx][lfo]")
{
    const auto& table = effectTable();
    CHECK(table[efx::lfo - 1].info.name == "LFO");
    CHECK(table[efx::lfo - 1].bipolar);
    // Defaut, celui de miss-track : une periode par mesure.
    CHECK(fx::lfo::ticks[static_cast<std::size_t>(paramTable()[param::fxLfoRate].def)] == 96);
    const auto& info = paramTable()[param::fxLfoWave];
    CHECK(info.name == "fx.lfo.wave");
    CHECK_FALSE(info.continuous);
    CHECK(info.values == std::vector<std::string>{"TRI", "SAW", "SQR", "RND"});
    CHECK(findParam("fx.lfo.wave") == param::fxLfoWave);
}

TEST_CASE("la case LFO deplace la case placee juste avant elle, au fil de la clock", "[fx][lfo]")
{
    // GAIN au centre, LFO carre a fond : +12 dB sur la premiere moitie de
    // chaque noire, -12 dB sur la seconde.
    auto p = params();
    put(p, 0, efx::gain, 0.0f);
    put(p, 1, efx::lfo, 1.0f);
    step(p, param::fxLfoRate, quarter, fx::lfo::rates);
    p[param::fxLfoWave] = static_cast<float>(fx::lfo::sqr);
    const auto out = barThrough(p);
    const float dry = 0.25f / std::sqrt(2.0f);
    for (std::size_t beat = 0; beat < 4; ++beat)
    {
        const std::size_t at = beat * 18000;
        CHECK(level(out, at + 4000, at + 9000) == Approx(dry * 3.981f).epsilon(0.02));
        CHECK(level(out, at + 13000, at + 18000) == Approx(dry / 3.981f).epsilon(0.02));
    }

    // A mi-profondeur la course est de moitie : +6 dB, -6 dB.
    put(p, 1, efx::lfo, 0.5f);
    const auto half = barThrough(p);
    CHECK(level(half, 4000, 9000) == Approx(dry * 1.995f).epsilon(0.02));
    CHECK(level(half, 13000, 18000) == Approx(dry / 1.995f).epsilon(0.02));

    // Profondeur negative : la forme est retournee.
    put(p, 1, efx::lfo, -1.0f);
    const auto turned = barThrough(p);
    CHECK(level(turned, 4000, 9000) == Approx(dry / 3.981f).epsilon(0.02));

    // Une cible de 0 a 1 bouge de la moitie de sa course et reste bornee :
    // GATE a 0,5 monte a 1 puis tombe a 0 (porte hors circuit).
    auto g = params();
    put(g, 0, efx::gate, 0.5f);
    put(g, 1, efx::lfo, 1.0f);
    step(g, param::fxLfoRate, 3.5f / 8.0f, fx::lfo::rates); // une periode par mesure : porte a fond sur la premiere moitie
    g[param::fxLfoWave] = static_cast<float>(fx::lfo::sqr);
    const auto gated = barThrough(g);
    CHECK(level(gated, 18500, 26500) < 0.01f * dry);                 // premiere moitie, reste de la 2e division 3/16 (13 500 echantillons) : ferme
    CHECK(level(gated, 54000, 72000) == Approx(dry).epsilon(0.02)); // seconde moitie : porte ouverte
}

TEST_CASE("la case LFO est sans effet sans cible, sans tempo ou a profondeur nulle", "[fx][lfo]")
{
    auto plain = params();
    put(plain, 1, efx::gain, 0.0f);
    const auto dry = barThrough(plain);

    auto first = plain; // LFO en case 1 : rien avant lui
    put(first, 0, efx::lfo, 1.0f);
    CHECK(barThrough(first) == dry);

    auto afterFree = plain; // apres une case libre
    put(afterFree, 3, efx::lfo, 1.0f);
    CHECK(barThrough(afterFree) == dry);

    auto aimed = plain;
    put(aimed, 2, efx::lfo, 1.0f);
    CHECK(barThrough(aimed) != dry);
    CHECK(barThrough(aimed, 0.0) == dry); // sans tempo
    put(aimed, 2, efx::lfo, 0.0f);
    CHECK(barThrough(aimed) == dry);
}

namespace
{
    // Niveau de la note la 440 tenue, apres 0,2 s.
    float heldLevel(const Patch& patch, float velocity = 0.25f)
    {
        Synth synth;
        synth.loadPatch(patch);
        synth.noteOn(69, velocity);
        return testing::rms(testing::run(synth, 300), 9600);
    }

    void routeTo(Patch& p, int r, int source, int dest, float depth)
    {
        p.routes[static_cast<std::size_t>(r)] = {source, dest};
        p.params[static_cast<std::size_t>(param::ofRoute(r))] = depth;
    }

    Patch gainPatch()
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::gain);
        return p;
    }
}

TEST_CASE("une macro regle la valeur d'une case par une route", "[fx][lfo][synth]")
{
    // Plage de fxN.value : 2. Profondeur 0,5 x macro 0,5 = +0,5, soit +6 dB.
    Patch p = gainPatch();
    const float flat = heldLevel(p);
    routeTo(p, 0, source::macro1, param::ofFx(0, efx::value), 0.5f);
    CHECK(heldLevel(p) == Approx(flat).epsilon(0.001));
    p.params[static_cast<std::size_t>(param::ofMacro(0))] = 0.5f;
    CHECK(heldLevel(p) == Approx(flat * 1.995f).epsilon(0.02));

    // Une autre route regle la profondeur de la premiere : macro 2 a fond la ramene a 0.
    routeTo(p, 1, source::macro2, param::ofRoute(0), -0.25f); // plage de la profondeur : 2
    p.params[static_cast<std::size_t>(param::ofMacro(1))] = 1.0f;
    CHECK(heldLevel(p) == Approx(flat).epsilon(0.01));
}

TEST_CASE("une source de voix vers une case est lue sur la derniere note jouee", "[fx][lfo][synth]")
{
    // Velocite vers GAIN : la seconde note, plus forte, monte le gain de
    // toute la partie, premiere note comprise.
    Patch p = gainPatch();
    routeTo(p, 0, source::velocity, param::ofFx(0, efx::value), -0.5f); // -12 dB a velocite 1
    Synth synth;
    synth.loadPatch(p);
    synth.noteOn(69, 0.1f);
    const float soft = testing::tone(testing::run(synth, 300), 440.0, sampleRate, 9600);
    synth.noteOn(81, 0.2f);
    const float after = testing::tone(testing::run(synth, 300), 440.0, sampleRate, 9600);
    // GAIN passe de -1,2 dB (velocite 0,1) a -2,4 dB (velocite 0,2).
    CHECK(after == Approx(soft * std::pow(10.0f, -1.2f / 20.0f)).epsilon(0.02));
}

TEST_CASE("la derniere note finie, sa valeur est tenue", "[fx][lfo][synth]")
{
    // Velocite vers NOISE : le souffle reste apres la fin de la note.
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::noise);
    p.params[param::fxNoiseType] = static_cast<float>(fx::noise::white);
    p.params[param::ampRelease] = 0.01f;
    routeTo(p, 0, source::velocity, param::ofFx(0, efx::value), 0.4f);
    Synth synth;
    synth.loadPatch(p);
    CHECK(testing::rms(testing::run(synth, 100)) == 0.0f); // aucune note : la source vaut 0
    synth.noteOn(69, 1.0f);
    testing::run(synth, 100);
    synth.noteOff(69);
    testing::run(synth, 400);
    REQUIRE(synth.activeVoices() == 0);
    CHECK(testing::rms(testing::run(synth, 100)) > 1.0e-4f);
}

TEST_CASE("les 12 constantes de libs/fx sont des reglages, a leur valeur d'avant par defaut", "[fx]")
{
    // Slice 26.A : nom, defaut (la constante de libs/fx).
    const std::array<std::pair<const char*, float>, 12> settings{{
        {"fx.comb.max", 0.97f}, {"fx.noise.low", 200.0f}, {"fx.noise.high", 12000.0f}, {"fx.noise.rise", 18.0f},
        {"fx.gate.open", 0.25f}, {"fx.gate.edge", 1.5f}, {"fx.drop.max", 0.9f}, {"fx.flng.long", 6.0f},
        {"fx.flng.short", 0.3f}, {"fx.flng.hpf", 150.0f}, {"fx.flng.mix", 0.5f}, {"fx.lfo.reach", 0.5f}}};
    for (const auto& [name, def] : settings)
    {
        INFO(name);
        const int id = findParam(name);
        REQUIRE(id >= 0);
        const auto& info = paramTable()[static_cast<std::size_t>(id)];
        CHECK(info.def == def);
        CHECK(info.continuous);
        CHECK(info.min < def);
        CHECK(info.max > def);
        CHECK(params()[static_cast<std::size_t>(id)] == def);
    }
    CHECK(findParam("fx.gate.edge") == param::fxGateEdge);
    CHECK(findParam("fx.lfo.reach") == param::fxLfoReach);
}

TEST_CASE("chaque constante ouverte change le son de son effet, et de lui seul", "[fx]")
{
    struct Case
    {
        efx::Type effect;
        int id;
        float moved;
        bool timed; // effet cale sur la clock
    };
    const std::array<Case, 11> cases{{
        {efx::comb, param::fxCombMax, 0.5f, false},
        {efx::noise, param::fxNoiseLow, 800.0f, false},
        {efx::noise, param::fxNoiseHigh, 4000.0f, false},
        {efx::noise, param::fxNoiseRise, 6.0f, false},
        {efx::gate, param::fxGateOpen, 0.6f, true},
        {efx::gate, param::fxGateEdge, 12.0f, true},
        {efx::drop, param::fxDropMax, 0.3f, true},
        {efx::flng, param::fxFlngLong, 9.0f, true},
        {efx::flng, param::fxFlngShort, 2.0f, true},
        {efx::flng, param::fxFlngHpf, 1200.0f, true},
        {efx::flng, param::fxFlngMix, 0.2f, true},
    }};
    for (const Case& c : cases)
    {
        INFO(paramTable()[static_cast<std::size_t>(c.id)].name);
        // Effet hors circuit : le reglage ne s'entend pas.
        auto idle = params();
        const auto dry = c.timed ? barThrough(idle) : through(idle).left;
        idle[static_cast<std::size_t>(c.id)] = c.moved;
        CHECK((c.timed ? barThrough(idle) : through(idle).left) == dry);
        // Effet en circuit : il s'entend.
        auto p = params();
        put(p, 0, c.effect, 0.7f);
        const auto before = c.timed ? barThrough(p) : through(p).left;
        p[static_cast<std::size_t>(c.id)] = c.moved;
        CHECK((c.timed ? barThrough(p) : through(p).left) != before);
    }

    // La portee de la case LFO : a 0, la case d'avant ne bouge plus.
    auto l = params();
    put(l, 0, efx::gain, 0.0f);
    put(l, 1, efx::lfo, 1.0f);
    const auto swung = barThrough(l);
    l[param::fxLfoReach] = 0.0f;
    const auto still = barThrough(l);
    CHECK(still != swung);
    auto plain = params();
    put(plain, 0, efx::gain, 0.0f);
    CHECK(still == barThrough(plain));
}

TEST_CASE("une route regle un reglage de page d'effet", "[fx][synth]")
{
    // Slice 26.C : macro 1 vers le niveau du souffle (fx.noise.level, plage 1).
    // Sans note : une macro se lit en direct.
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::noise);
    p.params[static_cast<std::size_t>(param::ofFx(0, efx::value))] = 1.0f;
    p.params[param::fxNoiseType] = static_cast<float>(fx::noise::white);
    const auto level = [](const Patch& patch) {
        Synth synth;
        synth.loadPatch(patch);
        testing::run(synth, 200);
        return testing::rms(testing::run(synth, 400));
    };
    p.params[param::fxNoiseLevel] = 0.8f;
    const float loud = level(p);
    REQUIRE(loud > 0.0f);
    p.params[param::fxNoiseLevel] = 0.0f;
    CHECK(level(p) == 0.0f);

    routeTo(p, 0, source::macro1, param::fxNoiseLevel, 0.8f);
    CHECK(level(p) == 0.0f); // macro a 0 : rien ne bouge
    p.params[static_cast<std::size_t>(param::ofMacro(0))] = 1.0f;
    CHECK(level(p) == Approx(loud).epsilon(0.05)); // 0 + 0,8 x 1 x plage de 1

    // Une case et un reglage de page routes ensemble : les deux routes comptent.
    routeTo(p, 1, source::macro2, param::ofFx(0, efx::value), -0.5f); // plage de la case : 1 pour NOISE, bornee a 0
    p.params[static_cast<std::size_t>(param::ofMacro(1))] = 1.0f;
    CHECK(level(p) < 0.8f * loud);
}

// ---- Slice 31 : CLIP et EQ ----------------------------------------------

TEST_CASE("CLIP : la case regle le seuil, a 0 le son sort intact", "[fx][clip]")
{
    const auto dry = dryTone();
    auto p = params();
    put(p, 0, efx::clip, 0.0f);
    p[param::fxClipKnee] = 0.5f; // des reglages de page sans seuil : sans effet
    p[param::fxClipGain] = 1.0f;
    CHECK(through(p).left == dry);

    // Le son d'essai monte a 0,5 ; seuil a -12 dBFS (0,25) puis -24 dBFS (0,063).
    const auto peak = [](const std::vector<float>& x) {
        float top = 0.0f;
        for (std::size_t n = 4800; n < x.size(); ++n)
            top = std::max(top, std::abs(x[n]));
        return top;
    };
    put(p, 0, efx::clip, 0.5f);
    p[param::fxClipKnee] = 0.0f;
    p[param::fxClipGain] = 0.0f;
    const float half = peak(through(p).left);
    CHECK(half > 0.22f);
    CHECK(half < 0.25f * 1.2f); // la descente x4 ondule au-dessus du seuil
    put(p, 0, efx::clip, 1.0f);
    CHECK(peak(through(p).left) < 0.0631f * 1.2f);
    // GAIN de rattrapage : + 12 dB a mi-course.
    p[param::fxClipGain] = 0.5f;
    CHECK(peak(through(p).left) > 0.0631f * 3.0f);
}

TEST_CASE("EQ : la case dose la courbe de la page, a 0 le son sort intact", "[fx][eq]")
{
    const auto dry = dryTone();
    auto p = params();
    put(p, 0, efx::eq, 0.0f);
    p[param::fxEqLowGain] = 12.0f;
    CHECK(through(p).left == dry);

    // Courbe plate par defaut : la case montee seule ne change rien d'audible.
    p[param::fxEqLowGain] = 0.0f;
    put(p, 0, efx::eq, 1.0f);
    const auto flat = through(p).left;
    CHECK(testing::tone(flat, 110.0, sampleRate, 4800) == Approx(testing::tone(dry, 110.0, sampleRate, 4800)).epsilon(0.01));

    // Grave + 12 dB, aigu - 12 dB : le 110 Hz monte, le 5 kHz descend ; a mi-course, la moitie des dB.
    p[param::fxEqLowGain] = 12.0f;
    p[param::fxEqLowFreq] = 400.0f;
    p[param::fxEqHighGain] = -12.0f;
    p[param::fxEqHighFreq] = 2000.0f;
    const auto full = through(p).left;
    const float low = testing::tone(dry, 110.0, sampleRate, 4800), high = testing::tone(dry, 5000.0, sampleRate, 4800);
    CHECK(20.0f * std::log10(testing::tone(full, 110.0, sampleRate, 4800) / low) == Approx(11.0f).margin(1.5f));
    CHECK(20.0f * std::log10(testing::tone(full, 5000.0, sampleRate, 4800) / high) == Approx(-11.0f).margin(1.5f));
    put(p, 0, efx::eq, 0.5f);
    const auto part = through(p).left;
    CHECK(20.0f * std::log10(testing::tone(part, 110.0, sampleRate, 4800) / low) == Approx(5.5f).margin(1.0f));
}

#include "engine/Mod.h"

#include "Helpers.h"
#include "engine/Patch.h"
#include "engine/Voice.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using Catch::Approx;
using namespace misstables;

namespace
{
    constexpr int block = blockSize;

    // Joue la note 69 (440 Hz) sur une voix, par blocs, et rend le canal gauche.
    std::vector<float> play(const Patch& p, int blocks, const Controls& controls = {}, float velocity = 1.0f,
                            float pressure = 0.0f)
    {
        Voice v;
        v.start(69, velocity, p, sampleRate, 1, controls);
        v.setPressure(pressure);
        std::vector<float> l(static_cast<std::size_t>(blocks * block), 0.0f);
        std::vector<float> r(l.size(), 0.0f);
        for (int b = 0; b < blocks; ++b)
            v.process(l.data() + b * block, r.data() + b * block, block, p, controls);
        return l;
    }

    // LFO sur la base fixe de 120 BPM, multiplicateur x32 : speed / 8 Hz.
    void setHz(Patch& p, int l, float speed)
    {
        p.params[static_cast<std::size_t>(param::ofLfo(l, lfo::speed))] = speed;
        p.params[static_cast<std::size_t>(param::ofLfo(l, lfo::mult))] = static_cast<float>(lfo::multSteps + 5);
    }

    void set(Patch& p, int l, lfo::Param which, float value)
    {
        p.params[static_cast<std::size_t>(param::ofLfo(l, which))] = value;
    }

    // Niveau de OP 1 (un sinus) pilote par lfo1 : niveau = 0,5 + 0,5 x LFO.
    // Rend la crete par tranche de 10 ms, soit le LFO ramene de 0 a 1.
    std::vector<float> lfoTrace(Patch p, int blocks, const Controls& controls = {})
    {
        p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
        p.routes[0] = {source::lfo1, param::ofOp(0, op::level)};
        p.params[static_cast<std::size_t>(param::ofRoute(0))] = 0.5f;
        const auto x = play(p, blocks, controls);
        const float full = 0.8f * 0.7071f; // amp.level x panoramique au centre
        std::vector<float> trace;
        for (std::size_t from = 0; from + 480 <= x.size(); from += 480)
        {
            float peak = 0.0f;
            for (std::size_t i = from; i < from + 480; ++i)
                peak = std::max(peak, std::abs(x[i]));
            trace.push_back(peak / full);
        }
        return trace;
    }

    void route(Patch& p, int index, int source, int dest, float depth)
    {
        p.routes[static_cast<std::size_t>(index)] = {source, dest};
        p.params[static_cast<std::size_t>(param::ofRoute(index))] = depth;
    }
}

TEST_CASE("une source se trouve par son nom")
{
    CHECK(findSource("env1") == source::env1);
    CHECK(findSource("lfo4") == source::lfo4);
    CHECK(findSource("op3.env") == source::opEnv3);
    CHECK(findSource("macro8") == source::macro8);
    CHECK(findSource("lfo5") == source::none);
    for (int i = 0; i < source::count; ++i)
        CHECK(findSource(sourceName(i)) == i);
}

TEST_CASE("sans route, process rend ce que rendait la voix seule")
{
    const Patch p = testing::singleSine();
    const auto x = play(p, 150);
    CHECK(testing::tone(x, 440.0, sampleRate, 960) > 0.3f);
}

TEST_CASE("voice.pitch transpose en demi-tons")
{
    Patch p = testing::singleSine();
    p.params[param::voicePitch] = 12.0f;
    const auto x = play(p, 150);
    CHECK(testing::tone(x, 880.0, sampleRate, 960) > 0.3f);
    CHECK(testing::tone(x, 440.0, sampleRate, 960) < 0.01f);
}

TEST_CASE("une macro regle la hauteur par une route")
{
    // Plage de voice.pitch : 48 demi-tons. Profondeur 0,25 x macro 1 = +12.
    Patch p = testing::singleSine();
    route(p, 0, source::macro1, param::voicePitch, 0.25f);
    CHECK(testing::tone(play(p, 150), 440.0, sampleRate, 960) > 0.3f);
    p.params[static_cast<std::size_t>(param::ofMacro(0))] = 1.0f;
    CHECK(testing::tone(play(p, 150), 880.0, sampleRate, 960) > 0.3f);
}

TEST_CASE("velocite, pression et molette sont des sources")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.0f;
    const int level = param::ofOp(0, op::level);

    route(p, 0, source::pressure, level, 1.0f);
    CHECK(testing::rms(play(p, 150)) < 1.0e-4f);
    CHECK(testing::rms(play(p, 150, {}, 1.0f, 1.0f), 960) > 0.2f);

    route(p, 0, source::wheel, level, 1.0f);
    CHECK(testing::rms(play(p, 150)) < 1.0e-4f);
    CHECK(testing::rms(play(p, 150, Controls{1.0f, 0.0f}), 960) > 0.2f);

    route(p, 0, source::velocity, level, 1.0f);
    CHECK(testing::rms(play(p, 150, {}, 0.5f), 960) > 0.05f);
}

TEST_CASE("un LFO fait bouger le niveau, sans marche d'un bloc a l'autre")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
    setHz(p, 0, 40.0f); // 40 x 32 / 256 = 5 Hz
    p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::mode))] = static_cast<float>(lfo::trg);
    route(p, 0, source::lfo1, param::ofOp(0, op::level), 0.5f);
    const auto x = play(p, 750); // 1 s : 5 cycles du LFO

    // Le niveau monte et descend : crete par tranche de 10 ms.
    float low = 10.0f;
    float high = 0.0f;
    for (std::size_t from = 4800; from + 480 <= x.size(); from += 480)
    {
        float peak = 0.0f;
        for (std::size_t i = from; i < from + 480; ++i)
            peak = std::max(peak, std::abs(x[i]));
        low = std::min(low, peak);
        high = std::max(high, peak);
    }
    CHECK(high > 3.0f * low);
    // Pas de saut plus grand que celui d'un sinus de 440 Hz a plein niveau.
    for (std::size_t i = 1; i < x.size(); ++i)
        REQUIRE(std::abs(x[i] - x[i - 1]) < 0.06f);
}

TEST_CASE("une enveloppe libre fait glisser la position de matrice de la voix")
{
    // Emplacement 1 : OP 1 seul. Emplacement 2 : OP 2 seul, une octave au-dessus.
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(1, op::ratio))] = 2.0f;
    p.matrices.slots[1].used = true;
    p.matrices.slots[1].state.out = {0.0f, 1.0f, 0.0f, 0.0f};
    // env1 : chute de 20 ms vers zero. Position = 1 + env1 (profondeur 1 / 7 x plage de 7).
    p.params[static_cast<std::size_t>(param::ofEnv(0, env::decay))] = 0.02f;
    route(p, 0, source::env1, param::matrixPosition, 1.0f / 7.0f);
    const auto x = play(p, 300);
    const std::vector<float> start(x.begin() + 96, x.begin() + 576);
    CHECK(testing::tone(start, 880.0, sampleRate) > 0.1f); // debut : emplacement 2
    CHECK(testing::tone(x, 880.0, sampleRate, 9600) < 0.01f); // puis emplacement 1
    CHECK(testing::tone(x, 440.0, sampleRate, 9600) > 0.3f);
}

TEST_CASE("une route regle la profondeur d'une autre")
{
    // Route 1 : macro2 vers la hauteur, profondeur nulle. Route 2 : macro1
    // vers la profondeur de la route 1 (plage de 2 : 0,125 x 2 = 0,25).
    Patch p = testing::singleSine();
    route(p, 0, source::macro2, param::voicePitch, 0.0f);
    route(p, 1, source::macro1, param::ofRoute(0), 0.125f);
    p.params[static_cast<std::size_t>(param::ofMacro(1))] = 1.0f;
    CHECK(testing::tone(play(p, 150), 440.0, sampleRate, 960) > 0.3f);
    p.params[static_cast<std::size_t>(param::ofMacro(0))] = 1.0f;
    CHECK(testing::tone(play(p, 150), 880.0, sampleRate, 960) > 0.3f);
}

TEST_CASE("un LFO en TRG repart a chaque note, en FRE il continue")
{
    Patch p = testing::singleSine();
    setHz(p, 0, 24.0f); // 24 x 32 / 256 = 3 Hz
    p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::shape))] = static_cast<float>(lfo::ramp);
    route(p, 0, source::lfo1, param::ofOp(0, op::level), 0.5f);
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
    const auto twice = [&](int mode) {
        p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::mode))] = static_cast<float>(mode);
        Voice v;
        std::vector<float> a(4800, 0.0f);
        std::vector<float> b(4800, 0.0f);
        std::vector<float> r(4800, 0.0f);
        v.start(69, 1.0f, p, sampleRate, 1);
        for (int i = 0; i < 75; ++i)
            v.process(a.data() + i * block, r.data() + i * block, block, p, {});
        v.kill();
        v.start(69, 1.0f, p, sampleRate, 1);
        for (int i = 0; i < 75; ++i)
            v.process(b.data() + i * block, r.data() + i * block, block, p, {});
        return std::pair{a, b};
    };
    const auto trg = twice(lfo::trg);
    CHECK(trg.first == trg.second);
    const auto fre = twice(lfo::fre);
    CHECK(fre.first != fre.second);
}

TEST_CASE("la vitesse d'un LFO : speed x mult = 128 fait un cycle par mesure")
{
    CHECK(lfo::hertz(32.0f, 2, 120.0) == Approx(0.5));  // 32 x 4 = 128, mesure de 2 s a 120 BPM
    CHECK(lfo::hertz(32.0f, 2, 160.0) == Approx(160.0 / 240.0));
    CHECK(lfo::hertz(32.0f, lfo::multSteps + 2, 160.0) == Approx(0.5)); // base fixe : le tempo ne compte pas
    CHECK(lfo::hertz(-16.0f, 3, 120.0) == Approx(-0.5));
    CHECK(lfo::hertz(63.0f, 11, 120.0) == Approx(63.0 * 2048.0 / 256.0));
}

TEST_CASE("un LFO cale suit le tempo")
{
    // Rampe, 16 x BPM32 = 512 : 4 cycles par mesure. A 120 BPM, 2 Hz ; a 240, 4 Hz.
    Patch p = testing::singleSine();
    set(p, 0, lfo::speed, 16.0f);
    set(p, 0, lfo::mult, 5.0f);
    set(p, 0, lfo::shape, static_cast<float>(lfo::ramp));
    set(p, 0, lfo::mode, static_cast<float>(lfo::trg));
    const auto slow = lfoTrace(p, 150);                              // 200 ms
    const auto fast = lfoTrace(p, 150, Controls{0.0f, 0.0f, 240.0}); // 200 ms
    // A 200 ms : 0,4 cycle a 2 Hz (rampe a 0,4), 0,8 cycle a 4 Hz (rampe a 0,8).
    CHECK(slow.back() == Approx(0.4f).margin(0.06));
    CHECK(fast.back() == Approx(0.8f).margin(0.06));
}

TEST_CASE("ONE fait un cycle puis s'arrete, HLF un demi-cycle")
{
    Patch p = testing::singleSine();
    setHz(p, 0, 40.0f); // 5 Hz : un cycle en 200 ms
    set(p, 0, lfo::shape, static_cast<float>(lfo::ramp));
    set(p, 0, lfo::mode, static_cast<float>(lfo::one));
    const auto one = lfoTrace(p, 450); // 600 ms
    CHECK(one[10] == Approx(0.5f).margin(0.08)); // 100 ms : mi-course
    CHECK(one[30] == Approx(1.0f).margin(0.03)); // arrete en haut de la rampe
    CHECK(one[55] == Approx(1.0f).margin(0.03));

    set(p, 0, lfo::mode, static_cast<float>(lfo::hlf));
    const auto half = lfoTrace(p, 450);
    CHECK(half[30] == Approx(0.5f).margin(0.03)); // arrete a mi-rampe
    CHECK(half[55] == Approx(0.5f).margin(0.03));
}

TEST_CASE("HLD prend la valeur du LFO a la note et la tient")
{
    Patch p = testing::singleSine();
    setHz(p, 0, 40.0f);
    set(p, 0, lfo::shape, static_cast<float>(lfo::ramp));
    set(p, 0, lfo::mode, static_cast<float>(lfo::hld));
    const auto held = lfoTrace(p, 450);
    for (std::size_t i = 2; i < held.size(); ++i)
        CHECK(held[i] == Approx(held[2]).margin(0.02));
}

TEST_CASE("la phase de depart decale un LFO relance")
{
    Patch p = testing::singleSine();
    setHz(p, 0, 8.0f); // 1 Hz
    set(p, 0, lfo::shape, static_cast<float>(lfo::ramp));
    set(p, 0, lfo::mode, static_cast<float>(lfo::trg));
    set(p, 0, lfo::phase, 0.75f);
    const auto x = lfoTrace(p, 75); // 100 ms : rampe de 0,75 a 0,85
    CHECK(x[3] == Approx(0.79f).margin(0.03));
}

TEST_CASE("le fondu : negatif le LFO arrive, positif il s'eteint")
{
    Patch p = testing::singleSine();
    setHz(p, 0, 0.0f); // carre a l'arret : le LFO vaut 1, le fondu seul s'entend
    set(p, 0, lfo::shape, static_cast<float>(lfo::square));
    set(p, 0, lfo::mode, static_cast<float>(lfo::trg));
    set(p, 0, lfo::fade, -0.2f); // 0,2 x 0,2 x 10 = 0,4 s
    const auto in = lfoTrace(p, 600); // 800 ms
    CHECK(in[1] < 0.56f);                         // niveau 0,5 + 0,5 x presque 0
    CHECK(in[20] == Approx(0.75f).margin(0.03));  // 200 ms : mi-fondu
    CHECK(in[60] == Approx(1.0f).margin(0.03));

    set(p, 0, lfo::fade, 0.2f);
    const auto out = lfoTrace(p, 600);
    CHECK(out[1] > 0.94f);
    CHECK(out[20] == Approx(0.75f).margin(0.03));
    CHECK(out[60] == Approx(0.5f).margin(0.03));
}

#include "engine/Mod.h"

#include "Helpers.h"
#include "engine/Patch.h"
#include "engine/Voice.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string_view>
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

namespace
{
    // LFO sur la base fixe, multiplicateur x2k : speed x 8 Hz.
    void setAudioHz(Patch& p, int l, float speed)
    {
        p.params[static_cast<std::size_t>(param::ofLfo(l, lfo::speed))] = speed;
        p.params[static_cast<std::size_t>(param::ofLfo(l, lfo::mult))] = static_cast<float>(lfo::multCount - 1);
        p.params[static_cast<std::size_t>(param::ofLfo(l, lfo::mode))] = static_cast<float>(lfo::trg);
    }

    Controls blockOnly()
    {
        Controls c;
        c.fastLfoHz = 1.0e9; // jamais par echantillon
        return c;
    }

    Controls everySample()
    {
        Controls c;
        c.fastLfoHz = 0.0; // toujours par echantillon
        return c;
    }

    float maxDiff(const std::vector<float>& a, const std::vector<float>& b)
    {
        float d = 0.0f;
        for (std::size_t i = 0; i < a.size(); ++i)
            d = std::max(d, std::abs(a[i] - b[i]));
        return d;
    }
}

TEST_CASE("un LFO a 200 Hz vers le niveau module en amplitude, a l'echantillon")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
    setAudioHz(p, 0, 25.0f); // 200 Hz
    route(p, 0, source::lfo1, param::ofOp(0, op::level), 0.5f);
    const auto x = play(p, 750);

    // niveau = 0,5 + 0,5 x sin : porteuse a 0,5, deux bandes laterales a 0,25.
    const float full = 0.8f * 0.7071f;
    CHECK(testing::tone(x, 440.0, sampleRate, 4800) == Approx(0.5f * full).margin(0.01));
    CHECK(testing::tone(x, 240.0, sampleRate, 4800) == Approx(0.25f * full).margin(0.01));
    CHECK(testing::tone(x, 640.0, sampleRate, 4800) == Approx(0.25f * full).margin(0.01));

    // Par bloc (750 valeurs par seconde), la meme route ne rend pas ces bandes.
    const auto coarse = play(p, 750, blockOnly());
    CHECK(testing::tone(coarse, 640.0, sampleRate, 4800) < 0.22f * full);
}

TEST_CASE("un LFO a 200 Hz vers voice.pitch module en frequence")
{
    Patch p = testing::singleSine();
    setAudioHz(p, 0, 25.0f);
    route(p, 0, source::lfo1, param::voicePitch, 0.05f); // +-2,4 demi-tons
    const auto x = play(p, 750);
    // La route regle des demi-tons : la frequence suit 2^(a sin), dont la
    // moyenne depasse 1 (1 + a^2 / 4, a = 2,4 / 12 x ln 2). La porteuse monte
    // donc un peu, de 440 a 442,1 Hz, et porte deux bandes a +-200 Hz.
    const double a = 2.4 / 12.0 * 0.693147;
    const double carrier = 440.0 * (1.0 + a * a / 4.0);
    const float low = testing::tone(x, carrier - 200.0, sampleRate, 4800);
    const float high = testing::tone(x, carrier + 200.0, sampleRate, 4800);
    CHECK(testing::tone(x, carrier, sampleRate, 4800) > 0.5f);
    CHECK(low > 0.05f);
    CHECK(high > 0.05f);
    CHECK(low == Approx(high).epsilon(0.25));
}

TEST_CASE("ratio, detune et amp.level suivent aussi le LFO a l'echantillon")
{
    // La position de table est calculee de la meme facon, mais sans effet
    // tant que les tables d'usine n'ont qu'un cycle.
    for (const int dest : {param::ofOp(0, op::ratio), param::ofOp(0, op::detune), param::ampLevel})
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ampLevel)] = 0.5f;
        setAudioHz(p, 0, 25.0f);
        route(p, 0, source::lfo1, dest, dest == param::ofOp(0, op::ratio) ? 0.005f : 0.4f);
        const auto x = play(p, 750);
        const auto coarse = play(p, 750, blockOnly());
        INFO("destination " << dest);
        CHECK(maxDiff(x, coarse) > 0.01f);
        CHECK(testing::tone(x, 640.0, sampleRate, 4800) > 0.01f);
    }
}

TEST_CASE("un LFO lent rend presque la meme chose par echantillon et par bloc")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
    setHz(p, 0, 40.0f); // 5 Hz
    p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::mode))] = static_cast<float>(lfo::trg);
    route(p, 0, source::lfo1, param::ofOp(0, op::level), 0.5f);
    route(p, 1, source::lfo1, param::voicePitch, 0.01f);
    CHECK(maxDiff(play(p, 750, everySample()), play(p, 750, blockOnly())) < 0.05f);
    // 5 Hz est sous le seuil d'usine de 20 Hz : par bloc sans rien demander.
    CHECK(maxDiff(play(p, 750), play(p, 750, blockOnly())) == 0.0f);
}

TEST_CASE("le seuil fastLfoHz laisse par bloc les LFO plus lents que lui")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
    setAudioHz(p, 0, 25.0f); // 200 Hz
    route(p, 0, source::lfo1, param::ofOp(0, op::level), 0.5f);
    Controls below;
    below.fastLfoHz = 100.0;
    Controls above;
    above.fastLfoHz = 300.0;
    CHECK(maxDiff(play(p, 200, below), play(p, 200)) == 0.0f);
    CHECK(maxDiff(play(p, 200, above), play(p, 200, blockOnly())) == 0.0f);
}

TEST_CASE("ONE a vitesse audio : un cycle a l'echantillon pres, puis l'arret")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::level))] = 0.5f;
    setAudioHz(p, 0, 25.0f); // un cycle = 240 echantillons
    p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::mode))] = static_cast<float>(lfo::one);
    p.params[static_cast<std::size_t>(param::ofLfo(0, lfo::shape))] = static_cast<float>(lfo::square);
    route(p, 0, source::lfo1, param::ofOp(0, op::level), 0.5f);
    const auto x = play(p, 20);
    // Carre : niveau 1 pendant 120 echantillons, 0 pendant 120, puis l'arret
    // sur la fin du cycle (niveau 0).
    float on = 0.0f;
    float off = 0.0f;
    float after = 0.0f;
    for (std::size_t i = 0; i < 120; ++i)
        on = std::max(on, std::abs(x[i]));
    for (std::size_t i = 122; i < x.size(); ++i)
        (i < 240 ? off : after) = std::max(i < 240 ? off : after, std::abs(x[i]));
    CHECK(on > 0.4f);
    CHECK(off < 1.0e-4f);
    CHECK(after < 1.0e-4f);
}

TEST_CASE("opN.pitch transpose un operateur seul, en demi-tons")
{
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::ofOp(0, op::pitch))] = 12.0f;
    const auto x = play(p, 150);
    CHECK(testing::tone(x, 880.0, sampleRate, 960) > 0.3f);
    CHECK(testing::tone(x, 440.0, sampleRate, 960) < 0.01f);
}

TEST_CASE("un LFO a pas tient chaque pas le meme temps et rend les demi-tons justes")
{
    // 1 Hz, relance a la note : 4 pas de 250 ms. Route de profondeur 0,5
    // vers voice.pitch (plage 48) : pas / 24 x 0,5 x 48 = le pas en demi-tons.
    Patch p = testing::singleSine();
    setHz(p, 0, 8.0f);
    set(p, 0, lfo::shape, static_cast<float>(lfo::step));
    set(p, 0, lfo::mode, static_cast<float>(lfo::trg));
    p.steps[0].count = 4;
    p.steps[0].values = {0.0f, 12.0f / lfo::stepSpan, -12.0f / lfo::stepSpan, 7.0f / lfo::stepSpan};
    route(p, 0, source::lfo1, param::voicePitch, 0.5f);

    const auto x = play(p, 750); // 1 s
    const auto slice = [&](int step)
    {
        const auto from = x.begin() + step * 12000 + 1200; // 25 ms apres le debut du pas
        return std::vector<float>(from, from + 9600);
    };
    const double fifth = 440.0 * std::pow(2.0, 7.0 / 12.0);
    CHECK(testing::tone(slice(0), 440.0, sampleRate) > 0.3f);
    CHECK(testing::tone(slice(1), 880.0, sampleRate) > 0.3f);
    CHECK(testing::tone(slice(2), 220.0, sampleRate) > 0.3f);
    CHECK(testing::tone(slice(3), fifth, sampleRate) > 0.3f);
    CHECK(testing::tone(slice(1), 440.0, sampleRate) < 0.02f);
}

TEST_CASE("un LFO a pas vers opN.pitch sequence un operateur sans toucher aux autres")
{
    Patch p = defaultPatch();
    p.matrices.slots[0].state.out = {1.0f, 1.0f, 0.0f, 0.0f};
    setHz(p, 0, 8.0f);
    set(p, 0, lfo::shape, static_cast<float>(lfo::step));
    set(p, 0, lfo::mode, static_cast<float>(lfo::trg));
    p.steps[0].count = 2;
    p.steps[0].values = {12.0f / lfo::stepSpan, 0.0f};
    route(p, 0, source::lfo1, param::ofOp(1, op::pitch), 0.5f);

    const auto x = play(p, 300);
    const std::vector<float> first(x.begin() + 2400, x.begin() + 21600); // premier pas : OP 2 a l'octave
    CHECK(testing::tone(first, 880.0, sampleRate) > 0.2f);
    CHECK(testing::tone(first, 440.0, sampleRate) > 0.2f); // OP 1 n'a pas bouge
}

TEST_CASE("la forme a pas sans liste rend zero")
{
    Patch p = testing::singleSine();
    setHz(p, 0, 8.0f);
    set(p, 0, lfo::shape, static_cast<float>(lfo::step));
    route(p, 0, source::lfo1, param::voicePitch, 0.5f);
    CHECK(testing::tone(play(p, 150), 440.0, sampleRate, 960) > 0.3f);
}

TEST_CASE("destinations : les reglages continus par module, sans les durees d'enveloppe", "[mod][route]")
{
    const auto& groups = destGroups();
    REQUIRE(groups.size() == 22);
    CHECK(groups.front().name == "OP1");
    CHECK(groups[4].name == "SRC");
    CHECK(groups.back().name == "ACCENT");
    const auto& table = paramTable();
    std::size_t offered = 0;
    for (std::size_t g = 0; g < groups.size(); ++g)
    {
        CHECK(!groups[g].ids.empty());
        CHECK(std::is_sorted(groups[g].ids.begin(), groups[g].ids.end()));
        for (const int id : groups[g].ids)
        {
            const auto& info = table[static_cast<std::size_t>(id)];
            CHECK(info.continuous);
            CHECK(destGroupOf(id) == static_cast<int>(g));
            const std::string_view name = info.name;
            for (const std::string_view tail : {std::string_view(".attack"), std::string_view(".decay"), std::string_view(".release")})
                CHECK(name.substr(name.size() - std::min(name.size(), tail.size())) != tail);
        }
        offered += groups[g].ids.size();
    }
    // Tout reglage continu est propose, sauf les durees : 3 par operateur, par
    // enveloppe libre et pour l'ampli, soit 3 x (4 + 3 + 1) = 24,
    // plus le retard de l'enveloppe 1 (env1.delay, slice 24.D) : 25.
    std::size_t continuous = 0;
    for (const auto& info : table)
        continuous += info.continuous ? 1 : 0;
    CHECK(offered == continuous - 25);
    CHECK(destGroupOf(param::env1Delay) == destGroupOf(param::ofEnv(0, env::sustain))); // non propose, mais de son module
    // 13 reglages continus par operateur, moins 3 durees.
    CHECK(groups[0].ids.size() == 10);
    CHECK(destGroupOf(param::ofFilter(1, flt::cutoff)) == 7);
    CHECK(groups[7].name == "FILTER2");
    CHECK(destGroupOf(param::ofRoute(5)) == destGroupOf(param::ofRoute(31)));
    CHECK(destGroupOf(param::ampAttack) == destGroupOf(param::ampLevel)); // non propose, mais de son module
    CHECK(destGroupOf(param::filterRouting) == -1);
    // Le pied / largeur de la voix se regle en page 2 de FILTER1 (slice 24).
    CHECK(destGroupOf(param::filterBase) == destGroupOf(param::ofFilter(0, flt::cutoff)));
    CHECK(destGroupOf(param::filterWidth) == destGroupOf(param::ofFilter(0, flt::cutoff)));
    CHECK(destGroupOf(-1) == -1);
    CHECK(destGroupOf(param::count) == -1);
}

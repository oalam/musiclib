#include "engine/Bus.h"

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
    // Une impulsion a l'echantillon 0, puis du silence ; rend le canal gauche.
    std::vector<float> impulse(FxBus& fxBus, const BusParams& params, float toDelay, float toReverb, int frames, double tempo = 120.0,
                               int sendUntil = 1 << 30)
    {
        std::vector<float> out;
        for (int n = 0; n < frames; ++n)
        {
            float l = n == 0 ? 1.0f : 0.0f;
            float r = l;
            const float d = n < sendUntil ? toDelay : 0.0f;
            const float v = n < sendUntil ? toReverb : 0.0f;
            fxBus.process(&l, &r, &d, &v, 1, params, tempo);
            out.push_back(l);
        }
        return out;
    }

    float peak(const std::vector<float>& x, std::size_t from, std::size_t to)
    {
        float p = 0.0f;
        for (std::size_t i = from; i < to && i < x.size(); ++i)
            p = std::max(p, std::abs(x[i]));
        return p;
    }

    void put(Patch& p, int c, efx::Type type, float value)
    {
        p.params[static_cast<std::size_t>(param::ofFx(c, efx::type))] = static_cast<float>(type);
        p.params[static_cast<std::size_t>(param::ofFx(c, efx::value))] = value;
    }
}

TEST_CASE("bus : envois a zero, le signal sort intact et le bus reste eteint", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    const BusParams params = defaultBus();
    const std::array<float, 64> zero{};
    std::array<float, 64> l{};
    std::array<float, 64> r{};
    for (std::size_t i = 0; i < l.size(); ++i)
        l[i] = r[i] = 0.01f * static_cast<float>(i) - 0.3f;
    const auto before = l;
    fxBus.process(l.data(), r.data(), zero.data(), zero.data(), 64, params, 120.0);
    REQUIRE(l == before);
    REQUIRE(r == before);
    REQUIRE_FALSE(fxBus.ringing());
}

TEST_CASE("bus : le delay repete sur le temps regle, au tempo donne", "[bus]")
{
    // 120 BPM : une noire = 24 000 echantillons ; 3/16 de mesure = 18 000, 1/8 = 12 000.
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    BusParams params = defaultBus();
    auto out = impulse(fxBus, params, 1.0f, 0.0f, 40000);
    REQUIRE(out[0] == 1.0f);
    REQUIRE(peak(out, 1, 17990) < 1.0e-4f);
    REQUIRE(peak(out, 17990, 18010) > 0.5f);
    REQUIRE(peak(out, 35990, 36010) > 0.02f); // second echo : reinjection a 50 %, coloree
    REQUIRE(peak(out, 35990, 36010) < 0.5f);

    fxBus.prepare(sampleRate);
    params[bus::delayTime] = 1.0f; // 1/8
    out = impulse(fxBus, params, 1.0f, 0.0f, 20000);
    REQUIRE(peak(out, 11990, 12010) > 0.5f);

    // 160 BPM : 1/8 = 9 000 echantillons.
    fxBus.prepare(sampleRate);
    out = impulse(fxBus, params, 1.0f, 0.0f, 20000, 160.0);
    REQUIRE(peak(out, 8990, 9010) > 0.5f);
    REQUIRE(peak(out, 11990, 12010) < 1.0e-3f);
}

TEST_CASE("bus : l'envoi dose l'entree du delay, la queue finit envoi ferme", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    BusParams params = defaultBus();
    params[bus::delayFeedback] = 0.8f;
    // L'envoi se ferme juste apres l'impulsion : les echos sonnent encore.
    const auto out = impulse(fxBus, params, 0.5f, 0.0f, 60000, 120.0, 100);
    REQUIRE(peak(out, 17990, 18010) == Approx(0.5f).margin(0.05f));
    REQUIRE(peak(out, 35990, 36010) > 0.1f);
    REQUIRE(peak(out, 53990, 54010) > 0.05f);
    REQUIRE(fxBus.ringing());
}

TEST_CASE("bus : queue finie et envois fermes, le bus s'eteint", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    BusParams params = defaultBus();
    params[bus::delayFeedback] = 0.0f;
    params[bus::reverbTime] = 0.3f;
    impulse(fxBus, params, 1.0f, 1.0f, 100, 120.0);
    REQUIRE(fxBus.ringing());
    impulse(fxBus, params, 0.0f, 0.0f, 20 * 48000, 120.0);
    REQUIRE_FALSE(fxBus.ringing());
}

TEST_CASE("bus : la reverbe sonne apres l'impulsion, plus longtemps si sa duree monte", "[bus]")
{
    auto late = [](float seconds)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        BusParams params = defaultBus();
        params[bus::reverbTime] = seconds;
        const auto out = impulse(fxBus, params, 0.0f, 1.0f, 48000);
        return peak(out, 43200, 48000);
    };
    REQUIRE(late(3.0f) > 1.0e-4f);
    REQUIRE(late(0.5f) < 0.1f * late(3.0f));
    REQUIRE(late(8.0f) > 1.5f * late(3.0f));
}

TEST_CASE("bus : la duree de la reverbe glisse en jeu", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    BusParams params = defaultBus();
    impulse(fxBus, params, 0.0f, 1.0f, 12000);
    const auto kept = impulse(fxBus, params, 0.0f, 1.0f, 24000); // (seconde impulsion comprise)
    fxBus.prepare(sampleRate);
    impulse(fxBus, params, 0.0f, 1.0f, 12000);
    params[bus::reverbTime] = 0.3f;
    const auto cut = impulse(fxBus, params, 0.0f, 1.0f, 24000);
    REQUIRE(peak(cut, 19200, 24000) < 0.2f * peak(kept, 19200, 24000));
}

TEST_CASE("bus : les echos du delay passent dans la reverbe", "[bus]")
{
    // L'impulsion n'est envoyee qu'au delay (l'envoi REV s'ouvre apres elle) :
    // ce qui sonne entre les echos vient des echos reverberes.
    auto between = [](float toReverb)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        const BusParams params = defaultBus();
        std::vector<float> out;
        for (int n = 0; n < 30000; ++n)
        {
            float l = n == 0 ? 1.0f : 0.0f;
            float r = l;
            const float d = 1.0f;
            const float v = n < 100 ? 0.0f : toReverb;
            fxBus.process(&l, &r, &d, &v, 1, params, 120.0);
            out.push_back(l);
        }
        return peak(out, 19000, 30000);
    };
    REQUIRE(between(0.0f) < 1.0e-4f);
    REQUIRE(between(1.0f) > 1.0e-3f);
}

TEST_CASE("bus : le coupe-bas allege ce qui entre dans le delay", "[bus]")
{
    auto echo = [](float hz)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        BusParams params = defaultBus();
        params[bus::lowCut] = hz;
        std::vector<float> out;
        const float d = 1.0f;
        const float v = 0.0f;
        for (int n = 0; n < 36000; ++n)
        {
            // 60 Hz pendant 18 000 echantillons, puis silence : on lit l'echo seul.
            float l = n < 18000 ? 0.5f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 60.0 * n / sampleRate)) : 0.0f;
            float r = l;
            fxBus.process(&l, &r, &d, &v, 1, params, 120.0);
            if (n >= 18000)
                out.push_back(l);
        }
        return testing::rms(out);
    };
    REQUIRE(echo(400.0f) < 0.1f * echo(0.0f));
}

TEST_CASE("bus : RISE monte les echos d'un tour a l'autre", "[bus]")
{
    auto second = [](float rise)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        BusParams params = defaultBus();
        params[bus::delayRise] = rise;
        params[bus::delayFeedback] = 0.9f;
        std::vector<float> out;
        const float d = 1.0f;
        const float v = 0.0f;
        for (int n = 0; n < 54000; ++n)
        {
            float l = n < 12000 ? 0.5f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 440.0 * n / sampleRate)) : 0.0f;
            float r = l;
            fxBus.process(&l, &r, &d, &v, 1, params, 120.0);
            if (n >= 38000 && n < 46000) // dans le second echo
                out.push_back(l);
        }
        return std::pair<float, float>{testing::tone(out, 440.0, sampleRate), testing::tone(out, 880.0, sampleRate)};
    };
    const auto flat = second(0.0f);
    const auto up = second(12.0f);
    REQUIRE(flat.first > 10.0f * flat.second);
    REQUIRE(up.second > 3.0f * up.first);
}

TEST_CASE("bus : les reglages se trouvent par leur nom", "[bus]")
{
    REQUIRE(busTable().size() == bus::count);
    REQUIRE(findBusParam("delay.time") == bus::delayTime);
    REQUIRE(findBusParam("reverb.time") == bus::reverbTime);
    REQUIRE(findBusParam("inconnu") == -1);
    REQUIRE(defaultBus()[bus::delayTime] == 2.0f); // 3/16
    REQUIRE(defaultBus()[bus::reverbTime] == 3.0f);
}

TEST_CASE("synth : la queue du bus sonne apres la derniere note", "[bus][synth]")
{
    auto tail = [](bool sends)
    {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[param::ampRelease] = 0.01f;
        if (sends)
        {
            put(p, 0, efx::dly, 0.6f);
            put(p, 1, efx::rev, 0.5f);
        }
        synth.loadPatch(p);
        synth.noteOn(57, 0.8f);
        testing::run(synth, 150); // 0,2 s
        synth.noteOff(57);
        testing::run(synth, 150); // la note finit
        const auto out = testing::run(synth, 375); // 0,5 s de queue
        return std::pair<float, bool>{testing::rms(out), synth.busRinging()};
    };
    const auto dry = tail(false);
    const auto wet = tail(true);
    REQUIRE(dry.first < 1.0e-5f);
    REQUIRE_FALSE(dry.second);
    REQUIRE(wet.first > 1.0e-3f);
    REQUIRE(wet.second);
}

TEST_CASE("synth : la case des envois ne change rien au son", "[bus][synth]")
{
    auto render = [](int dlyCase, int lofiCase)
    {
        Synth synth;
        Patch p = testing::singleSine();
        put(p, dlyCase, efx::dly, 0.5f);
        put(p, lofiCase, efx::lofi, 0.5f);
        synth.loadPatch(p);
        synth.noteOn(57, 0.8f);
        return testing::run(synth, 400);
    };
    REQUIRE(render(0, 1) == render(7, 1));
}

TEST_CASE("synth : les reglages du bus sont au moteur, un patch les pose par son objet bus", "[bus][synth][patch]")
{
    Synth synth;
    REQUIRE(synth.bus(bus::reverbTime) == 3.0f);
    synth.setBus(bus::reverbTime, 100.0f);
    REQUIRE(synth.bus(bus::reverbTime) == 12.0f); // borne a la plage
    synth.loadPatch(defaultPatch());              // sans objet "bus" : le moteur garde les siens
    REQUIRE(synth.bus(bus::reverbTime) == 12.0f);

    const Patch p = parsePatch(R"({"bus": {"delay.time": "1/8", "delay.feedback": 0.7, "delay.rise": 7, "lowcut": 200}})");
    REQUIRE(p.bus.has_value());
    synth.loadPatch(p);
    REQUIRE(synth.bus(bus::delayTime) == 1.0f);
    REQUIRE(synth.bus(bus::delayFeedback) == Approx(0.7f));
    REQUIRE(synth.bus(bus::delayRise) == 7.0f);
    REQUIRE(synth.bus(bus::lowCut) == 200.0f);
    REQUIRE(synth.bus(bus::reverbTime) == 3.0f); // absent de l'objet : valeur par defaut

    REQUIRE_FALSE(parsePatch("{}").bus.has_value());
    REQUIRE_THROWS_AS(parsePatch(R"({"bus": {"delay.speed": 1}})"), PatchError);
    REQUIRE_THROWS_AS(parsePatch(R"({"bus": {"delay.time": "1/3"}})"), PatchError);
    REQUIRE_THROWS_AS(parsePatch(R"({"bus": {"reverb.time": 40}})"), PatchError);
    REQUIRE_THROWS_AS(parsePatch(R"({"bus": 3})"), PatchError);
}

TEST_CASE("bus : overdrive a zero, la sortie ne change pas d'un bit", "[bus]")
{
    // ARBITRAGES.md, slice 22.A, proposition 3.
    FxBus fxBus;
    fxBus.prepare(48000.0);
    BusParams params = defaultBus();
    REQUIRE(params[bus::drive] == 0.0f);
    REQUIRE(findBusParam("drive") == bus::drive);
    const std::array<float, 64> none{};
    for (int block = 0; block < 20; ++block)
    {
        std::array<float, 64> l{}, r{};
        for (std::size_t i = 0; i < l.size(); ++i)
            l[i] = r[i] = 0.2f * std::sin(0.05f * static_cast<float>(block * 64 + static_cast<int>(i)));
        const auto was = l;
        fxBus.process(l.data(), r.data(), none.data(), none.data(), 64, params, 120.0);
        REQUIRE(l == was);
        REQUIRE(r == was);
    }
}

TEST_CASE("bus : l'overdrive sature la somme et reste borne", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(48000.0);
    BusParams params = defaultBus();
    params[bus::drive] = 0.8f;
    const std::array<float, 64> none{};
    float difference = 0.0f;
    float peak = 0.0f;
    for (int block = 0; block < 200; ++block)
    {
        std::array<float, 64> l{}, r{};
        for (std::size_t i = 0; i < l.size(); ++i)
            l[i] = r[i] = 0.2f * std::sin(0.05f * static_cast<float>(block * 64 + static_cast<int>(i)));
        const auto was = l;
        fxBus.process(l.data(), r.data(), none.data(), none.data(), 64, params, 120.0);
        for (std::size_t i = 0; i < l.size(); ++i)
        {
            REQUIRE(std::isfinite(l[i]));
            difference = std::max(difference, std::abs(l[i] - was[i]));
            peak = std::max(peak, std::abs(l[i]));
        }
    }
    REQUIRE(difference > 0.01f);
    REQUIRE(peak < 1.0f);
}

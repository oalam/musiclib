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
    params[bus::delayTime] = 16.0f; // 16 / 128 de mesure : 1/8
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

TEST_CASE("bus : l'envoi REV de la partie ne reverbere plus les echos", "[bus]")
{
    // L'impulsion n'est envoyee qu'au delay (l'envoi REV s'ouvre apres elle).
    // Depuis la slice 26.E, les echos ne vont a la reverbe que par
    // delay.reverb : avec l'envoi REV de la partie seul, rien entre les echos.
    auto between = [](float toReverb, float echoesToReverb = 0.0f)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        BusParams params = defaultBus();
        params[bus::delayReverb] = echoesToReverb;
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
    REQUIRE(between(1.0f) < 1.0e-4f);
    REQUIRE(between(0.0f, 1.0f) > 1.0e-3f);
}

TEST_CASE("bus 26.F : HPF de la reverbe allege ce qui y entre", "[bus]")
{
    auto tail = [](float hz)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        BusParams params = defaultBus();
        params[bus::reverbHpf] = hz;
        std::vector<float> out;
        const float d = 0.0f;
        const float v = 1.0f;
        for (int n = 0; n < 36000; ++n)
        {
            // 60 Hz pendant 18 000 echantillons, puis silence : on lit la queue seule.
            float l = n < 18000 ? 0.5f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 60.0 * n / sampleRate)) : 0.0f;
            float r = l;
            fxBus.process(&l, &r, &d, &v, 1, params, 120.0);
            if (n >= 18000)
                out.push_back(l);
        }
        return testing::rms(out);
    };
    REQUIRE(tail(400.0f) < 0.1f * tail(0.0f));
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
    REQUIRE(defaultBus()[bus::delayTime] == 24.0f); // 24 / 128 de mesure : 3/16
    REQUIRE(findBusParam("delay.ping") == bus::delayPing);
    REQUIRE(findBusParam("delay.volume") == bus::delayVolume);
    REQUIRE(defaultBus()[bus::delayReverb] == 0.0f); // les echos sortent secs
    REQUIRE(defaultBus()[bus::delayVolume] == 1.0f);
    REQUIRE(defaultBus()[bus::reverbTime] == 3.0f);
    REQUIRE(findBusParam("reverb.hpf") == bus::reverbHpf);
    REQUIRE(findBusParam("reverb.volume") == bus::reverbVolume);
    REQUIRE(findBusParam("lowcut") == -1); // lu dans un ancien patch seulement (slice 26.F)
    REQUIRE(defaultBus()[bus::reverbFreq] == 5000.0f);
    REQUIRE(defaultBus()[bus::reverbGain] == 0.0f);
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
    synth.loadPatch(defaultPatch());              // sans objet "bus" : retour aux defauts (slice 28.A)
    REQUIRE(synth.bus(bus::reverbTime) == 3.0f);

    const Patch p = parsePatch(R"({"bus": {"delay.time": "1/8", "delay.feedback": 0.7, "delay.rise": 7, "lowcut": 200}})");
    REQUIRE(p.bus.has_value());
    synth.loadPatch(p);
    REQUIRE(synth.bus(bus::delayTime) == 16.0f); // ancien nom du temps, lu en 128es
    REQUIRE((*parsePatch(R"({"bus": {"delay.time": 48, "delay.ping": "ON", "delay.lpf": 4000}})").bus)[bus::delayTime] == 48.0f);
    REQUIRE((*parsePatch(R"({"bus": {"delay.ping": "ON"}})").bus)[bus::delayPing] == 1.0f);
    REQUIRE_THROWS_AS(parsePatch(R"({"bus": {"delay.time": 0}})"), PatchError);
    REQUIRE_THROWS_AS(parsePatch(R"({"bus": {"delay.time": 129}})"), PatchError);
    REQUIRE(synth.bus(bus::delayFeedback) == Approx(0.7f));
    REQUIRE(synth.bus(bus::delayRise) == 7.0f);
    REQUIRE(synth.bus(bus::reverbHpf) == 200.0f); // ancien coupe-bas commun : les deux passe-haut (slice 26.F)
    REQUIRE(synth.bus(bus::delayHpf) == 200.0f);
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

// ---- Slice 26.E : la page delay des Elektron ---------------------------

namespace
{
    struct Stereo
    {
        std::vector<float> left, right;
    };

    // Un signal joue a gauche et a droite (zero au-dela de sa fin), envois constants.
    Stereo play(FxBus& fxBus, const BusParams& params, const std::vector<float>& inL, const std::vector<float>& inR, float toDelay, float toReverb,
                int frames, double tempo = 120.0)
    {
        Stereo out;
        for (int n = 0; n < frames; ++n)
        {
            const auto at = static_cast<std::size_t>(n);
            float l = at < inL.size() ? inL[at] : 0.0f;
            float r = at < inR.size() ? inR[at] : 0.0f;
            fxBus.process(&l, &r, &toDelay, &toReverb, 1, params, tempo);
            out.left.push_back(l);
            out.right.push_back(r);
        }
        return out;
    }

    std::vector<float> burst(double hz, int frames)
    {
        std::vector<float> x;
        for (int n = 0; n < frames; ++n)
            x.push_back(0.5f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * hz * n / sampleRate)));
        return x;
    }

    float rms(const std::vector<float>& x, std::size_t from, std::size_t to)
    {
        double sum = 0.0;
        for (std::size_t i = from; i < to; ++i)
            sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
        return static_cast<float>(std::sqrt(sum / static_cast<double>(to - from)));
    }
}

TEST_CASE("bus 26.E : le temps du delay se compte en 128es de mesure", "[bus]")
{
    // 120 BPM : une mesure = 2 s = 96 000 echantillons ; n / 128 de mesure = n x 750.
    FxBus fxBus;
    BusParams params = defaultBus();
    for (const int steps : {1, 12, 32, 128})
    {
        fxBus.prepare(sampleRate);
        params[bus::delayTime] = static_cast<float>(steps);
        const auto at = static_cast<std::size_t>(steps * 750);
        const auto out = impulse(fxBus, params, 1.0f, 0.0f, steps * 750 + 100);
        INFO("TIME " << steps);
        CHECK(peak(out, at - 5, at + 5) > 0.5f);
        CHECK(peak(out, 1, at - 20) < 1.0e-3f);
    }
    // Mesure plus longue que la ligne (40 BPM : 6 s) : le temps est borne a 4 s.
    fxBus.prepare(sampleRate);
    params[bus::delayTime] = 128.0f;
    const auto out = impulse(fxBus, params, 1.0f, 0.0f, 192100, 40.0);
    CHECK(peak(out, 191990, 192010) > 0.5f);
}

TEST_CASE("bus 26.E : X fait alterner les echos, gauche puis droite", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    BusParams params = defaultBus();
    params[bus::delayPing] = 1.0f;
    const std::vector<float> click{1.0f};
    const Stereo out = play(fxBus, params, click, click, 1.0f, 0.0f, 55000);
    // Echos a 18 000, 36 000, 54 000 : gauche, droite, gauche.
    CHECK(peak(out.left, 17990, 18010) > 0.5f);
    CHECK(peak(out.right, 17990, 18010) < 1.0e-4f);
    CHECK(peak(out.right, 35990, 36010) > 0.02f);
    CHECK(peak(out.left, 35990, 36010) < 1.0e-4f);
    CHECK(peak(out.left, 53990, 54010) > 0.002f);
    CHECK(peak(out.right, 53990, 54010) < 1.0e-4f);
}

TEST_CASE("bus 26.E : WID resserre ou ecarte le retour", "[bus]")
{
    // Un clic a gauche seulement : sans largeur, l'echo reste a gauche.
    FxBus fxBus;
    BusParams params = defaultBus();
    const std::vector<float> click{1.0f};
    const auto echo = [&](float width)
    {
        fxBus.prepare(sampleRate);
        params[bus::delayWidth] = width;
        const Stereo out = play(fxBus, params, click, {}, 1.0f, 0.0f, 18100);
        return std::pair<float, float>{peak(out.left, 17990, 18010), peak(out.right, 17990, 18010)};
    };
    const auto plain = echo(0.0f);
    CHECK(plain.first > 0.5f);
    CHECK(plain.second < 1.0e-5f);
    const auto mono = echo(-1.0f); // -1 : mono, la moitie de chaque cote
    CHECK(mono.first == Approx(0.5f * plain.first).epsilon(0.01));
    CHECK(mono.second == Approx(mono.first).epsilon(0.01));
    const auto wide = echo(1.0f); // +1 : les cotes doubles
    CHECK(wide.first == Approx(1.5f * plain.first).epsilon(0.01));
    CHECK(wide.second == Approx(0.5f * plain.first).epsilon(0.01));
}

TEST_CASE("bus 26.E : HPF et LPF filtrent dans la boucle, un peu plus a chaque tour", "[bus]")
{
    FxBus fxBus;
    BusParams params = defaultBus();
    params[bus::delayFeedback] = 0.9f;
    // Premier et deuxieme echo d'une salve de 100 ms, a 18 000 et 36 000.
    const auto echoes = [&](double hz)
    {
        fxBus.prepare(sampleRate);
        const auto x = burst(hz, 4800);
        const Stereo out = play(fxBus, params, x, x, 1.0f, 0.0f, 41000);
        return std::pair<float, float>{rms(out.left, 18500, 22500), rms(out.left, 36500, 40500)};
    };
    const auto lowOpen = echoes(100.0);
    params[bus::delayHpf] = 800.0f;
    const auto lowCut = echoes(100.0);
    CHECK(lowCut.first < 0.05f * lowOpen.first);   // 100 Hz sous un passe-haut 12 dB a 800 Hz : - 36 dB
    CHECK(lowCut.second < 0.05f * lowCut.first);   // le deuxieme tour repasse le filtre
    const auto midKept = echoes(4000.0);
    CHECK(midKept.first > 0.3f);                   // 4 kHz passe

    params[bus::delayHpf] = 0.0f;
    const auto highOpen = echoes(4000.0);
    params[bus::delayLpf] = 500.0f;
    const auto highCut = echoes(4000.0);
    CHECK(highCut.first < 0.05f * highOpen.first);
    const auto lowKept = echoes(100.0);
    CHECK(lowKept.first == Approx(lowOpen.first).epsilon(0.1));
}

TEST_CASE("bus 26.E : les echos ne vont a la reverbe que par REV du delay", "[bus]")
{
    FxBus fxBus;
    BusParams params = defaultBus();
    const std::vector<float> click{1.0f};
    // Envoi REV de la partie ferme. Entre le premier et le deuxieme echo, de 19 000 a 35 000.
    const auto between = [&](float echoesToReverb, float volume)
    {
        fxBus.prepare(sampleRate);
        params[bus::delayReverb] = echoesToReverb;
        params[bus::delayVolume] = volume;
        const Stereo out = play(fxBus, params, click, click, 1.0f, 0.0f, 36000);
        return std::pair<float, float>{peak(out.left, 19000, 35000), peak(out.left, 17990, 18010)};
    };
    const auto dry = between(0.0f, 1.0f);
    CHECK(dry.first < 1.0e-4f); // defaut : echos secs, rien entre eux
    CHECK(dry.second > 0.5f);
    const auto wet = between(0.8f, 1.0f);
    CHECK(wet.first > 1.0e-3f); // la queue de la reverbe sonne entre les echos
    const auto reverbOnly = between(0.8f, 0.0f);
    CHECK(reverbOnly.first > 1.0e-3f); // VOL a 0 : l'envoi est pris avant le niveau du retour

    // Les deux envois de la partie ouverts, REV du delay a 0 : la reverbe
    // recoit la partie seule, la meme qu'avec l'envoi DLY ferme.
    params[bus::delayReverb] = 0.0f;
    params[bus::delayVolume] = 0.0f;
    fxBus.prepare(sampleRate);
    const Stereo both = play(fxBus, params, click, click, 1.0f, 0.5f, 30000);
    fxBus.prepare(sampleRate);
    const Stereo reverbAlone = play(fxBus, params, click, click, 0.0f, 0.5f, 30000);
    CHECK(both.left == reverbAlone.left);
}

TEST_CASE("bus 26.E : VOL dose le retour, le bus s'eteint encore", "[bus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    BusParams params = defaultBus();
    params[bus::delayVolume] = 0.5f;
    params[bus::delayReverb] = 0.5f;
    params[bus::reverbTime] = 0.3f;
    params[bus::delayFeedback] = 0.2f;
    auto out = impulse(fxBus, params, 1.0f, 0.0f, 18100);
    fxBus.prepare(sampleRate);
    params[bus::delayVolume] = 1.0f;
    params[bus::delayReverb] = 0.0f;
    const auto full = impulse(fxBus, params, 1.0f, 0.0f, 18100);
    CHECK(peak(out, 17990, 18000) == Approx(0.5f * peak(full, 17990, 18000)).epsilon(0.02));

    // Envoi ferme apres l'impulsion : echos et reverbe finissent, le bus s'eteint.
    fxBus.prepare(sampleRate);
    params[bus::delayReverb] = 0.5f;
    impulse(fxBus, params, 1.0f, 0.0f, 20 * 48000, 120.0, 1);
    CHECK_FALSE(fxBus.ringing());
}

namespace
{
    // Retour de la reverbe a une impulsion (envoi REV a fond), canal gauche.
    std::vector<float> reverbOf(const BusParams& params, int frames = 48000)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        return impulse(fxBus, params, 0.0f, 1.0f, frames);
    }

    // Part des aigus : energie de la difference d'un echantillon au suivant sur
    // celle du signal, de 0 (grave seul) a 4 (alternance pure).
    float brightness(const std::vector<float>& x, std::size_t from, std::size_t to)
    {
        double diff = 0.0, sum = 0.0;
        for (std::size_t i = from + 1; i < to && i < x.size(); ++i)
        {
            diff += static_cast<double>(x[i] - x[i - 1]) * static_cast<double>(x[i] - x[i - 1]);
            sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
        }
        return static_cast<float>(diff / std::max(sum, 1.0e-30));
    }
}

TEST_CASE("bus 26.F : PRE retarde la reverbe, sans la changer", "[bus]")
{
    BusParams params = defaultBus();
    const auto direct = reverbOf(params, 24000);
    params[bus::reverbPre] = 100.0f; // 100 ms : 4 800 echantillons
    const auto late = reverbOf(params, 24000);
    CHECK(peak(direct, 1, 4800) > 1.0e-3f);
    CHECK(peak(late, 1, 4800) == 0.0f);
    for (std::size_t n = 1; n + 4800 < late.size(); n += 97)
        CHECK(late[n + 4800] == direct[n]);
}

TEST_CASE("bus 26.F : FREQ et GAIN reglent l'amorti des aigus de la queue", "[bus]")
{
    BusParams params = defaultBus();
    const float origin = brightness(reverbOf(params), 24000, 48000);
    params[bus::reverbGain] = 1.0f; // la queue garde ses aigus
    const float open = brightness(reverbOf(params), 24000, 48000);
    params[bus::reverbGain] = 0.0f;
    params[bus::reverbFreq] = 800.0f; // l'amorti descend
    const float dark = brightness(reverbOf(params), 24000, 48000);
    CHECK(open > 3.0f * origin);
    CHECK(dark < 0.3f * origin);
    // GAIN a 1 : FREQ ne compte plus, et la queue reste bornee.
    params[bus::reverbGain] = 1.0f;
    const auto flat = reverbOf(params, 96000);
    CHECK(brightness(flat, 24000, 48000) == Approx(open).epsilon(0.01));
    CHECK(peak(flat, 90000, 96000) < peak(flat, 20000, 26000));
}

TEST_CASE("bus 26.F : LPF de la reverbe assombrit ce qui y entre", "[bus]")
{
    BusParams params = defaultBus();
    const float origin = brightness(reverbOf(params, 12000), 2000, 12000);
    params[bus::reverbLpf] = 500.0f;
    CHECK(brightness(reverbOf(params, 12000), 2000, 12000) < 0.2f * origin);
}

TEST_CASE("bus 26.F : VOL dose le retour de la reverbe", "[bus]")
{
    BusParams params = defaultBus();
    REQUIRE(params[bus::reverbVolume] == fx::Reverb::returnLevel);
    const auto origin = reverbOf(params, 12000);
    params[bus::reverbVolume] = 2.0f * fx::Reverb::returnLevel;
    const auto twice = reverbOf(params, 12000);
    CHECK(peak(twice, 1, 12000) == Approx(2.0f * peak(origin, 1, 12000)).epsilon(0.001));
    params[bus::reverbVolume] = 0.0f;
    CHECK(peak(reverbOf(params, 12000), 1, 12000) == 0.0f);
}

TEST_CASE("bus 26.F : l'ancien coupe-bas commun pose les deux passe-haut", "[bus][patch]")
{
    const Patch old = parsePatch(R"({"bus": {"lowcut": 200}})");
    REQUIRE(old.bus.has_value());
    CHECK((*old.bus)[bus::delayHpf] == 200.0f);
    CHECK((*old.bus)[bus::reverbHpf] == 200.0f);
    // Celui que le patch cite lui-meme l'emporte.
    const Patch both = parsePatch(R"({"bus": {"delay.hpf": 500, "lowcut": 200}})");
    CHECK((*both.bus)[bus::delayHpf] == 500.0f);
    CHECK((*both.bus)[bus::reverbHpf] == 200.0f);
    CHECK_THROWS_AS(parsePatch(R"({"bus": {"lowcut": 1500}})"), PatchError);
    CHECK_THROWS_AS(parsePatch(R"({"bus": {"lowcut": "ON"}})"), PatchError);

    // Sauver : la ligne « lowcut » part, les deux noms nouveaux sont ecrits.
    const std::string text = R"({ "name": "b", "bus": { "lowcut": 200, "reverb.time": 5 } })";
    const std::string out = updatePatchJson(text, parsePatch(text));
    CHECK(out.find("lowcut") == std::string::npos);
    CHECK(out.find("\"delay.hpf\": 200") != std::string::npos);
    CHECK(out.find("\"reverb.hpf\": 200") != std::string::npos);
    CHECK(out.find("\"reverb.time\": 5") != std::string::npos);
    BusParams expected = *old.bus;
    expected[bus::reverbTime] = 5.0f;
    CHECK(*parsePatch(out).bus == expected);
    CHECK(updatePatchJson(out, parsePatch(out)) == out); // rejouable
}

namespace
{
    // Un son tenu (hz, mono) envoye au chorus seul ; rend les voix (sortie
    // moins le son direct), gauche et droite, sur la fin du rendu.
    struct Voices
    {
        std::vector<float> left, right;
    };
    Voices chorusOf(const BusParams& params, double hz = 440.0, int frames = 24000, float toDelay = 0.0f, float toReverb = 0.0f, int sendUntil = 1 << 30)
    {
        FxBus fxBus;
        fxBus.prepare(sampleRate);
        Voices out;
        for (int n = 0; n < frames; ++n)
        {
            const float dry = n < sendUntil ? 0.5f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * hz * n / sampleRate)) : 0.0f;
            float l = dry;
            float r = dry;
            const float c = n < sendUntil ? 1.0f : 0.0f;
            fxBus.process(&l, &r, &toDelay, &toReverb, 1, params, 120.0, &c);
            out.left.push_back(l - dry);
            out.right.push_back(r - dry);
        }
        return out;
    }
}

TEST_CASE("bus 26.G : sans envoi au chorus, rien ne change ; avec, les voix elargissent", "[bus][chorus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    const float zero = 0.0f;
    float l = 0.25f;
    float r = -0.5f;
    fxBus.process(&l, &r, &zero, &zero, 1, defaultBus(), 120.0, &zero);
    CHECK(l == 0.25f);
    CHECK(r == -0.5f);
    CHECK_FALSE(fxBus.ringing());

    const auto voices = chorusOf(defaultBus());
    CHECK(peak(voices.left, 12000, 24000) > 0.1f);
    CHECK(voices.left != voices.right);
}

TEST_CASE("bus 26.G : DEP ecarte les voix, WID les resserre, VOL les dose", "[bus][chorus]")
{
    BusParams params = defaultBus();
    params[bus::chorusDepth] = 0.0f; // les quatre voix lisent le meme retard
    auto flat = chorusOf(params);
    CHECK(flat.left == flat.right);
    params = defaultBus();
    params[bus::chorusWidth] = -1.0f;
    auto mono = chorusOf(params);
    for (std::size_t n = 12000; n < mono.left.size(); n += 101)
        CHECK(mono.left[n] == Approx(mono.right[n]).margin(1.0e-6));

    params = defaultBus();
    const auto origin = chorusOf(params);
    params[bus::chorusVolume] = 1.0f; // le defaut est 0,5
    const auto full = chorusOf(params);
    CHECK(peak(full.left, 12000, 24000) == Approx(2.0f * peak(origin.left, 12000, 24000)).epsilon(0.001));
    params[bus::chorusVolume] = 0.0f;
    CHECK(peak(chorusOf(params).left, 0, 24000) == 0.0f);
}

TEST_CASE("bus 26.G : HPF du chorus laisse le grave hors des voix", "[bus][chorus]")
{
    BusParams params = defaultBus(); // 150 Hz, 24 dB
    const float cut = testing::rms(chorusOf(params, 50.0).left);
    params[bus::chorusHpf] = 0.0f;
    const float open = testing::rms(chorusOf(params, 50.0).left);
    CHECK(cut < 0.05f * open); // 50 Hz, une octave et demie sous 150 Hz : -38 dB
}

TEST_CASE("bus 26.G : DEL et REV envoient les voix au delay et a la reverbe", "[bus][chorus]")
{
    // Son coupe a 6 000 echantillons ; on ecoute ce qui reste une demi-seconde plus tard.
    BusParams params = defaultBus();
    const auto dry = chorusOf(params, 440.0, 36000, 0.0f, 0.0f, 6000);
    CHECK(peak(dry.left, 9000, 36000) < 1.0e-6f); // la ligne du chorus fait 21 ms
    params[bus::chorusDelay] = 1.0f;
    const auto echoed = chorusOf(params, 440.0, 36000, 0.0f, 0.0f, 6000);
    CHECK(peak(echoed.left, 18000, 24000) > 0.01f); // un echo a 24 / 128 de mesure : 18 000 echantillons a 120 BPM
    params[bus::chorusDelay] = 0.0f;
    params[bus::chorusReverb] = 1.0f;
    const auto wet = chorusOf(params, 440.0, 36000, 0.0f, 0.0f, 6000);
    CHECK(peak(wet.left, 30000, 36000) > 1.0e-3f);
}

TEST_CASE("bus 26.G : envoi ferme, le chorus s'eteint", "[bus][chorus]")
{
    FxBus fxBus;
    fxBus.prepare(sampleRate);
    const BusParams params = defaultBus();
    const float zero = 0.0f;
    for (int n = 0; n < 5 * 48000; ++n)
    {
        float l = n < 4800 ? 0.5f : 0.0f;
        float r = l;
        const float c = n < 4800 ? 1.0f : 0.0f;
        fxBus.process(&l, &r, &zero, &zero, 1, params, 120.0, &c);
        if (n == 2400)
            CHECK(fxBus.ringing());
    }
    CHECK_FALSE(fxBus.ringing());
}

TEST_CASE("bus 26.G : l'ancienne vitesse du chorus de la partie va au bus", "[bus][chorus][patch]")
{
    const std::string text = R"({ "name": "c", "params": { "fx1.type": "CHOR", "fx1.value": 0.5, "fx.chor.rate": 1.5 },
        "routes": [ { "source": "macro3", "dest": "fx.chor.rate", "depth": 0.15 },
                    { "source": "macro1", "dest": "fx1.value", "depth": 0.2 } ] })";
    const Patch p = parsePatch(text);
    REQUIRE(p.bus.has_value());
    CHECK((*p.bus)[bus::chorusSpeed] == 1.5f);
    CHECK(p.params[param::fxChorRate] == paramTable()[param::fxChorRate].def);
    CHECK(p.routes[0].source == source::macro1); // la route vers la vitesse est retiree
    CHECK(p.routes[1].source == source::none);
    // Au defaut, pas d'objet "bus" cree ; un chorus.speed deja ecrit l'emporte.
    CHECK_FALSE(parsePatch(R"({ "params": { "fx1.type": "CHOR" } })").bus.has_value());
    CHECK((*parsePatch(R"({ "params": { "fx.chor.rate": 1.5 }, "bus": { "chorus.speed": 3 } })").bus)[bus::chorusSpeed] == 3.0f);
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "fx.chor.rate": 50 } })"), PatchError);

    const std::string saved = updatePatchJson(text, p);
    CHECK(saved.find("fx.chor.rate") == std::string::npos);
    CHECK(saved.find("\"chorus.speed\": 1.5") != std::string::npos);
    CHECK(parsePatch(saved).bus == p.bus);
    CHECK(updatePatchJson(saved, parsePatch(saved)) == saved); // rejouable
}

TEST_CASE("synth 26.G : la case CHOR envoie la partie au chorus du bus", "[bus][chorus][synth]")
{
    auto render = [](bool chorus)
    {
        Synth synth;
        Patch p = testing::singleSine();
        if (chorus)
            put(p, 3, efx::chor, 0.8f);
        synth.loadPatch(p);
        synth.noteOn(57, 0.8f);
        std::vector<float> left, right;
        std::array<float, 64> l{}, r{};
        for (int b = 0; b < 200; ++b)
        {
            synth.process(l.data(), r.data(), 64);
            left.insert(left.end(), l.begin(), l.end());
            right.insert(right.end(), r.begin(), r.end());
        }
        return std::pair{left, right};
    };
    const auto dry = render(false);
    const auto wide = render(true);
    CHECK(dry.first == dry.second);   // le patch par defaut est au centre
    CHECK(wide.first != wide.second); // les voix du chorus different a gauche et a droite
    CHECK(wide.first != dry.first);
}

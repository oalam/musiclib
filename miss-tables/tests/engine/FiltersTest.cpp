#include "engine/Filters.h"

#include "engine/Params.h"
#include "engine/Patch.h"
#include "engine/Synth.h"
#include "engine/Voice.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <memory>
#include <numbers>
#include <vector>

using Catch::Approx;
using namespace misstables;

namespace
{
    constexpr int block = blockSize;

    float pitchOf(double hz) { return static_cast<float>(12.0 * std::log2(hz / 440.0)); }

    std::size_t at(int id) { return static_cast<std::size_t>(id); }

    struct Rig
    {
        std::unique_ptr<std::array<VoiceBus, numVoices>> buses = std::make_unique<std::array<VoiceBus, numVoices>>();
        FilterBank bank;
        std::array<int, numFilters> types{flt::off, flt::off};
        bool parallel = false;
        double phase = 0.0;
        double amplitude = 0.1;

        // Un bloc : une sinusoide de 0,1 a hz dans l'entree `input` des voix
        // actives, ampli a 1. Rend le canal gauche.
        std::vector<float> run(double hz, int blocks, int input = 0)
        {
            std::vector<float> out;
            for (int b = 0; b < blocks; ++b)
            {
                for (auto& bus : *buses)
                    for (int s = 0; s < block; ++s)
                    {
                        const auto i = static_cast<std::size_t>(s);
                        const auto x = static_cast<float>(amplitude * std::sin(2.0 * std::numbers::pi * (phase + s * hz / sampleRate)));
                        bus.left[0][i] = bus.right[0][i] = input == 0 ? x : 0.0f;
                        bus.left[1][i] = bus.right[1][i] = input == 1 ? x : 0.0f;
                        bus.amp[i] = 1.0f;
                    }
                phase += block * hz / sampleRate;
                std::array<float, block> l{};
                std::array<float, block> r{};
                bank.process(*buses, types, parallel, sampleRate, block, l.data(), r.data());
                for (auto& bus : *buses)
                    bus.fresh = false;
                out.insert(out.end(), l.begin(), l.end());
            }
            return out;
        }
    };

    float rms(const std::vector<float>& x, std::size_t from)
    {
        double sum = 0.0;
        for (std::size_t i = from; i < x.size(); ++i)
            sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
        return static_cast<float>(std::sqrt(sum / static_cast<double>(x.size() - from)));
    }

    // Niveau de sortie d'une voix seule, filtre 1 du type donne, une fois
    // l'etat installe.
    float level(int type, double cutoff, double hz, float res = 0.0f, float morph = 0.0f)
    {
        Rig rig;
        rig.types = {type, flt::off};
        auto& bus = (*rig.buses)[0];
        bus.active = bus.fresh = true;
        bus.filter[0] = {pitchOf(cutoff), res, 0.0f, morph};
        return rms(rig.run(hz, 80), 40 * block);
    }

    constexpr double low = 100.0;
    constexpr double mid = 1000.0;
    constexpr double high = 8000.0;
}

TEST_CASE("un filtre sur OFF laisse passer le signal tel quel")
{
    Rig rig;
    auto& bus = (*rig.buses)[5];
    bus.active = bus.fresh = true;
    const auto out = rig.run(mid, 4);
    for (std::size_t i = 0; i < block; ++i) // le bus garde l'entree du dernier bloc
        REQUIRE(out[3 * block + i] == bus.left[0][i]);
    CHECK(rms(out, 0) == Approx(0.1 / std::sqrt(2.0)).epsilon(0.01));
}

TEST_CASE("les passe-bas coupent l'aigu")
{
    for (int type : {flt::ldr24, flt::fat12, flt::fat24, flt::ms20lp, flt::svfBand, flt::svfNotch,
                     flt::lp1pole, flt::lp8pole, flt::lp3ler, flt::ldr12, flt::lpStn,
                     flt::diode24, flt::diode12, flt::lpCWarp, flt::lpRWarp})
    {
        INFO("type " << paramTable()[at(param::ofFilter(0, flt::type))].values[static_cast<std::size_t>(type)]);
        const float kept = level(type, mid, low);
        CHECK(kept > 0.03f);
        CHECK(level(type, mid, high) < 0.25f * kept);
    }
}

TEST_CASE("les passe-haut coupent le grave")
{
    for (int type : {flt::ms20hp, flt::hp3ler, flt::svfBand, flt::svfNotch, flt::hpStn})
    {
        INFO("type " << paramTable()[at(param::ofFilter(0, flt::type))].values[static_cast<std::size_t>(type)]);
        const float kept = level(type, mid, high, 0.0f, 1.0f); // morph a 1 : passe-haut des SVF
        CHECK(kept > 0.03f);
        CHECK(level(type, mid, low, 0.0f, 1.0f) < 0.25f * kept);
    }
}

TEST_CASE("les passe-bande gardent le milieu, le notch le retire")
{
    for (int type : {flt::bp3ler, flt::svfBand, flt::bpStn, flt::bpCWarp, flt::bpRWarp})
    {
        INFO("type " << paramTable()[at(param::ofFilter(0, flt::type))].values[static_cast<std::size_t>(type)]);
        // 3-Ler mesure sans resonance : elle deplace sa bosse vers l'aigu.
        const float res = type == flt::bp3ler ? 0.0f : 0.5f;
        const float kept = level(type, mid, mid, res, 0.5f);
        CHECK(level(type, mid, low, res, 0.5f) < 0.5f * kept);
        CHECK(level(type, mid, high, res, 0.5f) < 0.5f * kept);
    }
    CHECK(level(flt::svfNotch, mid, mid, 0.5f, 0.5f) < 0.25f * level(flt::svfNotch, mid, low, 0.5f, 0.5f));
}

TEST_CASE("le morph du SVF glisse du passe-bas au passe-haut")
{
    float last = level(flt::svfBand, mid, high, 0.0f, 0.0f);
    for (float morph : {0.25f, 0.5f, 0.75f, 1.0f})
    {
        const float now = level(flt::svfBand, mid, high, 0.0f, morph);
        CHECK(now > last);
        last = now;
    }
}

TEST_CASE("en serie tout passe par le filtre 1, en parallele chaque entree a le sien")
{
    const auto run = [](bool parallel, int input) {
        Rig rig;
        rig.types = {flt::fat24, flt::off};
        rig.parallel = parallel;
        auto& bus = (*rig.buses)[0];
        bus.active = bus.fresh = true;
        bus.filter[0] = {pitchOf(200.0), 0.0f, 0.0f, 0.0f};
        return rms(rig.run(high, 80, input), 40 * block);
    };
    const float direct = static_cast<float>(0.1 / std::sqrt(2.0));
    CHECK(run(false, 0) < 0.05f * direct);
    CHECK(run(false, 1) < 0.05f * direct); // serie : l'entree 2 passe aussi par le filtre 1
    CHECK(run(true, 0) < 0.05f * direct);
    CHECK(run(true, 1) == Approx(direct).epsilon(0.01)); // parallele : filtre 2 sur OFF, direct
}

TEST_CASE("les 4 voix d'un groupe ont chacune leur cutoff")
{
    const auto run = [](bool first, bool second) {
        Rig rig;
        rig.types = {flt::svfBand, flt::off};
        auto& a = (*rig.buses)[0];
        auto& b = (*rig.buses)[1];
        a.active = a.fresh = first;
        b.active = b.fresh = second;
        a.filter[0] = {pitchOf(200.0), 0.3f, 0.0f, 0.0f};
        b.filter[0] = {pitchOf(10000.0), 0.3f, 0.0f, 0.0f};
        return rig.run(2000.0, 20);
    };
    const auto both = run(true, true);
    const auto a = run(true, false);
    const auto b = run(false, true);
    CHECK(rms(a, 10 * block) < 0.1f * rms(b, 10 * block));
    for (std::size_t i = 0; i < both.size(); ++i)
        REQUIRE(both[i] == Approx(a[i] + b[i]).margin(1.0e-6));
}

TEST_CASE("une note repart d'un filtre vide, une voix au repos se tait")
{
    Rig rig;
    rig.types = {flt::ldr24, flt::ms20lp};
    auto& bus = (*rig.buses)[2];
    bus.active = bus.fresh = true;
    bus.filter[0] = bus.filter[1] = {pitchOf(500.0), 0.9f, 0.5f, 0.0f};
    const auto first = rig.run(low, 20);
    for (float x : first)
        REQUIRE(std::isfinite(x));
    bus.active = false;
    for (float x : rig.run(low, 2))
        REQUIRE(x == 0.0f);
    rig.phase = 0.0;
    bus.active = bus.fresh = true;
    const auto again = rig.run(low, 20);
    for (std::size_t i = 0; i < first.size(); ++i)
        REQUIRE(again[i] == Approx(first[i]).margin(1.0e-6));
}

TEST_CASE("le drive ecrete : une entree deux fois plus forte ne sort pas deux fois plus fort")
{
    const auto run = [](float drive) {
        Rig rig;
        rig.types = {flt::svfBand, flt::off};
        auto& bus = (*rig.buses)[0];
        bus.active = bus.fresh = true;
        bus.filter[0] = {pitchOf(18000.0), 0.0f, drive, 0.0f};
        return rms(rig.run(low, 40), 20 * block);
    };
    const float clean = run(0.0f);
    CHECK(clean == Approx(0.1 / std::sqrt(2.0)).epsilon(0.05));
    CHECK(run(0.5f) > 2.0f * clean);  // gain de 4 sur un signal faible
    CHECK(run(1.0f) < 16.0f * clean); // gain de 16, ecrete
    CHECK(run(1.0f) < 1.0f);
}

TEST_CASE("le cutoff d'une voix suit l'enveloppe 1 et le clavier")
{
    const auto pitch = [](const Patch& p, int note, int blocks = 1) {
        Voice v;
        v.start(note, 1.0f, p, sampleRate, 1);
        auto bus = std::make_unique<VoiceBus>();
        for (int b = 0; b < blocks; ++b)
            v.process(*bus, block, p, {});
        return bus->filter[0].pitch;
    };
    Patch p = defaultPatch();
    p.params[at(param::ofFilter(0, flt::cutoff))] = 440.0f;
    CHECK(pitch(p, 60) == Approx(0.0f).margin(1.0e-3));
    CHECK(pitch(p, 72) == Approx(0.0f).margin(1.0e-3)); // sans suivi de clavier

    p.params[at(param::ofFilter(0, flt::key))] = 1.0f;
    CHECK(pitch(p, 72) == Approx(12.0f).margin(1.0e-3));
    CHECK(pitch(p, 48) == Approx(-12.0f).margin(1.0e-3));

    // Enveloppe 1 tenue a 1 (sustain 1) : env a 0,1 ouvre d'un dixieme de la plage.
    p.params[at(param::ofFilter(0, flt::key))] = 0.0f;
    p.params[at(param::ofFilter(0, flt::env))] = 0.1f;
    p.params[at(param::ofEnv(0, env::sustain))] = 1.0f;
    CHECK(pitch(p, 60, 20) == Approx(0.1f * flt::envSemitones).margin(1.0e-2));
    p.params[at(param::ofFilter(0, flt::env))] = -0.1f;
    CHECK(pitch(p, 60, 20) == Approx(-0.1f * flt::envSemitones).margin(1.0e-2));
}

TEST_CASE("une route vers le cutoff compte en octaves")
{
    Patch p = defaultPatch();
    p.params[at(param::ofFilter(0, flt::cutoff))] = 440.0f;
    p.routes[0] = {source::velocity, param::ofFilter(0, flt::cutoff)};
    p.params[at(param::ofRoute(0))] = 0.1f;
    Voice v;
    v.start(60, 1.0f, p, sampleRate, 1);
    auto bus = std::make_unique<VoiceBus>();
    v.process(*bus, block, p, {});
    CHECK(bus->filter[0].pitch == Approx(0.1f * flt::envSemitones).margin(1.0e-2)); // un dixieme des 10 octaves
}

TEST_CASE("le synthe filtre ses voix et garde la stereo")
{
    const auto play = [](int type, float cutoff) {
        Synth synth;
        Patch p = defaultPatch();
        for (int o = 0; o < numOps; ++o)
        {
            p.params[at(param::ofOp(o, op::table))] = 2.0f; // scie
            p.params[at(param::ofOp(o, op::pan))] = -1.0f;  // tout a gauche
        }
        p.params[at(param::ofFilter(0, flt::type))] = static_cast<float>(type);
        p.params[at(param::ofFilter(0, flt::cutoff))] = cutoff;
        synth.loadPatch(p);
        for (int note : {48, 52, 55, 60, 64}) // 5 voix : deux groupes
            synth.noteOn(note, 1.0f);
        std::vector<float> l(static_cast<std::size_t>(100 * block));
        std::vector<float> r(l.size());
        for (int b = 0; b < 100; ++b)
            synth.process(l.data() + b * block, r.data() + b * block, block);
        return std::pair{rms(l, 50 * block), rms(r, 50 * block)};
    };
    const auto open = play(flt::off, 20000.0f);
    const auto closed = play(flt::fat24, 150.0f);
    CHECK(open.first > 0.01f);
    CHECK(closed.first < 0.7f * open.first);
    CHECK(closed.first > 0.0f);
    CHECK(open.second < 1.0e-6f);
    CHECK(closed.second < 1.0e-6f);
}

TEST_CASE("la part filtre 2 d'un operateur l'envoie au second filtre")
{
    const auto play = [](float share) {
        Synth synth;
        Patch p = defaultPatch();
        p.params[at(param::ofFilter(0, flt::type))] = static_cast<float>(flt::fat24);
        p.params[at(param::ofFilter(0, flt::cutoff))] = 30.0f; // filtre 1 ferme
        p.params[at(param::filterRouting)] = static_cast<float>(flt::parallel);
        for (int o = 0; o < numOps; ++o)
            p.params[at(param::ofOp(o, op::toFilter2))] = share;
        synth.loadPatch(p);
        synth.noteOn(81, 1.0f);
        std::vector<float> l(static_cast<std::size_t>(60 * block));
        std::vector<float> r(l.size());
        for (int b = 0; b < 60; ++b)
            synth.process(l.data() + b * block, r.data() + b * block, block);
        return rms(l, 30 * block);
    };
    const float through2 = play(1.0f); // filtre 2 sur OFF : direct
    CHECK(through2 > 0.01f);
    CHECK(play(0.0f) < 0.05f * through2);
    CHECK(play(0.5f) == Approx(0.5f * through2).epsilon(0.1));
}

TEST_CASE("un patch nomme ses types de filtre et son routage")
{
    const auto p = parsePatch(R"({
        "name": "filtres",
        "params": { "filter1.type": "LP MS20", "filter1.cutoff": 800, "filter2.type": "SVF LNH",
                    "filter.routing": "PAR", "op2.filter2": 1.0 },
        "routes": [ { "source": "lfo1", "dest": "filter1.cutoff", "depth": 0.2 } ]
    })");
    CHECK(p.params[at(param::ofFilter(0, flt::type))] == static_cast<float>(flt::ms20lp));
    CHECK(p.params[at(param::ofFilter(1, flt::type))] == static_cast<float>(flt::svfNotch));
    CHECK(p.params[at(param::ofFilter(0, flt::cutoff))] == 800.0f);
    CHECK(p.params[at(param::filterRouting)] == static_cast<float>(flt::parallel));
    CHECK(p.routes[0].dest == param::ofFilter(0, flt::cutoff));
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "filter1.type": "LP Inconnu" } })"), PatchError);
}

TEST_CASE("les passe-bas de 1 a 8 poles coupent de plus en plus raide")
{
    // Cutoff a 1 kHz, sinus a 8 kHz : 6, 12, 18 puis 48 dB par octave.
    const float one = level(flt::lp1pole, mid, high);
    const float two = level(flt::ldr12, mid, high);
    const float three = level(flt::lp3ler, mid, high);
    const float eight = level(flt::lp8pole, mid, high);
    CHECK(one == Approx(0.0707f * 0.124f).epsilon(0.15)); // 1 / racine(1 + 8 x 8) = 0,124
    CHECK(two < 0.3f * one);
    CHECK(three < 0.5f * two);
    CHECK(eight < 0.01f * three);
}

TEST_CASE("LP 1 Pole ignore la resonance, LP Ldr12 y perd son grave")
{
    CHECK(level(flt::lp1pole, mid, mid, 0.9f) == Approx(level(flt::lp1pole, mid, mid, 0.0f)).epsilon(1.0e-4));
    const float plain = level(flt::ldr12, mid, low, 0.0f);
    CHECK(plain == Approx(0.0707f).epsilon(0.05));
    CHECK(level(flt::ldr12, mid, low, 0.8f) < 0.4f * plain); // 1 / (1 + 3,9 x 0,8) = 0,24
    CHECK(level(flt::ldr12, mid, mid, 0.8f) > level(flt::ldr12, mid, mid, 0.0f)); // la bosse au cutoff
}

TEST_CASE("le Steiner chante seul a resonance pleine, sans s'emballer")
{
    for (int type : {flt::lpStn, flt::bpStn, flt::hpStn})
    {
        Rig rig;
        rig.types = {type, flt::off};
        auto& bus = (*rig.buses)[0];
        bus.active = bus.fresh = true;
        bus.filter[0] = {pitchOf(mid), 1.0f, 0.0f, 0.0f};
        rig.run(low, 20); // un peu de signal pour lancer la resonance
        rig.amplitude = 0.0; // puis le silence en entree
        const auto ringing = rig.run(low, 400);
        for (float x : ringing)
        {
            REQUIRE(std::isfinite(x));
            REQUIRE(std::abs(x) < 8.0f);
        }
        CHECK(rms(ringing, 300 * block) > 0.05f); // l'oscillation tient
        // A resonance moyenne, le meme essai retombe au silence.
        Rig calm;
        calm.types = {type, flt::off};
        auto& other = (*calm.buses)[0];
        other.active = other.fresh = true;
        other.filter[0] = {pitchOf(mid), 0.5f, 0.0f, 0.0f};
        calm.run(low, 20);
        calm.amplitude = 0.0;
        CHECK(rms(calm.run(low, 400), 300 * block) < 1.0e-4f);
    }
}

TEST_CASE("LP Gate : le cutoff ouvre aussi le niveau")
{
    const float direct = static_cast<float>(0.1 / std::sqrt(2.0));
    CHECK(level(flt::lpGate, 20.0, low) < 0.001f * direct);            // ferme : silence
    CHECK(level(flt::lpGate, 20000.0, low) == Approx(direct).epsilon(0.05)); // ouvert : direct
    const float half = level(flt::lpGate, 632.0, low); // milieu de la plage : niveau au quart
    CHECK(half == Approx(0.25f * direct).epsilon(0.1));
    CHECK(level(flt::lpGate, 632.0, high) < 0.05f * half); // et l'aigu coupe
}

TEST_CASE("Vowel : les formants suivent la voyelle et le cutoff")
{
    const auto vowel = [](float morph, double hz, double cutoff = 20000.0) { return level(flt::vowel, cutoff, hz, 0.5f, morph); };
    // A : premier formant a 730 Hz.
    CHECK(vowel(0.0f, 730.0) > 3.0f * vowel(0.0f, 250.0));
    CHECK(vowel(0.0f, 730.0) > 3.0f * vowel(0.0f, 1700.0));
    // I (morph 0,5) : premier formant a 270 Hz, creux a 730 Hz.
    CHECK(vowel(0.5f, 270.0) > 3.0f * vowel(0.5f, 730.0));
    // Entre A et E, le premier formant est entre 530 et 730 Hz.
    CHECK(vowel(0.125f, 622.0) > vowel(0.125f, 730.0));
    CHECK(vowel(0.125f, 622.0) > vowel(0.125f, 530.0));
    // Cutoff au milieu de la plage : les formants descendent d'une octave.
    CHECK(vowel(0.0f, 365.0, 632.0) > 3.0f * vowel(0.0f, 730.0, 632.0));
}

TEST_CASE("le passe-tout garde le niveau a toutes les frequences")
{
    const float direct = static_cast<float>(0.1 / std::sqrt(2.0));
    for (double hz : {low, mid, high})
        CHECK(level(flt::allpass, mid, hz, 0.3f) == Approx(direct).epsilon(0.02));
}

TEST_CASE("les peignes resonnent sur leur hauteur, ou entre ses harmoniques")
{
    // Hauteur du peigne a 1 kHz, retarde seul (morph 1), reinjection 0,7.
    // Reinjection positive : bosses a 1, 2, 3 kHz. Negative : a 500, 1 500 Hz.
    CHECK(level(flt::combPos, mid, 1000.0, 0.7f, 1.0f) > 3.0f * level(flt::combPos, mid, 500.0, 0.7f, 1.0f));
    CHECK(level(flt::combPos, mid, 2000.0, 0.7f, 1.0f) > 3.0f * level(flt::combPos, mid, 1500.0, 0.7f, 1.0f));
    CHECK(level(flt::combNeg, mid, 500.0, 0.7f, 1.0f) > 3.0f * level(flt::combNeg, mid, 1000.0, 0.7f, 1.0f));
    // A parts egales (morph 0), sans reinjection : le creux classique a la demi-hauteur.
    CHECK(level(flt::combPos, mid, 500.0, 0.0f, 0.0f) < 0.1f * level(flt::combPos, mid, 1000.0, 0.0f, 0.0f));
}

TEST_CASE("un peigne repart d'une ligne vide a chaque note")
{
    Rig rig;
    rig.types = {flt::combPos, flt::off};
    auto& bus = (*rig.buses)[7];
    bus.active = bus.fresh = true;
    bus.filter[0] = {pitchOf(200.0), 0.9f, 0.0f, 1.0f};
    const auto first = rig.run(mid, 30);
    bus.active = false;
    rig.run(mid, 1);
    rig.phase = 0.0;
    bus.active = bus.fresh = true;
    const auto again = rig.run(mid, 30);
    for (std::size_t i = 0; i < first.size(); ++i)
        REQUIRE(again[i] == Approx(first[i]).margin(1.0e-6));
}

TEST_CASE("l'echantillonneur-bloqueur tient sa valeur a la cadence du cutoff")
{
    Rig rig;
    rig.types = {flt::snh, flt::off};
    auto& bus = (*rig.buses)[0];
    bus.active = bus.fresh = true;
    bus.filter[0] = {pitchOf(mid), 0.0f, 0.0f, 0.0f};
    const auto out = rig.run(130.0, 750); // une seconde
    int changes = 0;
    for (std::size_t i = 1; i < out.size(); ++i)
        if (out[i] != out[i - 1])
            ++changes;
    CHECK(changes > 800);
    CHECK(changes < 1200); // environ 1 000 paliers par seconde, loin des 48 000 echantillons
}

TEST_CASE("table des filtres : filterN.type en tire ses valeurs, dans l'ordre de l'enumeration")
{
    const auto& table = filterTable();
    REQUIRE(static_cast<int>(table.size()) == flt::typeCount - 1);
    for (int f = 0; f < numFilters; ++f)
    {
        const ParamInfo& type = paramTable()[at(param::ofFilter(f, flt::type))];
        CHECK(type.max == static_cast<float>(table.size()));
        REQUIRE(type.values.size() == table.size() + 1);
        CHECK(type.values[0] == "OFF");
        for (std::size_t t = 1; t <= table.size(); ++t)
            CHECK(type.values[t] == table[t - 1].info.name);
    }
    // Quelques rangs, du premier au dernier : un nom deplace casserait les
    // patchs (par nom) et les NRPN (par rang).
    CHECK(table[flt::ldr24 - 1].info.name == "LP Ldr24");
    CHECK(table[flt::svfNotch - 1].info.name == "SVF LNH");
    CHECK(table[flt::lp8pole - 1].info.name == "LP 8 Pole");
    CHECK(table[flt::hpStn - 1].info.name == "HP Stn12");
    CHECK(table[flt::vowel - 1].info.name == "Vowel");
    CHECK(table[flt::combNeg - 1].info.name == "Comb -");
    CHECK(table[flt::allpass - 1].info.name == "AP");
    for (const auto& entry : table)
        CHECK(entry.model != nullptr);
    CHECK(filterAt(flt::off) == nullptr);
    CHECK(filterAt(flt::typeCount) == nullptr);
}

TEST_CASE("libelles d'un filtre : cutoff, res et morph selon le type, rien pour les reglages communs")
{
    CHECK(blockLabel(param::ofFilter(0, flt::cutoff), flt::ldr24) == "CUTOFF");
    CHECK(blockLabel(param::ofFilter(1, flt::res), flt::ldr24) == "RES");
    CHECK(blockLabel(param::ofFilter(0, flt::morph), flt::ldr24).empty());
    CHECK(blockLabel(param::ofFilter(0, flt::res), flt::lp1pole).empty());
    CHECK(blockLabel(param::ofFilter(1, flt::morph), flt::vowel) == "VOWEL");
    CHECK(blockLabel(param::ofFilter(0, flt::cutoff), flt::combPos) == "PITCH");
    CHECK(blockLabel(param::ofFilter(0, flt::drive), flt::ldr24).empty());
    CHECK(blockLabel(param::ofFilter(0, flt::cutoff), flt::off).empty());
}

// Filtre pied / largeur de la voix (ARBITRAGES.md, slice 24).
namespace
{
    // Niveau d'une note du patch d'usine, pied / largeur regle.
    float bandLevel(int note, float base, float width, bool parallel = false, float share = 0.0f)
    {
        Synth synth;
        Patch p = defaultPatch();
        p.params[at(param::filterBase)] = base;
        p.params[at(param::filterWidth)] = width;
        p.params[at(param::filterRouting)] = static_cast<float>(parallel ? flt::parallel : flt::series);
        for (int o = 0; o < numOps; ++o)
            p.params[at(param::ofOp(o, op::toFilter2))] = share;
        synth.loadPatch(p);
        synth.noteOn(note, 1.0f);
        std::vector<float> l(static_cast<std::size_t>(60 * block));
        std::vector<float> r(l.size());
        for (int b = 0; b < 60; ++b)
            synth.process(l.data() + b * block, r.data() + b * block, block);
        return rms(l, 30 * block);
    }
}

TEST_CASE("pied / largeur : neutre par defaut, le pied retire le grave, la largeur retire l'aigu")
{
    const auto& table = paramTable();
    CHECK(table[at(param::filterBase)].name == "filter.base");
    CHECK(table[at(param::filterWidth)].name == "filter.width");
    CHECK(table[at(param::filterBase)].def == 0.0f);
    CHECK(table[at(param::filterWidth)].def == 1.0f);
    CHECK(BaseWidth::neutral(0.0f, 1.0f));
    CHECK(!BaseWidth::neutral(0.01f, 1.0f));
    CHECK(!BaseWidth::neutral(0.0f, 0.99f));
    CHECK(BaseWidth::baseHz(0.0f) == Approx(20.0f));
    CHECK(BaseWidth::baseHz(0.5f) == Approx(632.46f).epsilon(0.001));
    CHECK(BaseWidth::topHz(20.0f, 0.3f) == Approx(160.0f));
    CHECK(BaseWidth::topHz(18000.0f, 1.0f) == 20000.0f);

    // La 110 Hz (note 45) sous un pied a 632 Hz : 12 dB par octave, 2,5 octaves plus bas.
    const float grave = bandLevel(45, 0.0f, 1.0f);
    CHECK(grave > 0.01f);
    CHECK(bandLevel(45, 0.5f, 1.0f) < 0.1f * grave);
    // La 3 520 Hz (note 105) : un pied a 632 Hz la laisse, une bande de 20 a 160 Hz la retire.
    const float aigu = bandLevel(105, 0.0f, 1.0f);
    CHECK(aigu > 0.01f);
    CHECK(bandLevel(105, 0.5f, 1.0f) > 0.8f * aigu);
    CHECK(bandLevel(105, 0.0f, 0.3f) < 0.05f * aigu);
    // Bande etroite : la largeur a 0 ne laisse que les environs du pied.
    CHECK(bandLevel(45, 0.5f, 0.0f) < 0.1f * grave);
}

TEST_CASE("pied / largeur : avant le partage, sur l'entree du filtre 1 comme sur celle du filtre 2")
{
    const float open = bandLevel(45, 0.0f, 1.0f, true, 0.5f);
    CHECK(open > 0.01f);
    const float serial = bandLevel(45, 0.5f, 1.0f, false, 0.5f);
    const float parallel = bandLevel(45, 0.5f, 1.0f, true, 0.5f);
    CHECK(parallel < 0.1f * open);
    CHECK(parallel == Approx(serial).epsilon(0.01));
    CHECK(bandLevel(45, 0.5f, 1.0f, true, 1.0f) == Approx(serial).epsilon(0.01)); // tout au filtre 2 : filtre aussi
}

TEST_CASE("pied / largeur : une macro resserre la bande par une route")
{
    const auto play = [](float macro) {
        Synth synth;
        Patch p = parsePatch(R"({ "name": "bande",
            "routes": [ { "source": "macro1", "dest": "filter.width", "depth": -1.0 } ] })");
        p.params[at(param::ofMacro(0))] = macro;
        synth.loadPatch(p);
        synth.noteOn(105, 1.0f);
        std::vector<float> l(static_cast<std::size_t>(60 * block));
        std::vector<float> r(l.size());
        for (int b = 0; b < 60; ++b)
            synth.process(l.data() + b * block, r.data() + b * block, block);
        return rms(l, 30 * block);
    };
    const float open = play(0.0f);
    CHECK(open > 0.01f);
    CHECK(play(0.7f) < 0.05f * open); // largeur a 0,3 : haut de bande a 160 Hz
}

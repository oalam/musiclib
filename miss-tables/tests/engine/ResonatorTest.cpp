#include "engine/Synth.h"

#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <cmath>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

namespace
{
    // Une impulsion courte (scie, 20 ms) dans le resonateur seul.
    Patch struck(float damping = 0.6f, int type = reso::modal)
    {
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(findFactoryTable("saw"));
        p.params[static_cast<std::size_t>(param::ampDecay)] = 0.02f;
        p.params[static_cast<std::size_t>(param::ampSustain)] = 0.0f;
        p.params[static_cast<std::size_t>(param::resoType)] = static_cast<float>(type);
        p.params[static_cast<std::size_t>(param::resoDamping)] = damping;
        p.params[static_cast<std::size_t>(param::resoMix)] = 1.0f;
        return p;
    }
}

TEST_CASE("resonateur OFF : le son ne change pas, rien ne sonne apres la note")
{
    Synth plain;
    plain.loadPatch(testing::singleSine());
    Synth off;
    Patch p = testing::singleSine();
    p.params[static_cast<std::size_t>(param::resoMix)] = 1.0f; // sans effet tant que le type est OFF
    off.loadPatch(p);
    plain.noteOn(57, 1.0f);
    off.noteOn(57, 1.0f);
    CHECK(testing::run(plain, 50) == testing::run(off, 50));
    CHECK(off.ringingVoices() == 0);
}

TEST_CASE("le resonateur sonne a la hauteur de la note, apres la fin de la voix")
{
    Synth synth;
    synth.loadPatch(struck());
    synth.noteOn(57, 1.0f); // la 220 Hz
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 120); // 0,2 s en tout : l'impulsion et le relachement sont finis
    CHECK(synth.activeVoices() == 0);
    CHECK(synth.ringingVoices() == 1);
    const auto tail = testing::run(synth, 150);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 0.005f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 5.0f * testing::tone(tail, 233.1, sampleRate)); // pas le demi-ton voisin
    for (const float s : tail)
        REQUIRE(std::isfinite(s));
}

TEST_CASE("resonator.damping regle la duree, et la queue finit par s'arreter")
{
    const auto after = [](float damping) {
        Synth synth;
        synth.loadPatch(struck(damping));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 300); // 0,4 s
        return testing::rms(testing::run(synth, 75));
    };
    CHECK(after(0.8f) > 3.0f * after(0.2f));

    Synth synth;
    synth.loadPatch(struck(0.1f));
    synth.noteOn(57, 1.0f);
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 3000); // 4 s
    CHECK(synth.ringingVoices() == 0);
    CHECK(testing::rms(testing::run(synth, 10)) == 0.0f);
}

TEST_CASE("resonator.pitch decale la resonance, resonator.mix a 0 rend le son direct")
{
    Synth shifted;
    Patch p = struck();
    p.params[static_cast<std::size_t>(param::resoPitch)] = 12.0f;
    shifted.loadPatch(p);
    shifted.noteOn(57, 1.0f);
    testing::run(shifted, 150);
    const auto tail = testing::run(shifted, 150);
    CHECK(testing::tone(tail, 440.0, sampleRate) > 5.0f * testing::tone(tail, 220.0, sampleRate));

    Synth dry;
    Patch q = testing::singleSine();
    q.params[static_cast<std::size_t>(param::resoType)] = static_cast<float>(reso::modal);
    q.params[static_cast<std::size_t>(param::resoMix)] = 0.0f;
    dry.loadPatch(q);
    Synth plain;
    plain.loadPatch(testing::singleSine());
    dry.noteOn(57, 1.0f);
    plain.noteOn(57, 1.0f);
    const auto a = testing::run(dry, 50);
    const auto b = testing::run(plain, 50);
    for (std::size_t i = 0; i < a.size(); ++i)
        REQUIRE(a[i] == Approx(b[i]).margin(1.0e-6));
}

TEST_CASE("16 voix dans le resonateur, avec filtre, restent finies")
{
    Synth synth(2);
    Patch p = struck(0.9f);
    p.params[static_cast<std::size_t>(param::ampSustain)] = 1.0f;
    p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
    p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = 2000.0f;
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(36 + 3 * n, 1.0f);
    for (const float s : testing::run(synth, 400))
        REQUIRE(std::isfinite(s));
    CHECK(synth.ringingVoices() == numVoices);
}

TEST_CASE("table des resonateurs : resonator.type en tire ses valeurs, libelles par type")
{
    const auto& table = resonatorTable();
    REQUIRE(static_cast<int>(table.size()) == reso::typeCount - 1);
    const ParamInfo& type = paramTable()[static_cast<std::size_t>(param::resoType)];
    CHECK(type.max == static_cast<float>(table.size()));
    REQUIRE(type.values.size() == table.size() + 1);
    CHECK(type.values[0] == "OFF");
    CHECK(type.values[reso::modal] == "MODAL");
    CHECK(table[reso::modal - 1].info.name == "MODAL");
    CHECK(blockLabel(param::resoStructure, reso::modal) == "STRUCT");
    CHECK(blockLabel(param::resoPosition, reso::modal) == "POSITION");
    CHECK(type.values[reso::string] == "STRING");
    CHECK(blockLabel(param::resoStructure, reso::string) == "INHARM");
    CHECK(blockLabel(param::resoDamping, reso::string) == "DAMPING");
    CHECK(type.values[reso::sympa] == "SYMPA");
    CHECK(type.values[reso::sympaQ] == "SYMPA Q");
    CHECK(blockLabel(param::resoStructure, reso::sympa) == "INTERVAL");
    CHECK(blockLabel(param::resoStructure, reso::sympaQ) == "CHORD");
    CHECK(type.values[reso::fm] == "FM");
    CHECK(blockLabel(param::resoStructure, reso::fm) == "RATIO");
    CHECK(type.values[reso::stringRev] == "STRING REV");
    CHECK(blockLabel(param::resoStructure, reso::stringRev) == "INHARM");
    CHECK(blockLabel(param::resoPosition, reso::fm) == "FEEDBACK");
    CHECK(blockLabel(param::resoStructure, reso::off).empty());
    CHECK(blockLabel(param::resoMix, reso::modal).empty()); // commun a tous les types
}

TEST_CASE("STRING : la corde sonne a la hauteur de la note, apres la fin de la voix")
{
    Synth synth;
    synth.loadPatch(struck(0.6f, reso::string));
    synth.noteOn(57, 1.0f); // la 220 Hz
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 120);
    CHECK(synth.activeVoices() == 0);
    CHECK(synth.ringingVoices() == 1);
    const auto tail = testing::run(synth, 150);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 0.005f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 5.0f * testing::tone(tail, 233.1, sampleRate));
    for (const float s : tail)
        REQUIRE(std::isfinite(s));
}

TEST_CASE("STRING : resonator.damping regle la duree, et la queue finit par s'arreter")
{
    const auto after = [](float damping) {
        Synth synth;
        synth.loadPatch(struck(damping, reso::string));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 300); // 0,4 s
        return testing::rms(testing::run(synth, 75));
    };
    CHECK(after(0.8f) > 3.0f * after(0.2f));

    Synth synth;
    synth.loadPatch(struck(0.1f, reso::string));
    synth.noteOn(57, 1.0f);
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 3000); // 4 s
    CHECK(synth.ringingVoices() == 0);
    CHECK(testing::rms(testing::run(synth, 10)) == 0.0f);
}

TEST_CASE("STRING : la corde tourne a 48 kHz, meme duree et meme niveau en x1, x2 et x4")
{
    const auto tail = [](int oversampling) {
        Synth synth(oversampling);
        synth.loadPatch(struck(0.6f, reso::string));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 30);
        synth.noteOff(57);
        testing::run(synth, 720); // 1 s apres la frappe
        return testing::rms(testing::run(synth, 75));
    };
    const float x1 = tail(1);
    REQUIRE(x1 > 1.0e-3f);
    CHECK(tail(2) == Approx(x1).epsilon(0.1));
    CHECK(tail(4) == Approx(x1).epsilon(0.1));
}

TEST_CASE("STRING : resonator.structure ecarte les partiels de la corde")
{
    // Deuxieme partiel a 440 Hz sur la corde ideale ; raide, il monte.
    const auto second = [](float structure) {
        Synth synth;
        Patch p = struck(0.7f, reso::string);
        p.params[static_cast<std::size_t>(param::resoStructure)] = structure;
        synth.loadPatch(p);
        synth.noteOn(57, 1.0f);
        testing::run(synth, 150);
        const auto tail = testing::run(synth, 150);
        return testing::tone(tail, 440.0, sampleRate) / testing::rms(tail);
    };
    CHECK(second(0.25f) > 3.0f * second(0.9f));
}

TEST_CASE("STRING : 16 voix tenues, amortissement au plus long, restent finies")
{
    Synth synth(2);
    Patch p = struck(1.0f, reso::string);
    p.params[static_cast<std::size_t>(param::ampSustain)] = 1.0f;
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(36 + 3 * n, 1.0f);
    for (const float s : testing::run(synth, 1500)) // 2 s
        REQUIRE(std::isfinite(s));
    CHECK(synth.ringingVoices() == numVoices);
}

namespace
{
    // Queue d'une note frappee (la 220 Hz) dans un type a cordes sympathiques.
    std::vector<float> sympatheticTail(int type, float structure, int oversampling = 1)
    {
        Synth synth(oversampling);
        Patch p = struck(0.6f, type);
        p.params[static_cast<std::size_t>(param::resoStructure)] = structure;
        synth.loadPatch(p);
        synth.noteOn(57, 1.0f);
        testing::run(synth, 30);
        synth.noteOff(57);
        testing::run(synth, 120);
        auto tail = testing::run(synth, 300);
        for (const float s : tail)
            REQUIRE(std::isfinite(s));
        return tail;
    }
}

TEST_CASE("SYMPA : les cordes sonnent sur la note, structure en ecarte une vers la quinte")
{
    const auto unison = sympatheticTail(reso::sympa, 0.0f);
    CHECK(testing::tone(unison, 220.0, sampleRate) > 0.005f);
    CHECK(testing::tone(unison, 220.0, sampleRate) > 5.0f * testing::tone(unison, 233.1, sampleRate));
    // 4 / 7 de course : la deuxieme corde est une quinte juste au-dessus
    // (220 x 2^(7,01955 / 12) = 330 Hz), absente des partiels de la note.
    const auto fifth = sympatheticTail(reso::sympa, 4.0f / 7.0f);
    CHECK(testing::tone(fifth, 330.0, sampleRate) > 3.0f * testing::tone(unison, 330.0, sampleRate));
}

TEST_CASE("SYMPA Q : structure choisit l'accord des cordes")
{
    // Accord mineur (rang 3 sur 11) : tierce mineure a 220 x 2^(3 / 12) =
    // 261,6 Hz ; accord majeur (rang 10) : tierce majeure a 277,2 Hz.
    const auto minor = sympatheticTail(reso::sympaQ, 0.3f);
    const auto major = sympatheticTail(reso::sympaQ, 1.0f);
    CHECK(testing::tone(minor, 261.63, sampleRate) > 5.0f * testing::tone(major, 261.63, sampleRate));
    CHECK(testing::tone(major, 277.18, sampleRate) > 5.0f * testing::tone(minor, 277.18, sampleRate));
    CHECK(testing::tone(major, 220.0, sampleRate) > 0.002f);
}

TEST_CASE("SYMPA et SYMPA Q : meme niveau en x1, x2 et x4, la queue finit par s'arreter")
{
    for (const int type : {reso::sympa, reso::sympaQ})
    {
        const float x1 = testing::rms(sympatheticTail(type, 0.4f, 1));
        REQUIRE(x1 > 1.0e-3f);
        CHECK(testing::rms(sympatheticTail(type, 0.4f, 2)) == Approx(x1).epsilon(0.15));
        CHECK(testing::rms(sympatheticTail(type, 0.4f, 4)) == Approx(x1).epsilon(0.15));

        Synth synth;
        synth.loadPatch(struck(0.0f, type));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 30);
        synth.noteOff(57);
        // La derniere corde tient son amortissement a 7 / 8 de 0,95.
        testing::run(synth, 30000); // 40 s
        CHECK(synth.ringingVoices() == 0);
    }
}

TEST_CASE("SYMPA : 16 voix tenues restent finies")
{
    Synth synth(2);
    Patch p = struck(1.0f, reso::sympa);
    p.params[static_cast<std::size_t>(param::ampSustain)] = 1.0f;
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(36 + 3 * n, 1.0f);
    for (const float s : testing::run(synth, 750)) // 1 s
        REQUIRE(std::isfinite(s));
    CHECK(synth.ringingVoices() == numVoices);
}

TEST_CASE("SYMPA Q : chaque corde de l'accord majeur est juste a 30 centiemes pres")
{
    Synth synth;
    Patch p = struck(0.8f, reso::sympaQ);
    p.params[static_cast<std::size_t>(param::resoStructure)] = 1.0f;
    synth.loadPatch(p);
    synth.noteOn(57, 1.0f); // la 220 Hz
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 120);
    const auto tail = testing::run(synth, 2250); // 3 s : 0,33 Hz de finesse
    // Octave grave, quarte grave, note, tierce majeure, quinte, quinte a l'octave.
    for (const double semitones : {-12.0, -5.0, 0.0, 4.0, 7.0, 19.0})
    {
        const double f = 220.0 * std::pow(2.0, semitones / 12.0);
        const float on = testing::tone(tail, f, sampleRate);
        const float below = testing::tone(tail, f * std::pow(2.0, -30.0 / 1200.0), sampleRate);
        const float above = testing::tone(tail, f * std::pow(2.0, 30.0 / 1200.0), sampleRate);
        INFO(semitones << " demi-tons : " << on << " contre " << below << " et " << above);
        CHECK(on > 2.0f * below);
        CHECK(on > 2.0f * above);
    }
}

namespace
{
    // Une note frappee (la 220 Hz) dans la voix FM : rend les blocs qui
    // suivent le relachement.
    std::vector<float> fmTail(float structure, float brightness, float damping, int oversampling = 1, int blocks = 300)
    {
        Synth synth(oversampling);
        Patch p = struck(damping, reso::fm);
        p.params[static_cast<std::size_t>(param::resoStructure)] = structure;
        p.params[static_cast<std::size_t>(param::resoBrightness)] = brightness;
        p.params[static_cast<std::size_t>(param::resoPosition)] = 0.5f; // sans reinjection
        synth.loadPatch(p);
        synth.noteOn(57, 1.0f);
        testing::run(synth, 30);
        synth.noteOff(57);
        testing::run(synth, 120);
        auto tail = testing::run(synth, blocks);
        for (const float s : tail)
            REQUIRE(std::isfinite(s));
        return tail;
    }
}

TEST_CASE("FM : la porteuse sonne a la hauteur de la note, apres la fin de la voix")
{
    // Sans modulation (brightness 0) il reste la porteuse, un sinus.
    const auto tail = fmTail(0.475f, 0.0f, 0.8f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 0.005f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 5.0f * testing::tone(tail, 233.1, sampleRate));
}

TEST_CASE("FM : resonator.structure regle le rapport du modulateur")
{
    // Canal gauche : porteuse plus demi-modulateur. Rapport 2 (structure
    // 0,475, + 12 demi-tons) : modulateur a 440 Hz. Rapport 4 (0,75, + 24) :
    // a 880 Hz.
    const auto two = fmTail(0.475f, 0.0f, 0.8f);
    const auto four = fmTail(0.75f, 0.0f, 0.8f);
    CHECK(testing::tone(two, 440.0, sampleRate) > 5.0f * testing::tone(four, 440.0, sampleRate));
    CHECK(testing::tone(four, 880.0, sampleRate) > 5.0f * testing::tone(two, 880.0, sampleRate));
}

TEST_CASE("FM : resonator.brightness ajoute des partiels a la porteuse")
{
    // Rapport 2 : la modulation fait naitre un partiel a 220 + 2 x 440 = 1 100 Hz.
    const auto dull = fmTail(0.475f, 0.0f, 0.8f);
    const auto bright = fmTail(0.475f, 1.0f, 0.8f);
    CHECK(testing::tone(bright, 1100.0, sampleRate) > 5.0f * testing::tone(dull, 1100.0, sampleRate));
}

TEST_CASE("FM : resonator.damping regle la duree, et la voix finit par se taire")
{
    const float shortTail = testing::rms(fmTail(0.475f, 0.5f, 0.2f));
    const float longTail = testing::rms(fmTail(0.475f, 0.5f, 0.8f));
    CHECK(longTail > 4.0f * shortTail);

    // Reglage au plus long : la voix s'eteint quand meme (pas d'oscillateur tenu).
    Synth synth;
    synth.loadPatch(struck(1.0f, reso::fm));
    synth.noteOn(57, 1.0f);
    testing::run(synth, 30);
    synth.noteOff(57);
    testing::run(synth, 150);
    CHECK(synth.ringingVoices() == 1);
    testing::run(synth, 45000); // 60 s
    CHECK(synth.ringingVoices() == 0);
}

TEST_CASE("FM : la voix tourne a 48 kHz, meme niveau en x1, x2 et x4")
{
    const float x1 = testing::rms(fmTail(0.475f, 0.5f, 0.6f, 1));
    REQUIRE(x1 > 1.0e-3f);
    CHECK(testing::rms(fmTail(0.475f, 0.5f, 0.6f, 2)) == Approx(x1).epsilon(0.1));
    CHECK(testing::rms(fmTail(0.475f, 0.5f, 0.6f, 4)) == Approx(x1).epsilon(0.1));
}

TEST_CASE("FM : 16 voix tenues, reinjection au plus fort, restent finies")
{
    for (const float feedback : {0.0f, 1.0f})
    {
        Synth synth(2);
        Patch p = struck(1.0f, reso::fm);
        p.params[static_cast<std::size_t>(param::ampSustain)] = 1.0f;
        p.params[static_cast<std::size_t>(param::resoPosition)] = feedback;
        p.params[static_cast<std::size_t>(param::resoBrightness)] = 1.0f;
        synth.loadPatch(p);
        for (int n = 0; n < numVoices; ++n)
            synth.noteOn(36 + 3 * n, 1.0f);
        for (const float s : testing::run(synth, 750)) // 1 s
            REQUIRE(std::isfinite(s));
        CHECK(synth.ringingVoices() == numVoices);
    }
}

namespace
{
    // Une note frappee (la 220 Hz) dans un resonateur : saute `skip` blocs
    // apres le relachement, rend les `blocks` suivants.
    std::vector<float> struckTail(int type, float damping, int oversampling = 1, int skip = 120, int blocks = 150)
    {
        Synth synth(oversampling);
        synth.loadPatch(struck(damping, type));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 30);
        synth.noteOff(57);
        testing::run(synth, skip);
        auto tail = testing::run(synth, blocks);
        for (const float s : tail)
            REQUIRE(std::isfinite(s));
        return tail;
    }
}

TEST_CASE("STRING REV : la corde sonne a la hauteur de la note, apres la fin de la voix")
{
    const auto tail = struckTail(reso::stringRev, 0.6f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 0.005f);
    CHECK(testing::tone(tail, 220.0, sampleRate) > 5.0f * testing::tone(tail, 233.1, sampleRate));
}

TEST_CASE("STRING REV : la reverbe prolonge la corde de STRING")
{
    // Amortissement court : la corde seule est eteinte 0,5 s apres la
    // frappe, la reverbe sonne encore.
    const float dry = testing::rms(struckTail(reso::string, 0.3f, 1, 375, 75));
    const float wet = testing::rms(struckTail(reso::stringRev, 0.3f, 1, 375, 75));
    CHECK(wet > 1.0e-4f);
    CHECK(wet > 3.0f * dry);
}

TEST_CASE("STRING REV : resonator.damping regle la duree, et la queue finit par s'arreter")
{
    const float shortTail = testing::rms(struckTail(reso::stringRev, 0.2f, 1, 750, 75));
    const float longTail = testing::rms(struckTail(reso::stringRev, 0.8f, 1, 750, 75));
    CHECK(longTail > 3.0f * shortTail);

    // Reglage au plus long : la course de la corde est plafonnee, la queue
    // s'eteint quand meme en moins de 30 s.
    for (const float damping : {0.1f, 1.0f})
    {
        Synth synth;
        synth.loadPatch(struck(damping, reso::stringRev));
        synth.noteOn(57, 1.0f);
        testing::run(synth, 30);
        synth.noteOff(57);
        testing::run(synth, 150);
        CHECK(synth.ringingVoices() == 1);
        testing::run(synth, 22500); // 30 s
        CHECK(synth.ringingVoices() == 0);
    }
}

TEST_CASE("STRING REV : la corde et la reverbe tournent a 48 kHz, meme niveau en x1, x2 et x4")
{
    const float x1 = testing::rms(struckTail(reso::stringRev, 0.6f, 1, 720, 75));
    REQUIRE(x1 > 1.0e-3f);
    CHECK(testing::rms(struckTail(reso::stringRev, 0.6f, 2, 720, 75)) == Approx(x1).epsilon(0.1));
    CHECK(testing::rms(struckTail(reso::stringRev, 0.6f, 4, 720, 75)) == Approx(x1).epsilon(0.1));
}

TEST_CASE("STRING REV : 16 voix tenues, amortissement au plus long, restent finies")
{
    Synth synth(2);
    Patch p = struck(1.0f, reso::stringRev);
    p.params[static_cast<std::size_t>(param::ampSustain)] = 1.0f;
    synth.loadPatch(p);
    for (int n = 0; n < numVoices; ++n)
        synth.noteOn(36 + 3 * n, 1.0f);
    for (const float s : testing::run(synth, 750)) // 1 s
        REQUIRE(std::isfinite(s));
    CHECK(synth.ringingVoices() == numVoices);
}

TEST_CASE("ecretage doux du son resonne : tel quel sous le plein niveau, borne au-dessus", "[resonator][clip]")
{
    using R = Resonators;
    // Sous le genou : la meme valeur, au bit pres.
    for (const float x : {0.0f, 0.25f, -0.7f, R::clipKnee, -R::clipKnee})
        REQUIRE(R::softClip(x) == x);
    // Au-dessus : croissant, impair, sans saut au genou, jamais au plafond.
    float last = R::clipKnee;
    for (float x = R::clipKnee; x < 40.0f; x += 0.05f)
    {
        const float y = R::softClip(x);
        REQUIRE(y >= last);
        REQUIRE(y <= x);
        REQUIRE(y <= R::clipCeiling);
        REQUIRE(R::softClip(-x) == -y);
        last = y;
    }
    REQUIRE(R::softClip(R::clipKnee + 0.01f) == Approx(R::clipKnee + 0.01f).margin(1.0e-4));
    REQUIRE(R::softClip(13.0f) == Approx(R::clipCeiling).margin(1.0e-3)); // la crete mesuree sur nuee-basse, STRING, DAMP 0,9
    REQUIRE(std::isnan(R::softClip(std::nanf(""))));                      // le garde-fou de la sortie garde la main
}

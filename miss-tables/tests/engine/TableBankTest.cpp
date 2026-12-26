#include "engine/TableBank.h"

#include "engine/Synth.h"
#include "host/Facade.h"

#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <string>
#include <vector>

using Catch::Approx;
using namespace misstables;

namespace
{
    namespace fs = std::filesystem;

    void put(std::ofstream& f, std::uint32_t v, int bytes)
    {
        for (int i = 0; i < bytes; ++i)
            f.put(static_cast<char>((v >> (8 * i)) & 0xffu));
    }

    // WAV mono : PCM 16 bits, ou flottant 32 bits. extra : un bloc entier
    // (nom, longueur, contenu) ecrit avant le son.
    void writeWav(const fs::path& path, const std::vector<float>& samples, bool floating = false, const std::string& extra = {})
    {
        std::ofstream f(path, std::ios::binary);
        const std::uint32_t width = floating ? 4 : 2;
        const auto bytes = static_cast<std::uint32_t>(samples.size()) * width;
        f.write("RIFF", 4);
        put(f, 36 + bytes + static_cast<std::uint32_t>(extra.size()), 4);
        f.write("WAVEfmt ", 8);
        put(f, 16, 4);
        put(f, floating ? 3 : 1, 2);
        put(f, 1, 2);
        put(f, 48000, 4);
        put(f, 48000 * width, 4);
        put(f, width, 2);
        put(f, width * 8, 2);
        f.write(extra.data(), static_cast<std::streamsize>(extra.size()));
        f.write("data", 4);
        put(f, bytes, 4);
        for (const float x : samples)
        {
            std::uint32_t raw = 0;
            if (floating)
                std::memcpy(&raw, &x, 4);
            else
                raw = static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(x * 32767.0f)));
            put(f, raw, static_cast<int>(width));
        }
    }

    // Cycle 1 : sinus ; cycle 2 : son harmonique 2.
    std::vector<float> twoCycles()
    {
        std::vector<float> x(2 * Wavetable::size);
        for (int n = 0; n < Wavetable::size; ++n)
        {
            const float w = 2.0f * std::numbers::pi_v<float> * static_cast<float>(n) / Wavetable::size;
            x[static_cast<std::size_t>(n)] = 0.5f * std::sin(w);
            x[static_cast<std::size_t>(Wavetable::size + n)] = 0.5f * std::sin(2.0f * w);
        }
        return x;
    }

    std::string word(std::uint32_t v)
    {
        std::string out(4, '\0');
        for (int i = 0; i < 4; ++i)
            out[static_cast<std::size_t>(i)] = static_cast<char>((v >> (8 * i)) & 0xffu);
        return out;
    }

    // Blocs qui ecrivent la taille du cycle : clm de Serum, srge de Surge,
    // smpl avec une boucle sur le premier cycle.
    std::string clmBlock(int cycle)
    {
        std::string text = "<!>" + std::to_string(cycle) + " 00000000 wavetable (essai)";
        if (text.size() % 2 != 0)
            text += ' ';
        return "clm " + word(static_cast<std::uint32_t>(text.size())) + text;
    }

    std::string srgeBlock(int cycle) { return "srge" + word(8) + word(1) + word(static_cast<std::uint32_t>(cycle)); }

    std::string smplBlock(int cycle)
    {
        std::string body;
        for (const std::uint32_t v : {0u, 0u, 0u, 60u, 0u, 0u, 0u, 1u, 0u})
            body += word(v);
        for (const std::uint32_t v : {0u, 0u, 0u, static_cast<std::uint32_t>(cycle - 1), 0u, 0u})
            body += word(v);
        return "smpl" + word(static_cast<std::uint32_t>(body.size())) + body;
    }

    // frames cycles de size echantillons : le cycle f porte l'harmonique f + 1, a 0,5.
    std::vector<float> ladder(int size, int frames)
    {
        std::vector<float> x(static_cast<std::size_t>(size * frames));
        for (int f = 0; f < frames; ++f)
            for (int n = 0; n < size; ++n)
                x[static_cast<std::size_t>(f * size + n)] =
                    0.5f * std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>((f + 1) * n) / static_cast<float>(size));
        return x;
    }

    fs::path freshFolder(const char* name)
    {
        const fs::path folder = fs::temp_directory_path() / "miss-tables-tests" / name;
        fs::remove_all(folder);
        fs::create_directories(folder / "tiers");
        return folder;
    }

    const std::complex<float>& bin(const Wavetable& t, int frame, int k)
    {
        return t.spectrum()[static_cast<std::size_t>(frame * Wavetable::bins + k)];
    }
}

TEST_CASE("les tables d'usine a balayer ont 64 cycles ramenes a une crete de 1")
{
    for (const char* name : {"harmo", "pwm", "fold", "formant"})
    {
        const auto& table = tableBank().at(tableBank().find(name));
        REQUIRE(table.frames() == 64);
        for (const int frame : {0, 20, 63})
        {
            float peak = 0.0f;
            for (int n = 0; n < Wavetable::size; ++n)
                peak = std::max(peak, std::abs(table.read(0, static_cast<float>(frame) / 63.0f, static_cast<float>(n) / Wavetable::size)));
            CHECK(peak == Approx(1.0f).margin(0.01));
        }
    }
}

TEST_CASE("harmo va du sinus a 64 harmoniques, pwm part du carre")
{
    const auto& harmo = tableBank().at(tableBank().find("harmo"));
    CHECK(std::abs(bin(harmo, 0, 1)) == Approx(Wavetable::size * 0.5f).epsilon(0.01));
    CHECK(std::abs(bin(harmo, 0, 2)) < 1.0e-3f);
    CHECK(std::abs(bin(harmo, 63, 64)) > 1.0f);
    CHECK(std::abs(bin(harmo, 63, 65)) < 1.0e-3f);

    const auto& pwm = tableBank().at(tableBank().find("pwm"));
    CHECK(std::abs(bin(pwm, 0, 2)) < 0.01f * std::abs(bin(pwm, 0, 1)));  // carre : pas d'harmonique pair
    CHECK(std::abs(bin(pwm, 63, 2)) > 0.5f * std::abs(bin(pwm, 63, 1))); // impulsion etroite
}

TEST_CASE("un fichier WAV de cycles de 2048 echantillons devient une table")
{
    const auto folder = freshFolder("wav");
    for (const bool floating : {false, true})
    {
        writeWav(folder / "deux.wav", twoCycles(), floating);
        const Wavetable table = readWavetableFile(folder / "deux.wav");
        REQUIRE(table.frames() == 2);
        CHECK(std::abs(bin(table, 0, 1)) == Approx(0.5f * Wavetable::size * 0.5f).epsilon(0.01));
        CHECK(std::abs(bin(table, 1, 2)) == Approx(0.5f * Wavetable::size * 0.5f).epsilon(0.01));
        CHECK(std::abs(bin(table, 1, 1)) < 1.0f);
    }
}

TEST_CASE("la taille du cycle est celle que le fichier ecrit : clm, srge ou boucle de smpl")
{
    // 4 cycles de 1 024 : 4 096 echantillons, un multiple de 2 048. Sans
    // bloc, le fichier serait pris pour 2 cycles de 2 048.
    const auto folder = freshFolder("cycle");
    const float full = 0.5f * Wavetable::size * 0.5f;
    for (const std::string& block : {clmBlock(1024), srgeBlock(1024), smplBlock(1024)})
    {
        writeWav(folder / "quatre.wav", ladder(1024, 4), false, block);
        const Wavetable table = readWavetableFile(folder / "quatre.wav");
        REQUIRE(table.frames() == 4);
        for (int f = 0; f < 4; ++f)
        {
            CHECK(std::abs(bin(table, f, f + 1)) == Approx(full).epsilon(0.01));
            CHECK(std::abs(bin(table, f, f + 2)) < 1.0f);
        }
    }
    // clm l'emporte sur srge.
    writeWav(folder / "deux-blocs.wav", ladder(1024, 4), false, srgeBlock(2048) + clmBlock(1024));
    CHECK(readWavetableFile(folder / "deux-blocs.wav").frames() == 4);
    // Sans bloc : 2 cycles de 2 048, comme avant.
    writeWav(folder / "sans.wav", ladder(1024, 4));
    CHECK(readWavetableFile(folder / "sans.wav").frames() == 2);
}

TEST_CASE("un cycle d'une autre taille est ramene a 2048 sans changer de forme")
{
    const auto folder = freshFolder("taille");
    const float full = 0.5f * Wavetable::size * 0.5f;
    for (const int size : {128, 256, 600, 4096})
    {
        writeWav(folder / "table.wav", ladder(size, 3), true, srgeBlock(size));
        const Wavetable table = readWavetableFile(folder / "table.wav");
        REQUIRE(table.frames() == 3);
        for (int f = 0; f < 3; ++f)
        {
            CHECK(std::abs(bin(table, f, f + 1)) == Approx(full).epsilon(0.01));
            CHECK(std::abs(bin(table, f, f + 5)) < 1.0f);
        }
    }
    // Un cycle de 4 096 perd ses harmoniques au-dela du 1 023e, sans repli.
    std::vector<float> high(4096);
    for (int n = 0; n < 4096; ++n)
        high[static_cast<std::size_t>(n)] = 0.5f * std::sin(2.0f * std::numbers::pi_v<float> * 1500.0f * static_cast<float>(n) / 4096.0f);
    writeWav(folder / "haut.wav", high, true, srgeBlock(4096));
    const Wavetable cut = readWavetableFile(folder / "haut.wav");
    for (int k = 1; k < Wavetable::size / 2; ++k)
        REQUIRE(std::abs(bin(cut, 0, k)) < 1.0f);
}

TEST_CASE("un fichier court sans taille ecrite est un cycle isole")
{
    const auto folder = freshFolder("isole");
    writeWav(folder / "akwf.wav", ladder(600, 1)); // un cycle de 600, comme les formes AKWF
    const Wavetable table = readWavetableFile(folder / "akwf.wav");
    REQUIRE(table.frames() == 1);
    CHECK(std::abs(bin(table, 0, 1)) == Approx(0.5f * Wavetable::size * 0.5f).epsilon(0.01));
    CHECK(std::abs(bin(table, 0, 2)) < 1.0f);
}

TEST_CASE("avec une taille ecrite, un reste en fin de fichier est ignore")
{
    const auto folder = freshFolder("reste");
    auto x = ladder(2048, 3);
    x.resize(x.size() + 32, 0.3f); // 32 echantillons en trop, comme certaines tables de Serum
    writeWav(folder / "reste.wav", x, false, clmBlock(2048));
    CHECK(readWavetableFile(folder / "reste.wav").frames() == 3);
    writeWav(folder / "sans-taille.wav", x); // sans taille ecrite : refuse
    CHECK_THROWS_AS(readWavetableFile(folder / "sans-taille.wav"), TableError);
    // Une taille hors de 16 a 8 192 est refusee.
    writeWav(folder / "geant.wav", std::vector<float>(20000, 0.1f), false, srgeBlock(10000));
    CHECK_THROWS_AS(readWavetableFile(folder / "geant.wav"), TableError);
}

TEST_CASE("un fichier qui n'est pas au format leve TableError")
{
    const auto folder = freshFolder("refus");
    CHECK_THROWS_AS(readWavetableFile(folder / "absent.wav"), TableError);
    writeWav(folder / "bancal.wav", std::vector<float>(5000, 0.1f)); // ni multiple de 2048, ni cycle isole, ni taille ecrite
    CHECK_THROWS_AS(readWavetableFile(folder / "bancal.wav"), TableError);
    writeWav(folder / "miette.wav", std::vector<float>(8, 0.1f)); // moins de 16 echantillons
    CHECK_THROWS_AS(readWavetableFile(folder / "miette.wav"), TableError);
    writeWav(folder / "long.wav", std::vector<float>(257 * Wavetable::size, 0.1f));
    CHECK_THROWS_AS(readWavetableFile(folder / "long.wav"), TableError);
    std::ofstream(folder / "texte.wav") << "ceci n'est pas un son";
    CHECK_THROWS_AS(readWavetableFile(folder / "texte.wav"), TableError);
}

TEST_CASE("la banque lit une table dans le dossier, puis dans tiers, une seule fois")
{
    const auto folder = freshFolder("banque");
    writeWav(folder / "essai-banque-a.wav", twoCycles());
    writeWav(folder / "tiers" / "essai-banque-b.wav", twoCycles());
    auto& bank = tableBank();
    const int before = bank.count();
    const int a = bank.resolve("essai-banque-a", folder);
    const int b = bank.resolve("essai-banque-b", folder);
    CHECK(bank.count() == before + 2);
    CHECK(bank.at(a).frames() == 2);
    CHECK(bank.name(b) == "essai-banque-b");
    CHECK(bank.resolve("essai-banque-a", {}) == a); // deja lue : le dossier ne sert plus
    CHECK(bank.count() == before + 2);

    CHECK(bank.resolve("saw", folder) == findFactoryTable("saw"));
    CHECK_THROWS_AS(bank.resolve("essai-banque-absente", folder), TableError);
    CHECK_THROWS_AS(bank.resolve("../essai-banque-a", folder), TableError);

    // Un sous-dossier par banque : le nom le porte.
    fs::create_directories(folder / "tiers" / "essai-pack");
    writeWav(folder / "tiers" / "essai-pack" / "forme.wav", twoCycles());
    const int c = bank.resolve("essai-pack/forme", folder);
    CHECK(bank.name(c) == "essai-pack/forme");
    CHECK(bank.at(c).frames() == 2);
    for (const char* bad : {"essai-pack/../forme", "/essai-pack/forme", "essai-pack//forme", "essai-pack/forme/", "essai-pack\\forme", "./forme"})
        CHECK_THROWS_AS(bank.resolve(bad, folder), TableError);
    CHECK(&bank.at(-1) == &bank.at(0)); // hors de la banque : le sinus
    CHECK(&bank.at(100000) == &bank.at(0));
}

TEST_CASE("une table de fichier se retire : l'emplacement se lit comme le sinus et ressert")
{
    const auto folder = freshFolder("retrait");
    writeWav(folder / "essai-retrait-a.wav", twoCycles());
    writeWav(folder / "essai-retrait-b.wav", twoCycles());
    auto& bank = tableBank();
    const int a = bank.resolve("essai-retrait-a", folder);
    const int count = bank.count();
    REQUIRE(bank.owned(a));
    CHECK_FALSE(bank.owned(0)); // une table d'usine ne se retire pas
    CHECK(bank.release(0) == nullptr);

    const Wavetable* was = &bank.at(a);
    const auto gone = bank.release(a);
    CHECK(gone.get() == was); // la memoire revient a l'appelant
    CHECK_FALSE(bank.owned(a));
    CHECK(&bank.at(a) == &bank.at(0));
    CHECK(bank.find("essai-retrait-a") < 0);
    CHECK(bank.find("") < 0);
    CHECK(bank.release(a) == nullptr);

    CHECK(bank.resolve("essai-retrait-b", folder) == a); // l'emplacement ressert
    CHECK(bank.count() == count);
    CHECK(bank.resolve("essai-retrait-a", folder) != a); // relue du fichier, ailleurs

    // Le moteur dit s'il cite encore un indice.
    Synth synth(1);
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::ofOp(2, op::table))] = static_cast<float>(a);
    synth.loadPatch(patch);
    CHECK(synth.usesTable(a));
    synth.setParam(param::ofOp(2, op::table), 0.0f);
    CHECK_FALSE(synth.usesTable(a));
}

TEST_CASE("l'encodeur TBL parcourt le dossier de la table, Ctrl change de dossier, un fichier refuse est saute")
{
    const auto folder = freshFolder("parcours");
    fs::create_directories(folder / "tiers" / "essai-tbl");
    fs::create_directories(folder / "essai-zzz");
    writeWav(folder / "tiers" / "essai-tbl" / "a.wav", twoCycles());
    std::ofstream(folder / "tiers" / "essai-tbl" / "b.wav") << "pas un wav";
    writeWav(folder / "tiers" / "essai-tbl" / "c.wav", twoCycles());
    writeWav(folder / "essai-zzz" / "seule.wav", twoCycles());

    host::Facade facade;
    facade.setTableFolder(folder);
    Patch patch = defaultPatch();
    const int id = param::ofOp(0, op::table);
    REQUIRE(facade.page().ids[0] == id);
    auto& bank = tableBank();
    const auto turn = [&](int steps, bool alt)
    {
        const auto change = facade.turn(0, steps, false, patch, alt);
        if (change)
            patch.params[static_cast<std::size_t>(change->id)] = change->value;
        return change.has_value();
    };
    const auto name = [&] { return bank.name(static_cast<int>(patch.params[static_cast<std::size_t>(id)])); };

    // Ctrl + un cran : premiere table du dossier suivant, lue a ce moment.
    CHECK(bank.find("essai-tbl/a") < 0);
    REQUIRE(turn(host::Facade::notch, true));
    CHECK(name() == "essai-tbl/a");
    // Un cran : la voisine ; b.wav est refuse, donc saute.
    REQUIRE(turn(host::Facade::notch, false));
    CHECK(name() == "essai-tbl/c");
    CHECK_FALSE(turn(host::Facade::notch, false)); // bout du dossier
    REQUIRE(turn(-host::Facade::notch, false));
    CHECK(name() == "essai-tbl/a"); // b reste saute au retour
    REQUIRE(turn(host::Facade::notch, true));
    CHECK(name() == "essai-zzz/seule");
    CHECK_FALSE(turn(host::Facade::notch, true)); // dernier dossier
    REQUIRE(turn(-host::Facade::notch, true)); // un dossier par cran, premiere table
    CHECK(name() == "essai-tbl/a");
    REQUIRE(turn(-host::Facade::notch, true));
    CHECK(name() == factoryTableName(0)); // retour a l'usine
}

TEST_CASE("un patch cite une table de fichier par son nom")
{
    const auto folder = freshFolder("patch");
    writeWav(folder / "essai-patch.wav", twoCycles());
    const char* text = R"({ "params": { "op2.table": "essai-patch" } })";
    CHECK_THROWS_AS(parsePatch(text), PatchError); // sans dossier, la table est inconnue
    const Patch p = parsePatch(text, folder);
    const int index = static_cast<int>(p.params[static_cast<std::size_t>(param::ofOp(1, op::table))]);
    CHECK(tableBank().name(index) == "essai-patch");
    CHECK_THROWS_AS(parsePatch(R"({ "params": { "op1.table": "essai-absente" } })", folder), PatchError);
}

TEST_CASE("la position balaie une table a plusieurs cycles")
{
    // harmo, la 110 Hz : l'harmonique 5 (550 Hz) est absent a la position 0,
    // present a la position 1.
    const auto fifth = [](float position) {
        Synth synth;
        Patch p = testing::singleSine();
        p.params[static_cast<std::size_t>(param::ofOp(0, op::table))] = static_cast<float>(tableBank().find("harmo"));
        p.params[static_cast<std::size_t>(param::ofOp(0, op::position))] = position;
        synth.loadPatch(p);
        synth.noteOn(45, 1.0f);
        const auto out = testing::run(synth, 200);
        return testing::tone(out, 550.0, sampleRate, 4800) / testing::tone(out, 110.0, sampleRate, 4800);
    };
    CHECK(fifth(0.0f) < 0.01f);
    CHECK(fifth(1.0f) > 0.1f);
    CHECK(fifth(0.03f) < fifth(0.06f)); // entre deux cycles, le fondu
}

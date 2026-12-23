#include "engine/TableBank.h"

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

    // WAV mono : PCM 16 bits, ou flottant 32 bits.
    void writeWav(const fs::path& path, const std::vector<float>& samples, bool floating = false)
    {
        std::ofstream f(path, std::ios::binary);
        const std::uint32_t width = floating ? 4 : 2;
        const auto bytes = static_cast<std::uint32_t>(samples.size()) * width;
        f.write("RIFF", 4);
        put(f, 36 + bytes, 4);
        f.write("WAVEfmt ", 8);
        put(f, 16, 4);
        put(f, floating ? 3 : 1, 2);
        put(f, 1, 2);
        put(f, 48000, 4);
        put(f, 48000 * width, 4);
        put(f, width, 2);
        put(f, width * 8, 2);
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

TEST_CASE("un fichier qui n'est pas au format leve TableError")
{
    const auto folder = freshFolder("refus");
    CHECK_THROWS_AS(readWavetableFile(folder / "absent.wav"), TableError);
    writeWav(folder / "court.wav", std::vector<float>(1000, 0.1f));
    CHECK_THROWS_AS(readWavetableFile(folder / "court.wav"), TableError);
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
    CHECK(&bank.at(-1) == &bank.at(0)); // hors de la banque : le sinus
    CHECK(&bank.at(100000) == &bank.at(0));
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

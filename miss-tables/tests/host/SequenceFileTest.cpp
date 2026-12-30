#include "host/SequenceFile.h"

#include "engine/Params.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

namespace seq = misstables::host::seq;

namespace
{
    std::filesystem::path scratch(const char* name)
    {
        const auto folder = std::filesystem::temp_directory_path() / "miss-tables-seq-test" / name;
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);
        return folder;
    }

    seq::Bank sample()
    {
        seq::Bank bank;
        seq::Set& a1 = bank["A01"];
        auto& p1 = a1[static_cast<std::size_t>(seq::trackOfPart(0))];
        p1.length = 32;
        p1.steps[0].notes[0] = 48;
        p1.steps[0].count = 1;
        p1.steps[19].notes = {48, 51, 55, 0};
        p1.steps[19].count = 3;
        p1.steps[19].velocity = 90;
        p1.steps[19].length = 2.5f;
        p1.steps[19].pressure = 64;
        auto& t13 = a1[12];
        t13.length = 5;
        t13.steps[4].notes[0] = 60;
        t13.steps[4].count = 1;
        t13.steps[4].length = 0.1f;
        bank["H16"][static_cast<std::size_t>(seq::trackOfPart(1))].length = 128;
        return bank;
    }
}

TEST_CASE("fichier des sequences : nom de pattern de A01 a H16", "[host][seqfile]")
{
    REQUIRE(seq::validPattern("A01"));
    REQUIRE(seq::validPattern("H16"));
    REQUIRE(seq::validPattern("C10"));
    REQUIRE_FALSE(seq::validPattern("A00"));
    REQUIRE_FALSE(seq::validPattern("A17"));
    REQUIRE_FALSE(seq::validPattern("I01"));
    REQUIRE_FALSE(seq::validPattern("a01"));
    REQUIRE_FALSE(seq::validPattern("A1"));
}

TEST_CASE("fichier des sequences : ecrit puis relu a l'identique", "[host][seqfile]")
{
    const seq::Bank bank = sample();
    const std::string text = seq::bankJson(bank);
    seq::Bank back;
    REQUIRE(seq::parseBank(text, back).empty());
    REQUIRE(back.size() == 2);
    REQUIRE(back.at("A01") == bank.at("A01"));
    REQUIRE(back.at("H16") == bank.at("H16"));
    // Les tracks de depart ne sont pas ecrites, ni les decimales du flottant.
    REQUIRE(text.find("\"part1\"") != std::string::npos);
    REQUIRE(text.find("\"13\"") != std::string::npos);
    REQUIRE(text.find("\"1\": {\n          \"length\"") == std::string::npos);
    REQUIRE(text.find("\"len\": 0.1,") != std::string::npos);
}

TEST_CASE("fichier des sequences : lu depuis le texte du cadrage", "[host][seqfile]")
{
    seq::Bank bank;
    const std::string error = seq::parseBank(R"({ "version": 1, "patterns": { "B02": { "tracks": {
        "part2": { "length": 16, "steps": { "1": { "notes": [36] }, "16": { "notes": [36, 43], "vel": 127, "len": 0.5, "at": 10 } } } } } } })", bank);
    REQUIRE(error.empty());
    const auto& s = bank.at("B02")[17];
    REQUIRE(s.steps[0].trig());
    REQUIRE(s.steps[0].velocity == 100);
    REQUIRE(s.steps[0].length == 1.0f);
    REQUIRE(s.steps[15].count == 2);
    REQUIRE(s.steps[15].notes[1] == 43);
    REQUIRE(s.steps[15].pressure == 10);
    REQUIRE_FALSE(s.steps[1].trig());
}

TEST_CASE("fichier des sequences : un fichier fautif est refuse en entier, la banque reste", "[host][seqfile]")
{
    seq::Bank bank = sample();
    const auto refused = [&bank](const char* text)
    {
        const std::string error = seq::parseBank(text, bank);
        return !error.empty() && bank.size() == 2;
    };
    REQUIRE(refused("pas du json"));
    REQUIRE(refused(R"({ "patterns": {} })"));                                                              // sans version
    REQUIRE(refused(R"({ "version": 2, "patterns": {} })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "Z01": { "tracks": {} } } })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "17": {} } } } })"));             // les parties s'appellent part1, part2
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "part3": {} } } } })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "length": 129 } } } } })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "length": 8, "steps": { "9": { "notes": [60] } } } } } } })")); // au-dela de la longueur
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "steps": { "1": { "vel": 100 } } } } } } })"));                 // sans notes
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "steps": { "1": { "notes": [1, 2, 3, 4, 5] } } } } } } })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "steps": { "1": { "notes": [128] } } } } } } })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "steps": { "1": { "notes": [60], "vel": 0 } } } } } } })"));
    REQUIRE(refused(R"({ "version": 1, "patterns": { "A01": { "tracks": { "1": { "steps": { "1": { "notes": [60], "prob": 50 } } } } } } })")); // cle inconnue (33.C)

    REQUIRE(seq::parseBank(R"({ "version": 1, "patterns": {} })", bank).empty());
    REQUIRE(bank.empty());
}

TEST_CASE("fichier des sequences : absent = banque vide, ecrit puis relu sur le disque", "[host][seqfile]")
{
    const auto file = scratch("disk") / "solaris.seq.json";
    seq::Bank bank = sample();
    REQUIRE(seq::loadBank(file, bank).empty());
    REQUIRE(bank.empty());

    REQUIRE(seq::saveBank(file, sample()));
    REQUIRE_FALSE(std::filesystem::exists(file.string() + ".tmp"));
    REQUIRE(seq::loadBank(file, bank).empty());
    REQUIRE(bank.at("A01") == sample().at("A01"));

    std::ofstream(file) << "{";
    REQUIRE_FALSE(seq::loadBank(file, bank).empty());
    REQUIRE(bank.size() == 2); // la banque en place reste
    REQUIRE_FALSE(seq::saveBank(scratch("disk") / "absent" / "x.seq.json", bank));
}

TEST_CASE("fichier des sequences : verrous ecrits par nom de reglage et relus a l'identique", "[host][seqfile][locks]")
{
    const int cutoff = misstables::findParam("filter1.cutoff");
    REQUIRE(cutoff >= 0);
    REQUIRE(misstables::lockable(cutoff));
    REQUIRE_FALSE(misstables::lockable(misstables::findParam("fx1.type")));
    REQUIRE_FALSE(misstables::lockable(-1));

    seq::Bank bank = sample();
    auto& p1 = bank["A01"][static_cast<std::size_t>(seq::trackOfPart(0))];
    const auto& info = misstables::paramTable()[static_cast<std::size_t>(cutoff)];
    const float value = info.min + (info.max - info.min) * 0.42f;
    REQUIRE(seq::setLock(p1, 0, cutoff, value));
    const std::string text = seq::bankJson(bank);
    REQUIRE(text.find("\"locks\"") != std::string::npos);
    REQUIRE(text.find("\"filter1.cutoff\"") != std::string::npos);
    seq::Bank read;
    REQUIRE(seq::parseBank(text, read).empty());
    const auto& back = read["A01"][static_cast<std::size_t>(seq::trackOfPart(0))];
    REQUIRE(back.steps[0].locked == 1u);
    REQUIRE(back.lockParams[0] == cutoff);
    REQUIRE(back.steps[0].locks[0] == value);
    REQUIRE(seq::bankJson(read) == text);

    // Refus : reglage inconnu, effet d'une case, valeur hors plage, track de la DT2.
    const auto refused = [](const std::string& track, const std::string& locks) {
        seq::Bank out;
        const std::string json = R"({"version":1,"patterns":{"A01":{"tracks":{")" + track
                                 + R"(":{"length":16,"steps":{"1":{"notes":[48],"locks":)" + locks + "}}}}}}}";
        return !seq::parseBank(json, out).empty() && out.empty();
    };
    REQUIRE_FALSE(refused("part1", "{}"));
    REQUIRE(refused("part1", R"({"nope.cutoff":1})"));
    REQUIRE(refused("part1", R"({"fx1.type":1})"));
    REQUIRE(refused("part1", R"({"filter1.cutoff":1e9})"));
    REQUIRE(refused("part1", R"({"filter1.cutoff":"open"})"));
    REQUIRE(refused("3", R"({"filter1.cutoff":)" + std::to_string(value) + "}"));

    // Tracks de la DT2 (33.G) : verrous en CC, "cc<numero>".
    seq::Bank dt;
    auto& t3 = dt["B02"][2];
    t3.steps[0].notes[0] = 36;
    t3.steps[0].count = 1;
    REQUIRE(seq::setLock(t3, 0, 74, 100.0f));
    const std::string ccText = seq::bankJson(dt);
    REQUIRE(ccText.find("\"cc74\"") != std::string::npos);
    seq::Bank ccRead;
    REQUIRE(seq::parseBank(ccText, ccRead).empty());
    REQUIRE(ccRead["B02"][2] == t3);
    REQUIRE(refused("3", R"({"cc128":1})"));
    REQUIRE(refused("3", R"({"cc74":128})"));
    REQUIRE(refused("part1", R"({"cc74":1})"));
}

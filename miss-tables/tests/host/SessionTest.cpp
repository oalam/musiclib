#include "host/Session.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

namespace mh = misstables::host;

namespace
{
    // Dossier vide, propre a un test.
    std::filesystem::path scratch(const char* name)
    {
        const auto folder = std::filesystem::temp_directory_path() / "miss-tables-session-test" / name;
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);
        return folder;
    }
}

TEST_CASE("session de depart : aucun patch, canaux 13 et 14, niveau plein, centre", "[host][session]")
{
    const mh::Session s;
    REQUIRE(s.parts[0].patch.empty());
    REQUIRE(s.parts[1].patch.empty());
    REQUIRE(s.parts[0].channel == 13);
    REQUIRE(s.parts[1].channel == 14);
    REQUIRE(s.parts[1].level == 1.0f);
    REQUIRE(s.parts[1].pan == 0.0f);
}

TEST_CASE("session : ecrite puis relue a l'identique", "[host][session]")
{
    mh::Session s;
    s.parts[0] = {"/p/bass/rolling.json", 5, 0.75f, -0.5f};
    s.parts[1] = {"/p/lead/cri \"fm\".json", 16, 0.25f, 1.0f};
    const mh::Session back = mh::parseSession(mh::sessionJson(s));
    for (std::size_t p = 0; p < s.parts.size(); ++p)
    {
        REQUIRE(back.parts[p].patch == s.parts[p].patch);
        REQUIRE(back.parts[p].channel == s.parts[p].channel);
        REQUIRE(back.parts[p].level == s.parts[p].level);
        REQUIRE(back.parts[p].pan == s.parts[p].pan);
    }
}

TEST_CASE("session : gain de sortie, 12 dB sans la cle, borne de 0 a 24", "[host][session][gain]")
{
    REQUIRE(mh::Session{}.gainDb == 12.0f);
    REQUIRE(mh::parseSession(R"({"parts": []})").gainDb == 12.0f);
    REQUIRE(mh::parseSession(R"({"gain": 6.0})").gainDb == 6.0f); // sans "parts" : lu quand meme
    REQUIRE(mh::parseSession(R"({"gain": 40})").gainDb == 24.0f);
    REQUIRE(mh::parseSession(R"({"gain": -3})").gainDb == 0.0f);
    REQUIRE(mh::parseSession(R"({"gain": "fort"})").gainDb == 12.0f);
    mh::Session s;
    s.gainDb = 18.0f;
    REQUIRE(mh::parseSession(mh::sessionJson(s)).gainDb == 18.0f);
    REQUIRE(std::abs(mh::gainFactor(12.0f) - 3.981f) < 0.001f);
    REQUIRE(mh::gainFactor(0.0f) == 1.0f);
}

TEST_CASE("sortie de l'hote : ecretage doux, tel quel sous le genou, jamais au plein niveau", "[host][session][gain]")
{
    REQUIRE(mh::softClip(0.5f) == 0.5f);
    REQUIRE(mh::softClip(-0.7f) == -0.7f);
    REQUIRE(mh::softClip(0.8f) < 0.8f);
    REQUIRE(mh::softClip(0.8f) > 0.78f); // continu au genou
    REQUIRE(mh::softClip(10.0f) <= 1.0f);
    REQUIRE(mh::softClip(1.0f) < 1.0f);
    REQUIRE(mh::softClip(-4.0f) == -mh::softClip(4.0f));
    REQUIRE(mh::softClip(0.9f) > mh::softClip(0.8f)); // croissant
}

TEST_CASE("session : texte mal forme, cles absentes, valeurs hors plage", "[host][session]")
{
    REQUIRE(mh::parseSession("{ pas du json").parts[1].channel == 14);
    REQUIRE(mh::parseSession("[1, 2]").parts[0].channel == 13);

    // Une seule partie decrite : la seconde garde ses valeurs de depart.
    const auto one = mh::parseSession(R"({"parts": [{"patch": "/a.json"}]})");
    REQUIRE(one.parts[0].patch == "/a.json");
    REQUIRE(one.parts[0].channel == 13);
    REQUIRE(one.parts[1].patch.empty());

    const auto wild = mh::parseSession(R"({"parts": [{"channel": 0, "level": 3, "pan": -7},
                                                      {"channel": 17, "patch": 12, "level": "fort"}, {"patch": "/c.json"}]})");
    REQUIRE(wild.parts[0].channel == 13);
    REQUIRE(wild.parts[0].level == 1.0f);
    REQUIRE(wild.parts[0].pan == -1.0f);
    REQUIRE(wild.parts[1].channel == 14);
    REQUIRE(wild.parts[1].patch.empty());
    REQUIRE(wild.parts[1].level == 1.0f);
}

TEST_CASE("session : fichier ecrit et relu, dossier cree au besoin", "[host][session]")
{
    const auto folder = scratch("write") / "sous" / "dossier";
    mh::Session s;
    s.parts[1].patch = "/p/lead/cri-fm.json";
    s.parts[1].channel = 9;
    REQUIRE(mh::saveSession(folder, s));
    REQUIRE(std::filesystem::is_regular_file(folder / "session.json"));
    REQUIRE_FALSE(std::filesystem::exists(folder / "session.json.tmp"));
    const auto back = mh::loadSession(folder);
    REQUIRE(back.parts[1].patch == "/p/lead/cri-fm.json");
    REQUIRE(back.parts[1].channel == 9);
}

TEST_CASE("session : l'ancien last-patch.txt est relu tant que session.json n'existe pas", "[host][session]")
{
    const auto folder = scratch("legacy");
    REQUIRE(mh::loadSession(folder).parts[0].patch.empty()); // rien : session de depart

    std::ofstream(folder / "last-patch.txt") << "/p/bass/rolling.json\n";
    auto s = mh::loadSession(folder);
    REQUIRE(s.parts[0].patch == "/p/bass/rolling.json");
    REQUIRE(s.parts[1].patch.empty());

    s.parts[0].patch = "/p/acid/steiner.json";
    REQUIRE(mh::saveSession(folder, s));
    REQUIRE(mh::loadSession(folder).parts[0].patch == "/p/acid/steiner.json"); // session.json fait foi
}

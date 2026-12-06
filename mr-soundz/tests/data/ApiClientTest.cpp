#include "data/ApiClient.h"

#include <catch2/catch_test_macros.hpp>

using mrsoundz::ApiError;

TEST_CASE ("parseCells lit les cases de l'API", "[data][api]")
{
    const auto result = mrsoundz::parseCells (R"([
        {"folder": "DRUMS/BD/HARD", "branch": "DRUMS", "code": "BD", "sub": "HARD", "quota": 16,
         "candidates": 82, "selected": 39, "keep": 39, "drop": 0, "to_listen": 3, "flagged": 14, "reserve": 770},
        {"folder": "VX", "branch": "VX", "code": "VX", "sub": "", "quota": null,
         "candidates": 5, "selected": 0, "keep": 0, "drop": 0, "to_listen": 0, "flagged": 0}
    ])");

    REQUIRE (result.ok());
    REQUIRE (result.items.size() == 2);
    REQUIRE (result.items[0].folder == "DRUMS/BD/HARD");
    REQUIRE (result.items[0].candidates == 82);
    REQUIRE (result.items[0].selected == 39);
    REQUIRE (result.items[0].toListen == 3);
    REQUIRE (result.items[1].folder == "VX");
}

TEST_CASE ("parseEntries lit les candidats, champs nuls compris", "[data][api]")
{
    const auto result = mrsoundz::parseEntries (R"([
        {"source": "packs/Kit A/Kick 35 E.wav", "name": "BD E Bounce 35 hcf", "duration": 0.282,
         "status": "keep", "selected": true, "bpm": null, "stars": null, "note": "E", "tags": ["hardcore"]},
        {"source": "loops/Break 170.wav", "name": "BR 170 Break", "duration": null,
         "status": "pending", "selected": false, "bpm": 170, "stars": 2, "note": null}
    ])");

    REQUIRE (result.ok());
    REQUIRE (result.items.size() == 2);

    const auto& kick = result.items[0];
    REQUIRE (kick.source == "packs/Kit A/Kick 35 E.wav");
    REQUIRE (kick.name == "BD E Bounce 35 hcf");
    REQUIRE (kick.duration == 0.282);
    REQUIRE (kick.status == "keep");
    REQUIRE (kick.selected);
    REQUIRE (kick.bpm == 0);
    REQUIRE (kick.stars == 0);
    REQUIRE (kick.note == "E");

    const auto& loop = result.items[1];
    REQUIRE (loop.duration == 0.0);
    REQUIRE (loop.bpm == 170);
    REQUIRE (loop.stars == 2);
    REQUIRE (loop.note.isEmpty());
    REQUIRE_FALSE (loop.selected);
}

TEST_CASE ("une reponse mal formee donne une erreur typee", "[data][api]")
{
    for (const auto* json : { "pas du json", R"({"detail": "case inconnue"})", "[1, 2]", "" })
    {
        const auto result = mrsoundz::parseEntries (json);
        REQUIRE_FALSE (result.ok());
        REQUIRE (result.error->kind == ApiError::Kind::malformed);
        REQUIRE (result.items.empty());
    }
}

TEST_CASE ("une API injoignable donne une erreur typee", "[data][api]")
{
    const juce::ScopedJuceInitialiser_GUI juce_runtime;
    mrsoundz::ApiClient client ("http://127.0.0.1:1");   // port ferme

    std::optional<mrsoundz::ApiResult<mrsoundz::Cell>> received;
    client.fetchCells ([&] (mrsoundz::ApiResult<mrsoundz::Cell> result) { received = std::move (result); });

    for (int i = 0; i < 600 && ! received.has_value(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

    REQUIRE (received.has_value());
    REQUIRE_FALSE (received->ok());
    REQUIRE (received->error->kind == ApiError::Kind::unreachable);
}

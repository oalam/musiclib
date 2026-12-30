#include "host/Remote.h"

#include <catch2/catch_test_macros.hpp>

using namespace misstables::host;
using Kind = remote::Command::Kind;

namespace
{
    constexpr std::uint8_t cc16 = 0xbf; // CC sur le canal 16
}

TEST_CASE("commandes de la MK2 : partie, zone et page sur le canal 16", "[remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 102, 1, c));
    CHECK(c.kind == Kind::part);
    CHECK(c.index == 1);
    CHECK_FALSE(remote::fromMidi(cc16, 102, 2, c)); // deux parties seulement

    REQUIRE(remote::fromMidi(cc16, 103, 7, c));
    CHECK(c.kind == Kind::zone);
    CHECK(c.index == 7);
    CHECK_FALSE(remote::fromMidi(cc16, 103, 8, c));

    REQUIRE(remote::fromMidi(cc16, 104, 1, c));
    CHECK(c.kind == Kind::page);
    CHECK(c.steps == 1);
    REQUIRE(remote::fromMidi(cc16, 104, 127, c));
    CHECK(c.steps == -1);
    CHECK_FALSE(remote::fromMidi(cc16, 104, 0, c));
}

TEST_CASE("commandes de la MK2 : tours d'encodeur en relatif, trois echelles", "[remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 16, 5, c));
    CHECK(c.kind == Kind::turn);
    CHECK(c.index == 0);
    CHECK(c.steps == 5);
    CHECK(c.scale == remote::Command::Scale::raw);

    REQUIRE(remote::fromMidi(cc16, 23, 65, c)); // encodeur 8, de 63 pas vers la gauche
    CHECK(c.index == 7);
    CHECK(c.steps == -63);

    REQUIRE(remote::fromMidi(cc16, 26, 126, c)); // encodeur 3, pas acceleres
    CHECK(c.index == 2);
    CHECK(c.steps == -2);
    CHECK(c.scale == remote::Command::Scale::fast);

    REQUIRE(remote::fromMidi(cc16, 39, 1, c)); // encodeur 8, reglage fin
    CHECK(c.index == 7);
    CHECK(c.scale == remote::Command::Scale::fine);

    REQUIRE(remote::fromMidi(cc16, 47, 127, c)); // encodeur 8, CONTROL tenu (slice 25)
    CHECK(c.index == 7);
    CHECK(c.steps == -1);
    CHECK(c.scale == remote::Command::Scale::alt);

    CHECK_FALSE(remote::fromMidi(cc16, 16, 0, c));  // sans effet
    CHECK_FALSE(remote::fromMidi(cc16, 16, 64, c));
}

TEST_CASE("commandes de la MK2 : le reste suit son chemin de jeu", "[remote]")
{
    remote::Command c;
    c.index = 42;
    CHECK_FALSE(remote::fromMidi(0xbc, 103, 3, c)); // canal 13 : une partie
    CHECK_FALSE(remote::fromMidi(0x9f, 60, 100, c)); // note sur le canal 16
    CHECK_FALSE(remote::fromMidi(cc16, 123, 0, c));  // tout relacher
    CHECK_FALSE(remote::fromMidi(cc16, 1, 64, c));   // molette
    CHECK_FALSE(remote::fromMidi(cc16, 48, 1, c));   // hors table
    CHECK(c.index == 42);                            // out inchange
}

TEST_CASE("commandes de la MK2 : choix du patch", "[remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 105, 127, c)); // BROWSE tenu : la liste
    CHECK(c.kind == remote::Command::Kind::browser);
    CHECK(c.index == 1);
    REQUIRE(remote::fromMidi(cc16, 105, 0, c));
    CHECK(c.index == 0);
    CHECK_FALSE(remote::fromMidi(cc16, 105, 64, c));

    REQUIRE(remote::fromMidi(cc16, 106, 3, c)); // trois crans vers la droite
    CHECK(c.kind == remote::Command::Kind::patch);
    CHECK(c.steps == 3);
    REQUIRE(remote::fromMidi(cc16, 106, 127, c));
    CHECK(c.steps == -1);
    CHECK_FALSE(remote::fromMidi(cc16, 106, 0, c));

    REQUIRE(remote::fromMidi(cc16, 107, 127, c)); // famille precedente
    CHECK(c.kind == remote::Command::Kind::family);
    CHECK(c.steps == -1);
    REQUIRE(remote::fromMidi(cc16, 107, 5, c));
    CHECK(c.steps == 1);
}

TEST_CASE("remote : le CC 108 a 127 affiche la page PERF", "[remote]")
{
    // ARBITRAGES.md, slice 23, proposition 6.
    const std::uint8_t cc16 = 0xb0 | (remote::channel - 1);
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, remote::ccPerf, 127, c));
    CHECK(c.kind == remote::Command::Kind::perf);
    CHECK_FALSE(remote::fromMidi(cc16, remote::ccPerf, 0, c));
    CHECK_FALSE(remote::fromMidi(0xb0, remote::ccPerf, 127, c)); // autre canal
}

TEST_CASE("remote : le CC 109 arme et relache la visee d'un LFO (slice 32.B)", "[remote]")
{
    const std::uint8_t cc16 = 0xb0 | (remote::channel - 1);
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, remote::ccAim, 127, c));
    CHECK(c.kind == remote::Command::Kind::aim);
    CHECK(c.index == 1);
    REQUIRE(remote::fromMidi(cc16, remote::ccAim, 0, c));
    CHECK(c.kind == remote::Command::Kind::aim);
    CHECK(c.index == 0);
    CHECK_FALSE(remote::fromMidi(cc16, remote::ccAim, 64, c));
}

TEST_CASE("remote : un patch demande par son nom, prepare puis applique", "[remote]")
{
    // Slice 28.B.
    using misstables::host::remote::PatchRequest;
    using misstables::host::remote::patchFromSysex;
    PatchRequest request;
    const std::uint8_t prepare[] = {0xf0, 0x7d, 0x04, 0x01, 'p', 'a', 'd', '/', 'b', 'r', 'u', 'm', 'e', 0xf7};
    REQUIRE(patchFromSysex(prepare, sizeof prepare, request));
    CHECK(request.kind == PatchRequest::Kind::prepare);
    CHECK(request.part == 1);
    CHECK(request.name == "pad/brume");

    const std::uint8_t apply[] = {0xf0, 0x7d, 0x05, 0x00, 0xf7};
    REQUIRE(patchFromSysex(apply, sizeof apply, request));
    CHECK(request.kind == PatchRequest::Kind::apply);
    CHECK(request.part == 0);
}

TEST_CASE("remote : un nom de patch ne sort pas de patches/", "[remote]")
{
    using misstables::host::remote::validPatchName;
    CHECK(validPatchName("pad/brume"));
    CHECK(validPatchName("acid/diode-saw"));
    CHECK_FALSE(validPatchName(""));
    CHECK_FALSE(validPatchName("/etc/passwd"));
    CHECK_FALSE(validPatchName("../secret"));
    CHECK_FALSE(validPatchName("pad//brume"));
    CHECK_FALSE(validPatchName("pad/"));
    CHECK_FALSE(validPatchName("pad/brume.json"));
    CHECK_FALSE(validPatchName(std::string(97, 'a')));

    using misstables::host::remote::PatchRequest;
    using misstables::host::remote::patchFromSysex;
    PatchRequest request;
    const std::uint8_t screen[] = {0xf0, 0x7d, 0x01, 0x00, 0x00, 0xf7}; // tranche d'ecran : pas une demande
    CHECK_FALSE(patchFromSysex(screen, sizeof screen, request));
    const std::uint8_t part[] = {0xf0, 0x7d, 0x05, 0x02, 0xf7}; // partie 3
    CHECK_FALSE(patchFromSysex(part, sizeof part, request));
    const std::uint8_t dots[] = {0xf0, 0x7d, 0x04, 0x00, '.', '.', '/', 'x', 0xf7};
    CHECK_FALSE(patchFromSysex(dots, sizeof dots, request));
}

TEST_CASE("remote : le nom du patch en place, rendu a mr-brain", "[remote]")
{
    // Slice 28.C.
    using namespace misstables::host::remote;
    CHECK(patchNameOf("/x/patches", "/x/patches/pad/brume.json") == "pad/brume");
    CHECK(patchNameOf("/x/patches", "/x/patches/pad/../lead/corne.json") == "lead/corne");
    CHECK(patchNameOf("/x/patches", "/x/ailleurs/brume.json").empty()); // hors de patches/
    CHECK(patchNameOf("/x/patches", "/x/patches/pad/brume.txt").empty());
    CHECK(patchNameOf({}, "/x/patches/pad/brume.json").empty());

    const auto body = patchNameSysex(1, stateEdited, "pad/brume");
    REQUIRE(body.size() == 4 + 9);
    CHECK(body[0] == 0x7d);
    CHECK(body[1] == 0x06);
    CHECK(body[2] == 1);
    CHECK(body[3] == 2);
    CHECK(std::string(body.begin() + 4, body.end()) == "pad/brume");
    CHECK(patchNameSysex(0, stateOff, "").size() == 4);
    CHECK(patchNameSysex(0, stateSaved, "../x").size() == 4); // nom irrecevable : vide
}

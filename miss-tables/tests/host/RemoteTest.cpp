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

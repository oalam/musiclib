#include "host/ScreenLink.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

using namespace misstables::host;

TEST_CASE("ecrans vers mr-brain : une tranche de 8 lignes tassee sur 7 bits", "[screenlink]")
{
    std::array<std::uint8_t, screenlink::frameBytes> frame {};
    const int chunk = 3;
    frame[chunk * 256 + 0] = 0x80; // premier octet de la tranche : bit de poids fort seul
    frame[chunk * 256 + 1] = 0x7f;
    frame[chunk * 256 + 6] = 0xff;
    frame[chunk * 256 + 7] = 0x81; // second groupe
    frame[chunk * 256 + 255] = 0xc3; // dernier octet : groupe de 4

    const auto m = screenlink::pack(frame.data(), 1, chunk);
    REQUIRE(m.size() == 297);
    CHECK(m[0] == 0x7d);
    CHECK(m[1] == 0x01);
    CHECK(m[2] == 1);
    CHECK(m[3] == chunk);
    CHECK(m[4] == 0b1000001); // bits de poids fort des octets 0 et 6
    CHECK(m[5] == 0x00);
    CHECK(m[6] == 0x7f);
    CHECK(m[11] == 0x7f);
    CHECK(m[12] == 0b0000001); // second groupe
    CHECK(m[13] == 0x01);
    // 36 groupes pleins (288 octets tasses), puis 252 a 255 : poids forts en 292, octets en 293 a 296.
    CHECK(m[4 + 288] == 0b0001000);
    CHECK(m[296] == 0x43);
    for (const auto byte : m)
        CHECK(byte < 0x80); // rien qu'un SysEx ne porte pas
}

TEST_CASE("ecrans vers mr-brain : une autre tranche n'y laisse rien", "[screenlink]")
{
    std::array<std::uint8_t, screenlink::frameBytes> frame {};
    frame[0] = 0xff;
    const auto m = screenlink::pack(frame.data(), 0, 1);
    for (std::size_t i = screenlink::header; i < m.size(); ++i)
        CHECK(m[i] == 0);
}

#include "host/ScreenLink.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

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

namespace
{
    // Ce que mr-brain reconstruit : applique chaque message a deux ecrans.
    struct Mirror
    {
        std::array<std::array<std::uint8_t, screenlink::frameBytes>, 2> frames {};
        int messages = 0;
        int partials = 0;

        void operator()(const std::uint8_t* m, int size)
        {
            ++messages;
            const bool partial = m[1] == screenlink::kindPartial;
            partials += partial ? 1 : 0;
            const int header = partial ? screenlink::partialHeader : screenlink::header;
            std::vector<std::uint8_t> raw;
            for (int at = header; at < size; at += 8)
                for (int i = 0; i < 7 && at + 1 + i < size; ++i)
                    raw.push_back(static_cast<std::uint8_t>(m[at + 1 + i] | ((m[at] >> i & 1) << 7)));
            const int col = partial ? m[4] : 0;
            const int count = partial ? m[5] : screenlink::rowBytes;
            REQUIRE(static_cast<int>(raw.size()) == screenlink::rows * count);
            auto* band = frames[m[2]].data() + m[3] * screenlink::chunkBytes;
            for (int n = 0; n < screenlink::rows * count; ++n)
                band[(n / count) * screenlink::rowBytes + col + n % count] = raw[static_cast<std::size_t>(n)];
        }
    };
}

TEST_CASE("ecrans vers mr-brain : bande partielle, les colonnes changees seules", "[screenlink]")
{
    std::array<std::uint8_t, screenlink::frameBytes> frame {};
    frame[2 * 256 + 0 * 32 + 5] = 0x81; // tranche 2, ligne 0, colonne 5
    frame[2 * 256 + 7 * 32 + 6] = 0xff; // ligne 7, colonne 6
    const auto p = screenlink::packPartial(frame.data(), 1, 2, 5, 2);
    CHECK(p.size == 6 + 16 + 3); // 16 octets, 3 octets de poids forts
    CHECK(p.data[1] == 0x03);
    CHECK(p.data[2] == 1);
    CHECK(p.data[3] == 2);
    CHECK(p.data[4] == 5);
    CHECK(p.data[5] == 2);
    CHECK(p.data[6] == 0b0000001); // poids fort du premier octet
    CHECK(p.data[7] == 0x01);
    for (int i = 0; i < p.size; ++i)
        CHECK(p.data[static_cast<std::size_t>(i)] < 0x80);
}

TEST_CASE("ecrans vers mr-brain : debit plafonne en octets, l'ecran recu suit", "[screenlink]")
{
    std::array<std::uint8_t, screenlink::frameBytes> left {};
    std::array<std::uint8_t, screenlink::frameBytes> right {};
    screenlink::Pacer pacer;
    Mirror mirror;
    const int hz = 30;
    const auto second = [&] {
        int bytes = 0;
        for (int tick = 0; tick < hz; ++tick)
            bytes += pacer.step({ left.data(), right.data() }, hz, mirror);
        return bytes;
    };

    // Au repos : les 16 tranches redites en une seconde, entieres.
    left[3 * 256 + 40] = 0x55;
    CHECK(second() <= screenlink::maxBytesPerSecond + 2 * 299);
    CHECK(mirror.frames[0] == left);
    mirror.messages = 0;
    second();
    CHECK(mirror.messages == screenlink::restChunksPerSecond);
    CHECK(mirror.partials == 1); // le seul changement est parti en bande partielle

    // Une case de 8 colonnes sur 3 bandes change a chaque passage : 3 x 82 octets x 30
    // = 7 380 octets par seconde, sous le plafond. Tout passe en bandes partielles,
    // a chaque passage.
    mirror.messages = mirror.partials = 0;
    int bytes = 0;
    for (int tick = 0; tick < hz; ++tick)
    {
        for (int chunk = 2; chunk < 5; ++chunk)
            for (int row = 0; row < 8; ++row)
                for (int col = 8; col < 16; ++col)
                    right[static_cast<std::size_t>(chunk * 256 + row * 32 + col)] = static_cast<std::uint8_t>(tick + 1);
        bytes += pacer.step({ left.data(), right.data() }, hz, mirror);
        CHECK(mirror.frames[1] == right); // l'ecran recu est a jour a chaque passage
    }
    CHECK(mirror.partials == 3 * hz);
    CHECK(mirror.messages == mirror.partials);
    CHECK(bytes <= screenlink::maxBytesPerSecond + 2 * 299);

    // Tout l'ecran change sans cesse : le plafond tient, chaque bande passe a son tour.
    bytes = 0;
    for (int tick = 0; tick < hz; ++tick)
    {
        right.fill(static_cast<std::uint8_t>(0x80 + tick));
        bytes += pacer.step({ left.data(), right.data() }, hz, mirror);
    }
    CHECK(bytes <= screenlink::maxBytesPerSecond + 2 * 299);
    second(); // plus rien ne change : l'ecran recu rattrape
    CHECK(mirror.frames[1] == right);
}

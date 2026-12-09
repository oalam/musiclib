#include "mk2/Display.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <vector>

// Memes cas que mk-brain/tests/test_display.py (en-tetes, tranches, bornes).

namespace
{
    /** bytes(range(256)) * n */
    std::vector<std::uint8_t> ramp (int repeats)
    {
        std::vector<std::uint8_t> out;
        for (int r = 0; r < repeats; ++r)
            for (int v = 0; v < 256; ++v)
                out.push_back ((std::uint8_t) v);
        return out;
    }
}

TEST_CASE ("ecran : 256 x 64, 2048 octets, 8 tranches de 256", "[mk2][display]")
{
    CHECK (mk2::frameBytes == 2048);
    CHECK (mk2::chunkBytes == 256);
    CHECK (mk2::chunkCount == 8);
    CHECK (mk2::chunkReportBytes == 265);
}

TEST_CASE ("image entiere : 8 rapports, en-tete et lignes de chaque tranche", "[mk2][display]")
{
    const auto frame = ramp (8);
    const auto reports = mk2::frameReports (1, frame);
    REQUIRE (reports.size() == 8);
    for (std::size_t i = 0; i < reports.size(); ++i)
    {
        const std::array<std::uint8_t, 9> header { 0xE1, 0, 0, (std::uint8_t) (8 * i), 0, 0x20, 0, 0x08, 0 };
        CHECK (std::equal (header.begin(), header.end(), reports[i].begin()));
        CHECK (std::equal (reports[i].begin() + 9, reports[i].end(), frame.begin() + (std::ptrdiff_t) (256 * i)));
    }
}

TEST_CASE ("tranche : en-tete de la derniere tranche de l'ecran gauche", "[mk2][display]")
{
    const auto rows = ramp (1);
    const auto report = mk2::chunkReport (0, 7, rows);
    const std::array<std::uint8_t, 9> header { 0xE0, 0, 0, 56, 0, 32, 0, 8, 0 };
    CHECK (std::equal (header.begin(), header.end(), report.begin()));
    CHECK (std::equal (rows.begin(), rows.end(), report.begin() + 9));
}

TEST_CASE ("ecran, tranche ou taille invalide : DisplayError", "[mk2][display]")
{
    const auto rows = ramp (1);
    const std::vector<std::uint8_t> frame ((std::size_t) mk2::frameBytes, 0);

    CHECK_THROWS_AS (mk2::frameReports (2, frame), mk2::DisplayError);
    CHECK_THROWS_AS (mk2::frameReports (0, std::vector<std::uint8_t> { 0 }), mk2::DisplayError);
    CHECK_THROWS_AS (mk2::chunkReport (2, 0, rows), mk2::DisplayError);
    CHECK_THROWS_AS (mk2::chunkReport (-1, 0, rows), mk2::DisplayError);
    CHECK_THROWS_AS (mk2::chunkReport (0, 8, rows), mk2::DisplayError);
    CHECK_THROWS_AS (mk2::chunkReport (0, 0, std::span (rows).first (255)), mk2::DisplayError);
    CHECK_NOTHROW (mk2::chunkReport (0, 0, rows));
}

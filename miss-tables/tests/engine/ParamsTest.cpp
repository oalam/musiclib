#include "engine/Params.h"

#include <catch2/catch_test_macros.hpp>

#include <set>

using namespace misstables;

TEST_CASE("chaque parametre a un nom unique et une plage coherente")
{
    const auto& table = paramTable();
    REQUIRE(table.size() == static_cast<std::size_t>(param::count));
    std::set<std::string> names;
    for (const auto& p : table)
    {
        CHECK(names.insert(p.name).second);
        CHECK(p.min <= p.def);
        CHECK(p.def <= p.max);
    }
}

TEST_CASE("un parametre se trouve par son nom")
{
    CHECK(findParam("op1.ratio") == param::ofOp(0, op::ratio));
    CHECK(findParam("op4.env.release") == param::ofOp(3, op::release));
    CHECK(findParam("amp.level") == param::ampLevel);
    CHECK(findParam("matrix.position") == param::matrixPosition);
    CHECK(findParam("op5.ratio") == -1);
}

TEST_CASE("la table d'un operateur n'est pas un parametre continu")
{
    const auto& table = paramTable();
    CHECK_FALSE(table[static_cast<std::size_t>(param::ofOp(0, op::table))].continuous);
    CHECK(table[static_cast<std::size_t>(param::matrixPosition)].continuous);
}

TEST_CASE("source : 32 cases a la suite, les quatre premieres sous leurs noms de Plaits")
{
    const auto& table = paramTable();
    CHECK(findParam("source.harmonics") == param::ofSourceCase(0));
    CHECK(findParam("source.aux") == param::ofSourceCase(3));
    CHECK(findParam("source.m5") == param::ofSourceCase(4));
    CHECK(findParam("source.m32") == param::ofSourceCase(numSourceCases - 1));
    CHECK(findParam("source.m4") == -1);  // la case 4 s'appelle source.aux ; m1 a m4 se lisent dans un patch seulement
    CHECK(findParam("source.m33") == -1);
    CHECK(findParam("source.level") == param::srcLevel);
    CHECK(param::srcLevel == param::ofSourceCase(numSourceCases));
    for (int c = 4; c < numSourceCases; ++c)
    {
        const ParamInfo& info = table[static_cast<std::size_t>(param::ofSourceCase(c))];
        CHECK(info.continuous); // destination de route
        CHECK(info.min == 0.0f);
        CHECK(info.max == 1.0f);
        CHECK(info.def == 0.0f);
    }
    CHECK(param::isSourceCase(param::srcHarmonics));
    CHECK_FALSE(param::isSourceCase(param::srcPitch));
    CHECK_FALSE(param::isSourceCase(param::srcLevel));
}

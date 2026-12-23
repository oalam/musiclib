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

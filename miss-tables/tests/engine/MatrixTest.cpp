#include "engine/Matrix.h"

#include <catch2/catch_approx.hpp>
#include <array>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;

namespace
{
    constexpr std::size_t cell(int source, int target) { return static_cast<std::size_t>(cellIndex(source - 1, target - 1)); }

    MatrixList paraThenStack()
    {
        MatrixList list;
        list.slots[0].used = true;
        matrixPreset("PARA", list.slots[0].state);
        list.slots[1].used = true;
        matrixPreset("STACK", list.slots[1].state);
        return list;
    }
}

TEST_CASE("les prereglages d'usine suivent la spec")
{
    MatrixState s;
    REQUIRE(matrixPreset("PARA", s));
    CHECK(s.out == std::array<float, 4>{1.0f, 1.0f, 1.0f, 1.0f});
    for (const float d : s.depth)
        CHECK(d == 0.0f);

    REQUIRE(matrixPreset("STACK", s));
    CHECK(s.depth[cell(4, 3)] > 0.0f);
    CHECK(s.depth[cell(3, 2)] > 0.0f);
    CHECK(s.depth[cell(2, 1)] > 0.0f);
    CHECK(s.depth[cell(4, 4)] == 0.0f);
    CHECK(s.out == std::array<float, 4>{1.0f, 0.0f, 0.0f, 0.0f});

    REQUIRE(matrixPreset("STACK FB", s));
    CHECK(s.depth[cell(4, 4)] > 0.0f);
    REQUIRE(matrixPreset("2 X 2", s));
    CHECK(s.out == std::array<float, 4>{1.0f, 0.0f, 1.0f, 0.0f});
    REQUIRE(matrixPreset("3 > 1", s));
    CHECK(s.depth[cell(4, 1)] > 0.0f);
    REQUIRE(matrixPreset("2 > 1 + 1", s));
    CHECK(s.out == std::array<float, 4>{1.0f, 0.0f, 0.0f, 1.0f});
    CHECK_FALSE(matrixPreset("INCONNU", s));
}

TEST_CASE("la position glisse d'un emplacement au suivant")
{
    const auto list = paraThenStack();
    const float full = list.slots[1].state.depth[cell(2, 1)];

    CHECK(list.at(1.0f).depth[cell(2, 1)] == 0.0f);
    CHECK(list.at(1.0f).out[1] == 1.0f);
    // SPEC : position 1.5, sorties de 2, 3 et 4 a moitie, modulations a moitie
    const auto half = list.at(1.5f);
    CHECK(half.depth[cell(2, 1)] == Approx(0.5f * full));
    CHECK(half.out[0] == Approx(1.0f));
    CHECK(half.out[1] == Approx(0.5f));
    CHECK(list.at(2.0f).depth[cell(2, 1)] == Approx(full));
    CHECK(list.at(2.0f).out[3] == 0.0f);
    // hors bornes : borne
    CHECK(list.at(0.0f).out[1] == 1.0f);
    CHECK(list.at(8.0f).out[1] == 0.0f);
}

TEST_CASE("un emplacement vide est saute")
{
    MatrixList list;
    list.slots[0].used = true;
    matrixPreset("PARA", list.slots[0].state);
    list.slots[3].used = true;
    matrixPreset("STACK", list.slots[3].state);
    CHECK(list.usedCount() == 2);
    CHECK(list.at(2.0f).out[1] == 0.0f); // la position 2 est le 2e emplacement utilise
    CHECK(MatrixList{}.at(1.0f).out[0] == 0.0f);
}

TEST_CASE("un changement de type passe par zero a mi-course")
{
    MatrixList list;
    list.slots[0].used = true;
    list.slots[1].used = true;
    list.slots[0].state.depth[cell(2, 1)] = 0.8f;
    list.slots[0].state.type[cell(2, 1)] = CellType::phase;
    list.slots[1].state.depth[cell(2, 1)] = 0.6f;
    list.slots[1].state.type[cell(2, 1)] = CellType::ring;

    CHECK(list.at(1.25f).depth[cell(2, 1)] == Approx(0.4f));
    CHECK(list.at(1.25f).type[cell(2, 1)] == CellType::phase);
    CHECK(list.at(1.5f).depth[cell(2, 1)] == Approx(0.0f).margin(1.0e-6));
    CHECK(list.at(1.75f).depth[cell(2, 1)] == Approx(0.3f));
    CHECK(list.at(1.75f).type[cell(2, 1)] == CellType::ring);
}

TEST_CASE("une case a zero prend le type de sa voisine, sans creux")
{
    MatrixList list;
    list.slots[0].used = true;
    list.slots[1].used = true;
    list.slots[1].state.depth[cell(2, 1)] = 0.6f;
    list.slots[1].state.type[cell(2, 1)] = CellType::ring;
    CHECK(list.at(1.25f).depth[cell(2, 1)] == Approx(0.15f));
    CHECK(list.at(1.25f).type[cell(2, 1)] == CellType::ring);
}

TEST_CASE("RING et HYDRA portent leurs types de case")
{
    MatrixState s;
    REQUIRE(matrixPreset("RING", s));
    CHECK(s.type[static_cast<std::size_t>(cellIndex(1, 0))] == CellType::ring);
    CHECK(s.type[static_cast<std::size_t>(cellIndex(3, 2))] == CellType::ring);
    CHECK(s.out == std::array<float, numOps>{1.0f, 0.0f, 1.0f, 0.0f});

    REQUIRE(matrixPreset("HYDRA", s));
    CHECK(s.type[static_cast<std::size_t>(cellIndex(3, 0))] == CellType::phase);
    CHECK(s.depth[static_cast<std::size_t>(cellIndex(3, 0))] > 0.0f);
    CHECK(s.type[static_cast<std::size_t>(cellIndex(0, 1))] == CellType::sync);
    CHECK(s.type[static_cast<std::size_t>(cellIndex(1, 2))] == CellType::ring);
    CHECK(s.out == std::array<float, numOps>{1.0f, 1.0f, 1.0f, 0.0f});
}

TEST_CASE("l'emplacement le plus proche compte les emplacements pris", "[matrix]")
{
    // Slice 8.G : A et D pris. La position 1 designe A, la position 2 designe D.
    MatrixList list;
    CHECK(list.nearest(1.0f) == -1); // aucun emplacement pris
    list.slots[0].used = true;
    list.slots[3].used = true;
    CHECK(list.nearest(1.0f) == 0);
    CHECK(list.nearest(1.4f) == 0);
    CHECK(list.nearest(1.6f) == 3);
    CHECK(list.nearest(2.0f) == 3);
    CHECK(list.nearest(8.0f) == 3); // au-dela du dernier pris : le dernier
    CHECK(list.nearest(0.0f) == 0);
}

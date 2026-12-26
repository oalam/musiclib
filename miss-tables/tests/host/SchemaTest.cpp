#include "host/Schema.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using namespace misstables;
using misstables::host::Schema;

namespace
{
    // Patch dont l'emplacement 1 porte un prereglage d'usine.
    Patch withPreset(std::string_view preset)
    {
        Patch patch = defaultPatch();
        REQUIRE(matrixPreset(preset, patch.matrices.slots[0].state));
        patch.matrices.slots[0].used = true;
        return patch;
    }
}

TEST_CASE("schema : le bloc du focus suit la page de la facade", "[schema]")
{
    CHECK(host::blockOf("OP 2", "OP2ENV") == Schema::op2);
    CHECK(host::blockOf("FILTER", "FILTER2") == Schema::filter2);
    CHECK(host::blockOf("LFO", "LFO3") == Schema::lfo3);
    CHECK(host::blockOf("ENV", "ENV1") == Schema::env1);
    CHECK(host::blockOf("MOD", "MOD4") == Schema::mod);
    CHECK(host::blockOf("FX", "FXDIST") == Schema::fx);
    CHECK(host::blockOf("SRC", "n'importe quel modele") == Schema::src);
    CHECK(host::blockOf("STEPS", "LFO2 1/2") == Schema::steps);
    CHECK(host::blockOf("?", "?") == Schema::none);
    CHECK(host::blockName(Schema::filter2) == "FILTER 2");
}

TEST_CASE("schema : PARA, quatre porteurs en colonne, aucune fleche", "[schema]")
{
    const Schema schema = host::describe(withPreset("PARA"), "MATRIX", "MATRIX");
    CHECK(schema.focus == Schema::matrix);
    CHECK(schema.cells.empty());
    for (int op = 0; op < numOps; ++op)
    {
        const auto& place = schema.places[static_cast<std::size_t>(op)];
        CHECK(place.carrier);
        CHECK(place.rank == 0);
        CHECK(place.row == op);
        CHECK(place.rows == numOps);
        CHECK_FALSE(schema.nodes[static_cast<std::size_t>(Schema::op1 + op)].off);
    }
}

TEST_CASE("schema : STACK, une pile de quatre rangs, seul OP 1 sort", "[schema]")
{
    const Schema schema = host::describe(withPreset("STACK"), "OP 1", "OP1");
    CHECK(schema.focus == Schema::op1);
    REQUIRE(schema.cells.size() == 3);
    for (int op = 0; op < numOps; ++op)
    {
        const auto& place = schema.places[static_cast<std::size_t>(op)];
        CHECK(place.rank == op); // 4 module 3 qui module 2 qui module 1
        CHECK(place.carrier == (op == 0));
        CHECK(place.rows == 1);
    }
    for (const auto& cell : schema.cells)
    {
        CHECK(cell.from == cell.to + 1);
        CHECK(cell.type == CellType::phase);
    }
}

TEST_CASE("schema : la reinjection est une case, elle ne change pas le rangement", "[schema]")
{
    Patch patch = withPreset("PARA");
    patch.matrices.slots[0].state.depth[static_cast<std::size_t>(cellIndex(3, 3))] = 0.5f;
    const Schema schema = host::describe(patch, "MATRIX", "MATRIX");
    REQUIRE(schema.cells.size() == 1);
    CHECK(schema.cells[0].from == 3);
    CHECK(schema.cells[0].to == 3);
    CHECK(schema.cells[0].depth == Approx(0.5f));
    CHECK(schema.places[3].rank == 0);
}

TEST_CASE("schema : un operateur qui ne sort pas et ne module personne est eteint", "[schema]")
{
    Patch patch = withPreset("PARA");
    patch.matrices.slots[0].state.out[2] = 0.0f;
    const Schema schema = host::describe(patch, "MATRIX", "MATRIX");
    CHECK(schema.nodes[Schema::op3].off);
    CHECK_FALSE(schema.places[2].carrier);
    CHECK(schema.places[2].rank == 1); // range a gauche des porteurs
}

TEST_CASE("schema : enveloppes et LFO sans route eteints, les routes du focus tracees", "[schema]")
{
    Patch patch = defaultPatch();
    for (auto& route : patch.routes)
        route = {};
    const int cutoff = param::filterFirst + flt::cutoff;
    patch.routes[0] = {source::lfo2, cutoff};
    patch.routes[1] = {source::velocity, param::ampLevel}; // source sans bloc

    Schema schema = host::describe(patch, "FILTER", "FILTER1");
    CHECK(schema.nodes[Schema::lfo2].modulates);
    CHECK_FALSE(schema.nodes[Schema::lfo2].off);
    CHECK(schema.nodes[Schema::lfo1].off);
    CHECK(schema.nodes[Schema::env1].off);
    CHECK_FALSE(schema.nodes[Schema::mod].off);
    REQUIRE(schema.wires.size() == 1);
    CHECK(schema.wires[0].from == Schema::lfo2);
    CHECK(schema.wires[0].to == Schema::filter1);

    schema = host::describe(patch, "LFO", "LFO2");
    REQUIRE(schema.wires.size() == 1); // la meme route, vue de sa source
    schema = host::describe(patch, "AMP", "AMP");
    CHECK(schema.wires.empty()); // la velocite n'a pas de bloc

    patch.routes[0] = {};
    patch.routes[1] = {};
    CHECK(host::describe(patch, "AMP", "AMP").nodes[Schema::mod].off);
}

TEST_CASE("schema : filtres en serie ou en parallele, source et resonateur selon leur modele", "[schema]")
{
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::filterRouting)] = 0.0f;
    patch.params[static_cast<std::size_t>(param::srcModel)] = 0.0f;
    patch.params[static_cast<std::size_t>(param::resoType)] = 0.0f;
    Schema schema = host::describe(patch, "AMP", "AMP");
    CHECK_FALSE(schema.parallel);
    CHECK(schema.nodes[Schema::src].off);
    CHECK(schema.nodes[Schema::reso].off);

    patch.params[static_cast<std::size_t>(param::filterRouting)] = 1.0f;
    patch.params[static_cast<std::size_t>(param::srcModel)] = 1.0f;
    schema = host::describe(patch, "AMP", "AMP");
    CHECK(schema.parallel);
    CHECK_FALSE(schema.nodes[Schema::src].off);
    CHECK_FALSE(schema.nodes[Schema::src].note.empty());
}

TEST_CASE("schema : la frise donne les emplacements pris et le plus proche de la position", "[schema]")
{
    Patch patch = withPreset("STACK");
    for (std::size_t s = 1; s < numSlots; ++s)
        patch.matrices.slots[s].used = false;
    REQUIRE(matrixPreset("PARA", patch.matrices.slots[3].state));
    patch.matrices.slots[3].used = true;
    patch.params[param::matrixPosition] = 1.6f; // entre le 1er et le 2e pris : le 2e, emplacement D
    const Schema schema = host::describe(patch, "MATRIX", "MATRIX");
    CHECK(schema.slots[0]);
    CHECK(schema.slots[3]);
    CHECK_FALSE(schema.slots[1]);
    CHECK(schema.slot == 3);
    patch.params[param::matrixPosition] = 1.4f;
    CHECK(host::describe(patch, "MATRIX", "MATRIX").slot == 0);
    for (auto& slot : patch.matrices.slots)
        slot.used = false;
    CHECK(host::describe(patch, "MATRIX", "MATRIX").slot == -1);
}

#include "engine/Block.h"
#include "engine/Params.h"
#include "engine/Processor.h"

#include <catch2/catch_approx.hpp>
#include <array>
#include <catch2/catch_test_macros.hpp>

#include <cmath>

using namespace misstables;
using Catch::Approx;

namespace
{
    // Un traitement sans fonction a cet endroit laisse passer la valeur.
    float phaseOf(int type, float amount, float phase, float& window)
    {
        const ProcessorEntry* entry = processorAt(type);
        return entry != nullptr && entry->phase != nullptr ? entry->phase(amount, phase, window) : phase;
    }

    float waveOf(int type, float amount, float x)
    {
        const ProcessorEntry* entry = processorAt(type);
        return entry != nullptr && entry->wave != nullptr ? entry->wave(amount, x) : x;
    }
}

TEST_CASE("table des traitements : opN.procK.type en tire ses valeurs, dans l'ordre de l'enumeration")
{
    const auto& table = processorTable();
    REQUIRE(static_cast<int>(table.size()) == proc::typeCount - 1);
    const char* names[]{"STRETCH", "SMEAR", "FORMANT", "FOLD", "PD", "RESO", "DRIVE"};
    for (int o = 0; o < numOps; ++o)
        for (const op::Param which : {op::proc1Type, op::proc2Type})
        {
            const ParamInfo& type = paramTable()[static_cast<std::size_t>(param::ofOp(o, which))];
            CHECK(type.max == static_cast<float>(table.size()));
            REQUIRE(type.values.size() == table.size() + 1);
            CHECK(type.values[0] == "OFF");
            for (int t = proc::stretch; t < proc::typeCount; ++t)
                CHECK(type.values[static_cast<std::size_t>(t)] == names[t - 1]);
        }
    for (int t = proc::stretch; t < proc::typeCount; ++t)
        CHECK(table[static_cast<std::size_t>(t - 1)].info.name == names[t - 1]);
    CHECK(processorAt(proc::off) == nullptr);
    CHECK(processorAt(proc::typeCount) == nullptr);
}

TEST_CASE("un traitement agit sur le spectre ou par echantillon, jamais les deux")
{
    for (int t = proc::stretch; t < proc::typeCount; ++t)
    {
        const ProcessorEntry* entry = processorAt(t);
        REQUIRE(entry != nullptr);
        CHECK(entry->spectral() != entry->perSample());
    }
    for (const int t : {proc::stretch, proc::smear, proc::formant})
        CHECK(processorAt(t)->spectral());
    for (const int t : {proc::pd, proc::reso})
        CHECK(processorAt(t)->phase != nullptr);
    for (const int t : {proc::fold, proc::drive})
        CHECK(processorAt(t)->wave != nullptr);
    // Ce qu'un traitement spectral lit pour sortir 100 harmoniques.
    CHECK(processorAt(proc::stretch)->reach(-1.0f, 100.0f) == Approx(10000.0f)); // 100^2
    CHECK(processorAt(proc::formant)->reach(-1.0f, 100.0f) == Approx(200.0f));
    CHECK(processorAt(proc::smear)->reach == nullptr); // sur place
}

TEST_CASE("libelles d'un traitement : amount seul, pour chaque emplacement de chaque operateur")
{
    CHECK(blockLabel(param::ofOp(0, op::proc1Amount), proc::formant) == "SHIFT");
    CHECK(blockLabel(param::ofOp(3, op::proc2Amount), proc::pd) == "KNEE");
    CHECK(blockLabel(param::ofOp(1, op::proc1Amount), proc::fold) == "FOLD");
    CHECK(blockLabel(param::ofOp(1, op::proc1Amount), proc::off).empty());
    CHECK(blockLabel(param::ofOp(1, op::proc1Type), proc::fold).empty());
    CHECK(blockLabel(param::ofOp(1, op::position), proc::fold).empty());
}

TEST_CASE("les traitements par echantillon sont neutres a amount = 0")
{
    for (const int type : {proc::fold, proc::pd, proc::reso, proc::drive})
        for (const float x : {-1.0f, -0.4f, 0.0f, 0.3f, 0.99f})
        {
            float window = 1.0f;
            const float phase = 0.5f * (x + 1.0f) * 0.999f;
            CHECK(phaseOf(type, 0.0f, phase, window) == Approx(phase).margin(1.0e-6));
            CHECK(window == 1.0f);
            CHECK(waveOf(type, 0.0f, x) == Approx(x).margin(1.0e-6));
        }
}

TEST_CASE("FOLD et DRIVE gardent le signal dans [-1, 1]")
{
    for (const int type : {proc::fold, proc::drive})
        for (const float amount : {-1.0f, -0.3f, 0.2f, 1.0f})
            for (int i = 0; i <= 200; ++i)
            {
                const float y = waveOf(type, amount, -1.0f + 0.01f * static_cast<float>(i));
                REQUIRE(std::abs(y) <= 1.0f + 1.0e-5f);
            }
    // Repli en triangle a gain 8 : 0,25 x 8 = 2 se replie en 0.
    CHECK(waveOf(proc::fold, 1.0f, 0.25f) == Approx(0.0f).margin(1.0e-5));
    CHECK(waveOf(proc::fold, 1.0f, 0.125f) == Approx(1.0f).margin(1.0e-5));
    // DRIVE : la crete reste a 1, le milieu monte.
    CHECK(waveOf(proc::drive, 1.0f, 1.0f) == Approx(1.0f));
    CHECK(waveOf(proc::drive, 1.0f, 0.25f) > 0.9f);
    CHECK(waveOf(proc::drive, -1.0f, 0.25f) == 1.0f); // ecretage : 0,25 x 8 = 2
}

TEST_CASE("PD deplace la cassure, RESO relit la table sous une fenetre")
{
    float window = 1.0f;
    // amount = 1 : cassure a 0,5 - 0,49 = 0,01 ; la premiere moitie du cycle y tient.
    CHECK(phaseOf(proc::pd, 1.0f, 0.01f, window) == Approx(0.5f));
    CHECK(phaseOf(proc::pd, 1.0f, 0.505f, window) == Approx(0.75f));
    CHECK(phaseOf(proc::pd, -1.0f, 0.495f, window) == Approx(0.25f));
    CHECK(window == 1.0f);
    // amount = 1 : 16 relectures par cycle ; fenetre en dent de scie.
    CHECK(phaseOf(proc::reso, 1.0f, 0.25f + 1.0f / 64.0f, window) == Approx(0.25f).margin(1.0e-4));
    CHECK(window == Approx(1.0f - 0.25f - 1.0f / 64.0f));
    window = 1.0f;
    phaseOf(proc::reso, -1.0f, 0.5f, window); // fenetre en triangle, pleine au milieu
    CHECK(window == Approx(1.0f));
}

TEST_CASE("les puissances des rangs suivent std::pow et tombent pile aux butees de STRETCH")
{
    // Slice 27.C : STRETCH lit la source j^(1 / e) sans std::pow par
    // harmonique. Ecart relatif a la precision du flottant ; aux butees
    // (exposant 1 / 2 et 2) un carre parfait donne un entier exact, sinon la
    // phase viendrait de l'harmonique voisin.
    std::array<float, 1024> q{};
    for (const float exponent : {0.5f, 0.8122524f, 1.0f, 1.2311444f, 1.37f, 2.0f})
    {
        misstables::proc::powers(exponent, 1023, q.data());
        for (int j = 1; j <= 1023; ++j)
        {
            const float expected = std::pow(static_cast<float>(j), exponent);
            if (expected < 2047.0f)
                REQUIRE(q[static_cast<std::size_t>(j)] == Catch::Approx(expected).epsilon(3.0e-6));
            else
                REQUIRE(q[static_cast<std::size_t>(j)] >= 2047.0f); // au-dela de tous les rangs
        }
    }
    misstables::proc::powers(0.5f, 1023, q.data());
    for (int r = 1; r * r <= 1023; ++r)
        CHECK(q[static_cast<std::size_t>(r * r)] == static_cast<float>(r));
    misstables::proc::powers(2.0f, 1023, q.data());
    for (int j = 1; j * j < 2047; ++j)
        CHECK(q[static_cast<std::size_t>(j)] == static_cast<float>(j * j));
    misstables::proc::powers(1.0f, 1023, q.data());
    for (int j = 1; j <= 1023; ++j)
        REQUIRE(q[static_cast<std::size_t>(j)] == static_cast<float>(j));
}

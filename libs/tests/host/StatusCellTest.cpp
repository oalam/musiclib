#include "host/StatusCell.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <thread>

namespace
{
    struct State
    {
        double tempo = 120.0;
        bool running = false;
        int bars = 2;
        std::array<float, 5> values { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f };
        std::uint8_t stage = 7;
        std::uint64_t mask = 0;
    };
}

TEST_CASE ("case d'etat : rend l'etat par defaut avant toute publication", "[host][status]")
{
    const host::StatusCell<State> cell;
    const State got = cell.read();
    CHECK (got.tempo == 120.0);
    CHECK (! got.running);
    CHECK (got.bars == 2);
    CHECK (got.values == std::array<float, 5> { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f });
    CHECK (got.stage == 7);
}

TEST_CASE ("case d'etat : rend ce qui a ete publie, champ par champ", "[host][status]")
{
    host::StatusCell<State> cell;
    State want;
    want.tempo = 163.5;
    want.running = true;
    want.bars = 4;
    want.values = { -1.0f, 0.25f, 0.5f, 0.75f, 9.0f };
    want.stage = 3;
    want.mask = 0xfedcba9876543210ull;
    cell.publish (want);
    const State got = cell.read();
    CHECK (got.tempo == want.tempo);
    CHECK (got.running == want.running);
    CHECK (got.bars == want.bars);
    CHECK (got.values == want.values);
    CHECK (got.stage == want.stage);
    CHECK (got.mask == want.mask);
}

TEST_CASE ("case d'etat : un champ se relit entier pendant que l'autre fil publie", "[host][status]")
{
    // Deux etats dont chaque champ vaut l'un ou l'autre : une lecture peut
    // meler les deux, jamais rendre une valeur qui n'est d'aucun.
    host::StatusCell<State> cell;
    State a, b;
    a.tempo = 100.0;
    a.mask = 0x1111111111111111ull;
    b.tempo = 200.0;
    b.mask = 0xeeeeeeeeeeeeeeeeull;
    cell.publish (a);

    std::atomic<bool> stop { false };
    std::thread writer ([&]
                        {
                            for (int i = 0; ! stop.load(); ++i)
                                cell.publish (i % 2 == 0 ? b : a);
                        });
    bool whole = true;
    for (int i = 0; i < 200000; ++i)
    {
        const State got = cell.read();
        whole = whole && (got.tempo == a.tempo || got.tempo == b.tempo) && (got.mask == a.mask || got.mask == b.mask);
    }
    stop.store (true);
    writer.join();
    CHECK (whole);
}

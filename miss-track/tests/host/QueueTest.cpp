#include "host/Queue.h"

#include <catch2/catch_test_macros.hpp>

#include <thread>

using misstrack::host::SpscQueue;

TEST_CASE ("file : rend dans l'ordre, vide elle ne rend rien", "[host][queue]")
{
    SpscQueue<int, 8> q;
    int v = -1;
    CHECK_FALSE (q.pop (v));
    CHECK (q.push (1));
    CHECK (q.push (2));
    CHECK (q.pop (v));
    CHECK (v == 1);
    CHECK (q.pop (v));
    CHECK (v == 2);
    CHECK_FALSE (q.pop (v));
}

TEST_CASE ("file : pleine a capacite - 1, elle refuse sans ecraser", "[host][queue]")
{
    SpscQueue<int, 4> q;
    CHECK (q.push (1));
    CHECK (q.push (2));
    CHECK (q.push (3));
    CHECK_FALSE (q.push (4));
    int v = 0;
    CHECK (q.pop (v));
    CHECK (v == 1);
    CHECK (q.push (5)); // la place rendue ressert, les rangs bouclent
    for (const int expected : { 2, 3, 5 })
    {
        CHECK (q.pop (v));
        CHECK (v == expected);
    }
    CHECK_FALSE (q.pop (v));
}

TEST_CASE ("file : un fil empile, un autre depile, rien de perdu ni de melange", "[host][queue]")
{
    constexpr int count = 200000;
    SpscQueue<int, 64> q;
    std::thread writer ([&q]
    {
        for (int i = 0; i < count;)
            if (q.push (i))
                ++i;
            else
                std::this_thread::yield();
    });

    int expected = 0;
    bool inOrder = true;
    while (expected < count)
    {
        int v = 0;
        if (! q.pop (v))
        {
            std::this_thread::yield();
            continue;
        }
        inOrder = inOrder && v == expected;
        ++expected;
    }
    writer.join();
    CHECK (inOrder);
}

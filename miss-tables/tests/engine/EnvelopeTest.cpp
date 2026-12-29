#include "engine/Envelope.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using misstables::Adsr;

TEST_CASE("l'enveloppe monte, tient et retombe au repos")
{
    Adsr env;
    env.set(0.01f, 0.05f, 0.5f, 0.02f, 48000.0);
    CHECK(env.idle());
    CHECK(env.next() == 0.0f);

    env.gate(true);
    float v = 0.0f;
    for (int i = 0; i < 480; ++i) // 10 ms d'attaque
        v = env.next();
    CHECK(v == Approx(1.0f).margin(0.01));
    for (int i = 0; i < 48000; ++i)
        v = env.next();
    CHECK(v == Approx(0.5f).margin(0.001));
    CHECK_FALSE(env.releasing());

    env.gate(false);
    CHECK(env.releasing());
    for (int i = 0; i < 4800; ++i)
        v = env.next();
    CHECK(env.idle());
    CHECK(v == 0.0f);
}

TEST_CASE("relacher une enveloppe au repos la laisse au repos")
{
    Adsr env;
    env.gate(false);
    CHECK(env.idle());
}

TEST_CASE("un retard fait attendre l'attaque, un relachement pendant l'attente ne l'attaque pas")
{
    Adsr env;
    env.set(0.01f, 0.05f, 0.5f, 0.02f, 48000.0);
    env.gate(true, 100);
    for (int i = 0; i < 100; ++i)
        CHECK(env.next() == 0.0f);
    CHECK(env.next() > 0.0f); // l'attaque part au 101e echantillon
    for (int i = 0; i < 480; ++i)
        env.next();
    CHECK(env.value() == Approx(1.0f).margin(0.05));

    // Relache pendant l'attente : retour au repos sans avoir monte.
    Adsr waiting;
    waiting.set(0.01f, 0.05f, 0.5f, 0.02f, 48000.0);
    waiting.gate(true, 1000);
    for (int i = 0; i < 10; ++i)
        waiting.next();
    waiting.gate(false);
    CHECK(waiting.next() == 0.0f);
    CHECK(waiting.idle());

    // Sans retard, rien ne change.
    Adsr plain;
    plain.set(0.01f, 0.05f, 0.5f, 0.02f, 48000.0);
    plain.gate(true);
    CHECK(plain.next() > 0.0f);
}

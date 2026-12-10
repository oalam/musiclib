#include "host/Events.h"

#include "engine/Messages.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using misstrack::Engine;
using misstrack::host::Event;
using misstrack::host::EventQueue;
namespace cc = misstrack::cc;

namespace
{
    constexpr double rate = 48000.0;

    Event at (Event::Kind kind, double timeMs, int controller = 0, int value = 0)
    {
        Event e;
        e.kind = kind;
        e.timeMs = timeMs;
        e.controller = controller;
        e.value = value;
        return e;
    }
}

TEST_CASE ("horloge : ne recule pas", "[host][events]")
{
    const double a = misstrack::host::nowMs();
    const double b = misstrack::host::nowMs();
    CHECK (b >= a);
}

TEST_CASE ("depilement : les tics dates en millisecondes donnent le tempo", "[host][events]")
{
    // 160 BPM : un tic toutes les 15,625 ms (60 000 / 160 / 24), soit 750 echantillons.
    Engine engine;
    engine.prepare (rate);
    EventQueue queue;
    queue.push (at (Event::Kind::start, 0.0));
    for (int i = 0; i < 96; ++i)
        queue.push (at (Event::Kind::tick, i * 15.625));

    misstrack::host::drain (queue, engine, 96 * 15.625, rate);
    CHECK (engine.status().clockRunning);
    CHECK (engine.status().bpm == Approx (160.0).margin (0.5));

    Event left;
    CHECK_FALSE (queue.pop (left));
}

TEST_CASE ("depilement : commandes, arret et pattern arrivent au moteur", "[host][events]")
{
    Engine engine;
    engine.prepare (rate);
    EventQueue queue;
    queue.push (at (Event::Kind::start, 0.0));
    queue.push (at (Event::Kind::program, 0.0, 0, 18));
    queue.push (at (Event::Kind::control, 0.0, cc::buttonA, 127));
    misstrack::host::drain (queue, engine, 0.0, rate);
    CHECK (engine.status().program == 18);
    CHECK (engine.status().heldSide == 0);

    queue.push (at (Event::Kind::control, 0.0, cc::buttonA, 0));
    queue.push (at (Event::Kind::stop, 0.0));
    misstrack::host::drain (queue, engine, 0.0, rate);
    CHECK (engine.status().heldSide == -1);
    CHECK_FALSE (engine.status().clockRunning);
}

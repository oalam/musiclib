#include "host/Events.h"

#include <chrono>

namespace misstrack::host
{

double nowMs() noexcept
{
    using namespace std::chrono;
    return duration<double, std::milli> (steady_clock::now().time_since_epoch()).count();
}

void drain (EventQueue& queue, Engine& engine, double blockMs, double sampleRate) noexcept
{
    Event e;
    while (queue.pop (e))
    {
        switch (e.kind)
        {
            case Event::Kind::tick:    engine.clockTick ((double) engine.now() + (e.timeMs - blockMs) * sampleRate * 0.001); break;
            case Event::Kind::start:   engine.clockStart(); break;
            case Event::Kind::stop:    engine.clockStop(); break;
            case Event::Kind::resume:  engine.clockContinue(); break;
            case Event::Kind::control: engine.control (e.controller, e.value); break;
            case Event::Kind::program: engine.programChange (e.value); break;
        }
    }
}

} // namespace misstrack::host

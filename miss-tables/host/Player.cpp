#include "host/Player.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace misstables::host
{
    namespace
    {
        void apply(Synth& synth, const Event& e) noexcept
        {
            switch (e.kind)
            {
                case Event::Kind::noteOn:      synth.noteOn(e.note, e.velocity); break;
                case Event::Kind::noteOff:     synth.noteOff(e.note); break;
                case Event::Kind::allNotesOff: synth.allNotesOff(); break;
                case Event::Kind::pressure:    synth.pressure(e.note, e.velocity); break;
                case Event::Kind::channelPressure: synth.channelPressure(e.velocity); break;
                case Event::Kind::wheel:       synth.setWheel(e.velocity); break;
                case Event::Kind::bend:        synth.setBend(e.velocity); break;
                case Event::Kind::clock:       break; // traite par le Player
                case Event::Kind::start:       break; // idem
                case Event::Kind::param:       synth.setParam(e.note, e.velocity); break;
                case Event::Kind::bus:         synth.setBus(e.note, e.velocity); break;
                case Event::Kind::watch:       synth.watch(e.note, static_cast<int>(e.velocity)); break;
            }
        }

        int offsetOf(const Event& e, double fromMs) noexcept
        {
            const double at = std::floor((e.timeMs - fromMs) * sampleRate * 0.001);
            return at <= 0.0 ? 0 : at >= 1.0e9 ? 1000000000 : static_cast<int>(at);
        }
    }

    double nowMs() noexcept
    {
        using namespace std::chrono;
        return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
    }

    bool fromMidi(std::uint8_t status, std::uint8_t data1, std::uint8_t data2, double timeMs, Event& out) noexcept
    {
        const int kind = status & 0xf0;
        const int d1 = data1 & 0x7f;
        const int d2 = data2 & 0x7f;
        if (kind == 0x90 && d2 > 0)
            out = {Event::Kind::noteOn, d1, static_cast<float>(d2) / 127.0f, timeMs};
        else if (kind == 0x90 || kind == 0x80)
            out = {Event::Kind::noteOff, d1, 0.0f, timeMs};
        else if (kind == 0xb0 && (d1 == 120 || d1 == 123))
            out = {Event::Kind::allNotesOff, 0, 0.0f, timeMs};
        else if (kind == 0xa0)
            out = {Event::Kind::pressure, d1, static_cast<float>(d2) / 127.0f, timeMs};
        else if (kind == 0xd0)
            out = {Event::Kind::channelPressure, 0, static_cast<float>(d1) / 127.0f, timeMs};
        else if (kind == 0xb0 && d1 == 1)
            out = {Event::Kind::wheel, 0, static_cast<float>(d2) / 127.0f, timeMs};
        else if (kind == 0xe0)
            out = {Event::Kind::bend, 0, std::clamp(static_cast<float>((d2 << 7 | d1) - 8192) / 8191.0f, -1.0f, 1.0f), timeMs};
        else if (status == 0xf8)
            out = {Event::Kind::clock, 0, 0.0f, timeMs};
        else if (status == 0xfa)
            out = {Event::Kind::start, 0, 0.0f, timeMs};
        else
            return false;
        return true;
    }

    void Player::onClock(Synth& synth, double timeMs) noexcept
    {
        if (lastClockMs_ < 0.0)
        {
            follower_.prepare(1000.0); // instants en millisecondes
            if (!started_)
                ticks_ = std::llround(synth.position()); // clock prise en route : pas de saut de position
        }
        started_ = false;
        follower_.tick(timeMs);
        double position = static_cast<double>(ticks_++);
        // Entre 30 et 300 BPM ; hors de la (deux tops trop proches ou trop
        // loin), le tempo reste celui d'avant et la position suit le top.
        const double bpm = follower_.bpm();
        if (bpm >= 30.0 && bpm <= 300.0)
        {
            synth.setTempo(bpm);
            // La position se lit sur la droite du suiveur, pas sur l'instant
            // du top : la gigue de l'emetteur n'y passe pas.
            position += (timeMs - follower_.timeOf(follower_.position())) / follower_.samplesPerTick();
        }
        synth.setPosition(position);
        lastClockMs_ = timeMs;
    }

    void Player::render(Synth& synth, EventQueue& queue, float* left, float* right, int frames, double fromMs) noexcept
    {
        if (lastClockMs_ >= 0.0 && fromMs - lastClockMs_ > clockTimeoutMs)
        {
            lastClockMs_ = -1.0;
            synth.setTempo(lfo::fixedTempo);
        }
        int pos = 0;
        for (;;)
        {
            if (!hasPending_)
                hasPending_ = queue.pop(pending_);
            int until = frames;
            if (hasPending_)
            {
                const int at = offsetOf(pending_, fromMs);
                if (at < frames)
                {
                    if (at <= pos)
                    {
                        if (pending_.kind == Event::Kind::clock)
                            onClock(synth, pending_.timeMs);
                        else if (pending_.kind == Event::Kind::start)
                        {
                            // Le prochain top porte la position 0.
                            ticks_ = 0;
                            started_ = true;
                            synth.setPosition(0.0);
                        }
                        apply(synth, pending_);
                        hasPending_ = false;
                        continue;
                    }
                    until = at;
                }
            }
            if (pos >= frames)
                break;
            const int n = std::min(until - pos, blockSize);
            synth.process(left + pos, right + pos, n);
            pos += n;
        }
    }
}

#include "host/Player.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace misstables::host
{
    namespace
    {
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

    int Player::partOf(const Synth& synth, const Event& e) const noexcept
    {
        if (e.channel <= 0)
            return e.part;
        return synth.partOn(1) && e.channel == channels_[1] ? 1 : 0;
    }

    void Player::setChannel(int part, int channel) noexcept
    {
        if (part >= 0 && part < numParts && channel >= 1 && channel <= 16)
            channels_[static_cast<std::size_t>(part)] = channel;
    }

    void Player::apply(Synth& synth, const Event& e) noexcept
    {
        int part = partOf(synth, e);
        // Une note garde la partie de son enfoncement jusqu'a son relachement.
        const bool keyed = e.channel >= 1 && e.channel <= 16 && e.note >= 0 && e.note < 128;
        if (keyed)
        {
            auto held = toSecond_[static_cast<std::size_t>(e.channel - 1)][static_cast<std::size_t>(e.note)];
            if (e.kind == Event::Kind::noteOn)
                held = part == 1;
            else if (e.kind == Event::Kind::noteOff || e.kind == Event::Kind::pressure)
                part = held ? 1 : 0;
            if (e.kind == Event::Kind::noteOff)
                held = false;
        }
        switch (e.kind)
        {
            case Event::Kind::noteOn:      synth.noteOn(part, e.note, e.velocity); break;
            case Event::Kind::noteOff:     synth.noteOff(part, e.note); break;
            case Event::Kind::allNotesOff:
                if (e.channel <= 0)
                {
                    synth.allNotesOff();
                    for (auto& notes : toSecond_)
                        notes.reset();
                }
                else
                    synth.allNotesOff(part);
                break;
            case Event::Kind::pressure:    synth.pressure(part, e.note, e.velocity); break;
            case Event::Kind::channelPressure: synth.channelPressure(part, e.velocity); break;
            case Event::Kind::wheel:       synth.setWheel(part, e.velocity); break;
            case Event::Kind::bend:        synth.setBend(part, e.velocity); break;
            case Event::Kind::clock:       break; // traite dans render
            case Event::Kind::start:       break; // idem
            case Event::Kind::stop:        break; // idem
            case Event::Kind::resume:      break; // idem
            case Event::Kind::seqPress:    sequencer_.press(e.part, e.note, static_cast<int>(e.velocity), e.extra, e.timeMs); break;
            case Event::Kind::seqPressure: sequencer_.pressure(e.part, e.note, static_cast<int>(e.velocity), e.timeMs); break;
            case Event::Kind::seqRelease:  sequencer_.release(e.part, e.note, e.timeMs); break;
            case Event::Kind::seqView:     sequencer_.view(e.part, e.note); break;
            case Event::Kind::seqLength:   sequencer_.setPages(e.part, e.note); break;
            case Event::Kind::seqFill:     sequencer_.setFill(e.note != 0); break;
            case Event::Kind::seqMute:     sequencer_.setMute(e.part, e.note != 0); break;
            case Event::Kind::seqRecOn:    sequencer_.recOn(e.part, e.note, static_cast<int>(e.velocity), synth.position()); break;
            case Event::Kind::seqRecOff:   sequencer_.recOff(e.part, e.note, synth.position()); break;
            case Event::Kind::seqSpeed:    sequencer_.setSpeed(e.part, e.note); break;
            case Event::Kind::seqSteps:    sequencer_.setLength(e.part, e.note); break;
            case Event::Kind::seqCopyStep: sequencer_.copyStep(e.part, e.note, static_cast<int>(e.velocity)); break;
            case Event::Kind::seqCopyPage: sequencer_.copyPage(e.part, e.note, static_cast<int>(e.velocity)); break;
            case Event::Kind::seqRecPressure: sequencer_.recPressure(e.part, e.note, static_cast<int>(e.velocity), synth.position()); break;
            case Event::Kind::seqSwing:    sequencer_.setSwing(e.note); break;
            case Event::Kind::metronome:   metronome_ = e.note != 0; break;
            case Event::Kind::seqShift:    sequencer_.shiftPage(e.part, e.note, e.velocity > 0.5f); break;
            case Event::Kind::seqCopyTrack: sequencer_.copyTrack(e.part, e.note); break;
            case Event::Kind::seqClear:    sequencer_.clear(e.part, e.note, static_cast<int>(e.velocity)); break;
            case Event::Kind::seqLock:     sequencer_.lockHeld(e.part, e.note, e.velocity); break;
            case Event::Kind::seqTrig:     sequencer_.turnTrig(e.note, static_cast<int>(e.velocity)); break;
            case Event::Kind::seqNote:     sequencer_.setNote(e.part, e.note, static_cast<int>(e.velocity), e.extra != 0); break;
            case Event::Kind::seqWrite:    sequencer_.write(e.part, e.note, static_cast<int>(e.velocity), e.extra2, e.extra); break;
            case Event::Kind::param:
                // Regle tenu par un verrou de pas (33.D) : la valeur de jeu attend le trig suivant.
                if (!sequencer_.retouch(part, e.note, e.velocity))
                    synth.setParam(part, e.note, e.velocity);
                break;
            case Event::Kind::bus:         synth.setBus(e.note, e.velocity, e.part); break; // `part` : la partie visee (slice 28.A)
            case Event::Kind::level:       synth.setPatchLevel(part, e.velocity); break; // niveau du patch, en dB (slice 22.B)
            case Event::Kind::step:        synth.setStep(part, e.note, e.velocity); break;
            case Event::Kind::route:       synth.setRoute(part, e.note, static_cast<int>(e.velocity), e.extra); break;
            case Event::Kind::matrix:      synth.setMatrix(part, e.extra, e.note, e.velocity); break;
            case Event::Kind::watch:       synth.watch(e.note, static_cast<int>(e.velocity)); break;
            case Event::Kind::channel:     setChannel(e.part, e.note); break;
            case Event::Kind::ccEntry:     synth.setCcEntry(part, e.note, static_cast<int>(e.velocity), e.extra); break;
            case Event::Kind::cc:          synth.controlChange(part, e.note, static_cast<int>(e.velocity)); break;
        }
    }

    bool fromMidi(std::uint8_t status, std::uint8_t data1, std::uint8_t data2, double timeMs, Event& out) noexcept
    {
        const int kind = status & 0xf0;
        const int channel = (status & 0x0f) + 1;
        const int d1 = data1 & 0x7f;
        const int d2 = data2 & 0x7f;
        if (kind == 0x90 && d2 > 0)
            out = {Event::Kind::noteOn, d1, static_cast<float>(d2) / 127.0f, timeMs, channel, 0};
        else if (kind == 0x90 || kind == 0x80)
            out = {Event::Kind::noteOff, d1, 0.0f, timeMs, channel, 0};
        else if (kind == 0xb0 && (d1 == 120 || d1 == 123))
            out = {Event::Kind::allNotesOff, 0, 0.0f, timeMs, channel, 0};
        else if (kind == 0xa0)
            out = {Event::Kind::pressure, d1, static_cast<float>(d2) / 127.0f, timeMs, channel, 0};
        else if (kind == 0xd0)
            out = {Event::Kind::channelPressure, 0, static_cast<float>(d1) / 127.0f, timeMs, channel, 0};
        else if (kind == 0xb0 && ccmap::known(d1))
            out = {Event::Kind::cc, d1, static_cast<float>(d2), timeMs, channel, 0};
        else if (kind == 0xb0 && d1 == 1)
            out = {Event::Kind::wheel, 0, static_cast<float>(d2) / 127.0f, timeMs, channel, 0};
        else if (kind == 0xe0)
            out = {Event::Kind::bend, 0, std::clamp(static_cast<float>((d2 << 7 | d1) - 8192) / 8191.0f, -1.0f, 1.0f), timeMs, channel, 0};
        else if (status == 0xf8)
            out = {Event::Kind::clock, 0, 0.0f, timeMs};
        else if (status == 0xfa)
            out = {Event::Kind::start, 0, 0.0f, timeMs};
        else if (status == 0xfc)
            out = {Event::Kind::stop, 0, 0.0f, timeMs};
        else if (status == 0xfb)
            out = {Event::Kind::resume, 0, 0.0f, timeMs};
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
        sequencer_.top(position); // lecture armee par Start ou Continue : elle part de ce top
        lastClockMs_ = timeMs;
    }

    // Metronome (ARBITRAGES.md, « Slices 35 et 36 ») : sinus de 20 ms, 2 kHz sur
    // le premier temps de la mesure, 1 kHz sur les autres, -18 dBFS en crete,
    // fondu vers zero. Un temps = 24 tics de la position du moteur, une mesure
    // = 4 temps. `before` : la position avant la tranche.
    void Player::click(const Synth& synth, double before, float* left, float* right, int frames) noexcept
    {
        constexpr double pi = 3.14159265358979323846;
        constexpr double seconds = 0.020;
        constexpr float peak = 0.1259f; // -18 dBFS
        int from = 0;
        const double after = synth.position();
        if (metronome_ && sequencer_.running())
        {
            const auto beat = static_cast<std::int64_t>(std::floor(after / 24.0));
            if (beat != clickBeat_ && beat >= 0)
            {
                clickBeat_ = beat;
                const double span = after - before;
                const double along = span > 0.0 ? (static_cast<double>(beat) * 24.0 - before) / span : 0.0;
                from = std::clamp(static_cast<int>(along * frames), 0, frames - 1);
                clickLeft_ = static_cast<int>(seconds * sampleRate);
                clickPhase_ = 0.0;
                clickStep_ = 2.0 * pi * (beat % 4 == 0 ? 2000.0 : 1000.0) / sampleRate;
            }
        }
        const auto total = static_cast<float>(seconds * sampleRate);
        for (int i = from; i < frames && clickLeft_ > 0; ++i, --clickLeft_)
        {
            const float sample = peak * static_cast<float>(clickLeft_) / total * static_cast<float>(std::sin(clickPhase_));
            clickPhase_ += clickStep_;
            left[i] += sample;
            right[i] += sample;
        }
    }

    void Player::render(Synth& synth, EventQueue& queue, float* left, float* right, int frames, double fromMs) noexcept
    {
        if (lastClockMs_ >= 0.0 && fromMs - lastClockMs_ > clockTimeoutMs)
        {
            lastClockMs_ = -1.0;
            synth.setTempo(lfo::fixedTempo);
        }
        int pos = 0;
        SeqSink sink{synth, *this};
        for (;;)
        {
            // `fromMs` date le debut du bloc precedent : l'echantillon `pos` de ce
            // bloc s'entend un bloc plus tard. Les messages relayes partent a cette
            // heure-la, pas a celle du calcul : pas de gigue de bloc.
            relayMs_ = fromMs + static_cast<double>(frames + pos) * 1000.0 / sampleRate;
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
                            clickBeat_ = -1;
                            started_ = true;
                            synth.setPosition(0.0);
                            sequencer_.start(sink);
                        }
                        else if (pending_.kind == Event::Kind::stop)
                            sequencer_.stop(sink, synth.position());
                        else if (pending_.kind == Event::Kind::resume)
                            sequencer_.resume();
                        apply(synth, pending_);
                        hasPending_ = false;
                        continue;
                    }
                    until = at;
                }
            }
            if (pos >= frames)
                break;
            int n = std::min(until - pos, blockSize);
            if (sequencer_.running())
            {
                // Le prochain pas, ou le prochain relachement, coupe la tranche a son echantillon.
                const double ahead = sequencer_.next() - synth.position();
                if (ahead <= 0.0)
                {
                    sequencer_.fire(sink, synth.position());
                    continue;
                }
                const double samples = std::ceil(ahead * 60.0 * sampleRate / (synth.tempo() * 24.0));
                if (samples < static_cast<double>(n))
                    n = std::max(1, static_cast<int>(samples));
            }
            const double before = synth.position();
            synth.process(left + pos, right + pos, n);
            click(synth, before, left + pos, right + pos, n);
            pos += n;
        }
    }
}

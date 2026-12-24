#include "engine/Synth.h"

#include "engine/TableBank.h"

#include <algorithm>

namespace misstables
{
    namespace
    {
        int validFactor(int f) { return f == 2 || f == 4 ? f : 1; }
    }

    Synth::Synth(int oversampling)
        : factor_(validFactor(oversampling)), rate_(sampleRate * factor_), left_(factor_), right_(factor_)
    {
        Wavetable::prepareMorph();
        tableBank(); // les tables d'usine se calculent ici, pas a la premiere note
        loadPatch(defaultPatch());
    }

    void Synth::loadPatch(const Patch& patch)
    {
        for (auto& v : voices_)
            v.kill();
        stackCount_ = 0;
        resonators_.clear();
        fx_.prepare(sampleRate);
        bus_.prepare(sampleRate);
        limiter_.prepare(sampleRate);
        fxSources_.fill(0.0f);
        patch_ = patch;
        if (patch.bus)
            busParams_ = *patch.bus;
    }

    void Synth::setParam(int id, float value)
    {
        if (id < 0 || id >= param::count)
            return;
        const auto& info = paramTable()[static_cast<std::size_t>(id)];
        patch_.params[static_cast<std::size_t>(id)] = std::clamp(value, info.min, info.max);
    }

    float Synth::param(int id) const
    {
        return id < 0 || id >= param::count ? 0.0f : patch_.params[static_cast<std::size_t>(id)];
    }

    void Synth::setBus(int id, float value)
    {
        if (id < 0 || id >= bus::count)
            return;
        const auto& info = busTable()[static_cast<std::size_t>(id)];
        busParams_[static_cast<std::size_t>(id)] = std::clamp(value, info.min, info.max);
    }

    float Synth::bus(int id) const
    {
        return id < 0 || id >= bus::count ? 0.0f : busParams_[static_cast<std::size_t>(id)];
    }

    void Synth::noteOnMono(int note, float velocity, bool legato)
    {
        // La note reprend sa place en haut de la pile ; pile pleine : la plus
        // ancienne sort.
        int kept = 0;
        for (int i = 0; i < stackCount_; ++i)
            if (stack_[static_cast<std::size_t>(i)].note != note)
                stack_[static_cast<std::size_t>(kept++)] = stack_[static_cast<std::size_t>(i)];
        if (kept == numVoices)
        {
            std::copy(stack_.begin() + 1, stack_.end(), stack_.begin());
            --kept;
        }
        const bool tied = kept > 0;
        stack_[static_cast<std::size_t>(kept)] = {note, velocity};
        stackCount_ = kept + 1;

        Voice& lead = voices_[0];
        for (std::size_t v = 1; v < numVoices; ++v) // restes d'un jeu en POLY
            if (voices_[v].held())
                voices_[v].release();
        if (legato && tied && lead.held())
            lead.glideTo(note);
        else
            lead.start(note, velocity, patch_, rate_, ++clock_, controls_);
    }

    bool Synth::noteOffMono(int note, bool legato)
    {
        int at = -1;
        for (int i = 0; i < stackCount_; ++i)
            if (stack_[static_cast<std::size_t>(i)].note == note)
                at = i;
        if (at < 0)
            return false;
        const bool top = at == stackCount_ - 1;
        std::copy(stack_.begin() + at + 1, stack_.begin() + stackCount_, stack_.begin() + at);
        --stackCount_;
        if (!top)
            return true;
        Voice& lead = voices_[0];
        if (stackCount_ == 0)
        {
            if (lead.held())
                lead.release();
            return true;
        }
        const Held& back = stack_[static_cast<std::size_t>(stackCount_ - 1)];
        if (legato && lead.held())
            lead.glideTo(back.note);
        else
            lead.start(back.note, back.velocity, patch_, rate_, ++clock_, controls_);
        return true;
    }

    void Synth::noteOn(int note, float velocity)
    {
        velocity = std::clamp(velocity, 0.0f, 1.0f);
        const int mode = static_cast<int>(patch_.params[param::voiceMode]);
        if (mode != voice::poly)
        {
            noteOnMono(note, velocity, mode == voice::legato);
            return;
        }
        stackCount_ = 0;
        Voice* chosen = nullptr;
        for (auto& v : voices_)
            if (!v.active())
            {
                chosen = &v;
                break;
            }
        if (chosen == nullptr)
            for (auto& v : voices_) // la relachee la plus ancienne
                if (!v.held() && (chosen == nullptr || v.age() < chosen->age()))
                    chosen = &v;
        if (chosen == nullptr)
            for (auto& v : voices_) // sinon la tenue la plus ancienne
                if (chosen == nullptr || v.age() < chosen->age())
                    chosen = &v;
        chosen->start(note, std::clamp(velocity, 0.0f, 1.0f), patch_, rate_, ++clock_, controls_);
    }

    void Synth::noteOff(int note)
    {
        const int mode = static_cast<int>(patch_.params[param::voiceMode]);
        if (mode != voice::poly && noteOffMono(note, mode == voice::legato))
            return;
        for (auto& v : voices_)
            if (v.held() && v.note() == note)
                v.release();
    }

    void Synth::allNotesOff()
    {
        stackCount_ = 0;
        for (auto& v : voices_)
            if (v.held())
                v.release();
    }

    void Synth::pressure(int note, float value)
    {
        for (auto& v : voices_)
            if (v.held() && v.note() == note)
                v.setPressure(std::clamp(value, 0.0f, 1.0f));
    }

    void Synth::channelPressure(float value)
    {
        for (auto& v : voices_)
            if (v.held())
                v.setPressure(std::clamp(value, 0.0f, 1.0f));
    }

    void Synth::process(float* left, float* right, int frames)
    {
        frames = std::clamp(frames, 0, blockSize);
        const int n = frames * factor_;
        std::fill_n(bufferLeft_.begin(), n, 0.0f);
        std::fill_n(bufferRight_.begin(), n, 0.0f);

        // Chaque voix remplit son bus ; la banque filtre les voix par groupes
        // de 4, applique l'ampli et ajoute au melange.
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            buses_[v].active = n > 0 && voices_[v].active();
            if (buses_[v].active)
                voices_[v].process(buses_[v], n, patch_, controls_);
        }
        // Source de chaque voix, ajoutee a l'entree de son filtre 1.
        if (static_cast<int>(patch_.params[param::srcModel]) != src::off)
            sources_.process(buses_, n, factor_);
        const std::array<int, numFilters> types{static_cast<int>(patch_.params[param::ofFilter(0, flt::type)]),
                                                static_cast<int>(patch_.params[param::ofFilter(1, flt::type)])};
        // Resonateur en service : la banque rend chaque voix a part, le
        // resonateur de la voix la melange a sa version resonnee.
        const bool resonant = static_cast<int>(patch_.params[param::resoType]) != reso::off;
        filters_.process(buses_, types, patch_.params[param::filterRouting] > 0.5f, rate_, n, bufferLeft_.data(),
                         bufferRight_.data(), resonant);
        resonators_.process(buses_, static_cast<int>(patch_.params[param::resoType]), rate_, n, bufferLeft_.data(), bufferRight_.data());

        left_.process(bufferLeft_.data(), left, frames);
        right_.process(bufferRight_.data(), right, frames);
        for (int i = 0; i < frames; ++i)
        {
            left[i] *= headroom;
            right[i] *= headroom;
        }
        // Effets de la partie, bus delay / reverbe, puis le limiteur de
        // sortie, a la cadence de sortie.
        const double ticksPerSample = controls_.tempo * 24.0 / (60.0 * sampleRate);
        const bool routed = modulateFx();
        fx_.process(left, right, frames, patch_.params, delaySend_.data(), reverbSend_.data(), position_, ticksPerSample,
                    routed ? &fxShift_ : nullptr);
        position_ += static_cast<double>(frames) * ticksPerSample;
        bus_.process(left, right, delaySend_.data(), reverbSend_.data(), frames, busParams_, controls_.tempo);
        for (int i = 0; i < frames; ++i)
            limiter_.process(left[i], right[i], true);
    }

    bool Synth::modulateFx()
    {
        const auto isCase = [](int dest) {
            return dest >= param::fxFirst && dest < param::fxFirst + efx::cases * efx::count
                   && (dest - param::fxFirst) % efx::count == efx::value;
        };
        const auto live = [](const Route& route) { return route.source != source::none && route.dest >= 0; };
        const auto& routes = patch_.routes;
        if (std::none_of(routes.begin(), routes.end(), [&](const Route& route) { return live(route) && isCase(route.dest); }))
            return false;

        // Sources de voix : celles de la derniere note jouee tant qu'elle
        // sonne, puis leur derniere valeur. Molettes et macros : en direct.
        const Voice* last = nullptr;
        for (const auto& v : voices_)
            if (v.age() > 0 && (last == nullptr || v.age() > last->age()))
                last = &v;
        if (last != nullptr && last->active())
            fxSources_ = last->sources();
        fxSources_[source::wheel] = controls_.wheel;
        fxSources_[source::bend] = controls_.bend;
        for (int m = 0; m < numMacros; ++m)
            fxSources_[static_cast<std::size_t>(source::macro1 + m)] = patch_.params[static_cast<std::size_t>(param::ofMacro(m))];

        // Comme dans la voix : une route ajoute profondeur x source x plage,
        // bornee a la plage ; sa profondeur peut etre reglee par une autre
        // route, sur un seul niveau.
        const auto& table = paramTable();
        const auto apply = [&](float& v, int dest, float depth, int src) {
            const auto& info = table[static_cast<std::size_t>(dest)];
            v = std::clamp(v + depth * fxSources_[static_cast<std::size_t>(src)] * (info.max - info.min), info.min, info.max);
        };
        fxShift_.fill(0.0f);
        for (int r = 0; r < numRoutes; ++r)
        {
            const Route& route = routes[static_cast<std::size_t>(r)];
            if (!live(route) || !isCase(route.dest))
                continue;
            float depth = patch_.params[static_cast<std::size_t>(param::ofRoute(r))];
            for (int q = 0; q < numRoutes; ++q)
                if (live(routes[static_cast<std::size_t>(q)]) && routes[static_cast<std::size_t>(q)].dest == param::ofRoute(r))
                    apply(depth, param::ofRoute(r), patch_.params[static_cast<std::size_t>(param::ofRoute(q))],
                          routes[static_cast<std::size_t>(q)].source);
            if (depth == 0.0f)
                continue;
            const auto c = static_cast<std::size_t>((route.dest - param::fxFirst) / efx::count);
            const float base = patch_.params[static_cast<std::size_t>(route.dest)];
            float v = base + fxShift_[c];
            apply(v, route.dest, depth, route.source);
            fxShift_[c] = v - base;
        }
        return true;
    }

    void Synth::watch(int slot, int id)
    {
        if (slot >= 0 && slot < Live::cases)
            watched_[static_cast<std::size_t>(slot)] = id;
    }

    void Synth::live(Live& out) const
    {
        out = {};
        out.ids = watched_;
        const Voice* last = nullptr;
        for (const auto& v : voices_)
            if (v.active() && (last == nullptr || v.age() > last->age()))
                last = &v;
        if (last != nullptr)
        {
            last->live(out);
            return;
        }
        for (std::size_t k = 0; k < out.ids.size(); ++k)
            out.values[k] = param(out.ids[k]);
    }

    int Synth::activeVoices() const
    {
        return static_cast<int>(std::count_if(voices_.begin(), voices_.end(), [](const Voice& v) { return v.active(); }));
    }
}

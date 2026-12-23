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
        patch_ = patch;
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

    void Synth::noteOn(int note, float velocity)
    {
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
        for (auto& v : voices_)
            if (v.held() && v.note() == note)
                v.release();
    }

    void Synth::allNotesOff()
    {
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
        const std::array<int, numFilters> types{static_cast<int>(patch_.params[param::ofFilter(0, flt::type)]),
                                                static_cast<int>(patch_.params[param::ofFilter(1, flt::type)])};
        filters_.process(buses_, types, patch_.params[param::filterRouting] > 0.5f, rate_, n, bufferLeft_.data(),
                         bufferRight_.data());

        left_.process(bufferLeft_.data(), left, frames);
        right_.process(bufferRight_.data(), right, frames);
        for (int i = 0; i < frames; ++i)
        {
            left[i] *= headroom;
            right[i] *= headroom;
        }
    }

    int Synth::activeVoices() const
    {
        return static_cast<int>(std::count_if(voices_.begin(), voices_.end(), [](const Voice& v) { return v.active(); }));
    }
}

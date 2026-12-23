#include "engine/Synth.h"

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
        loadPatch(defaultPatch());
    }

    void Synth::loadPatch(const Patch& patch)
    {
        for (auto& v : voices_)
            v.kill();
        patch_ = patch;
        heard_ = patch_.matrices.at(patch_.params[param::matrixPosition]);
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
        chosen->start(note, std::clamp(velocity, 0.0f, 1.0f), patch_.params.data(), rate_, ++clock_);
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

    void Synth::process(float* left, float* right, int frames)
    {
        frames = std::clamp(frames, 0, blockSize);
        const int n = frames * factor_;
        std::fill_n(bufferLeft_.begin(), n, 0.0f);
        std::fill_n(bufferRight_.begin(), n, 0.0f);

        const MatrixState target = patch_.matrices.at(patch_.params[param::matrixPosition]);
        if (n > 0)
            for (auto& v : voices_)
                if (v.active())
                {
                    v.update(patch_.params.data());
                    v.render(bufferLeft_.data(), bufferRight_.data(), n, heard_, target);
                }
        heard_ = target;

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

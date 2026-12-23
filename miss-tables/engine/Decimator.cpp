#include "engine/Decimator.h"

#include "engine/Config.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace misstables
{
    Decimator::Decimator(int factor) : factor_(factor)
    {
        if (factor_ <= 1)
            return;
        const int count = 32 * factor_ - 1;
        const double cutoff = 0.45 / static_cast<double>(factor_); // en cycles par echantillon
        const double mid = 0.5 * static_cast<double>(count - 1);
        taps_.resize(static_cast<std::size_t>(count));
        double sum = 0.0;
        for (int i = 0; i < count; ++i)
        {
            const double x = static_cast<double>(i) - mid;
            const double sinc = x == 0.0 ? 2.0 * cutoff : std::sin(2.0 * std::numbers::pi * cutoff * x) / (std::numbers::pi * x);
            const double w = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(count - 1);
            const double blackman = 0.42 - 0.5 * std::cos(w) + 0.08 * std::cos(2.0 * w);
            taps_[static_cast<std::size_t>(i)] = static_cast<float>(sinc * blackman);
            sum += sinc * blackman;
        }
        for (auto& t : taps_)
            t = static_cast<float>(static_cast<double>(t) / sum);
        work_.assign(static_cast<std::size_t>(count - 1 + blockSize * factor_), 0.0f);
    }

    void Decimator::process(const float* in, float* out, int frames)
    {
        if (factor_ <= 1)
        {
            std::copy(in, in + frames, out);
            return;
        }
        const std::size_t history = taps_.size() - 1;
        const std::size_t fresh = static_cast<std::size_t>(frames * factor_);
        std::copy(in, in + fresh, work_.begin() + static_cast<std::ptrdiff_t>(history));
        for (int f = 0; f < frames; ++f)
        {
            const float* x = work_.data() + static_cast<std::size_t>(f * factor_) + (static_cast<std::size_t>(factor_) - 1);
            float acc = 0.0f;
            for (std::size_t t = 0; t < taps_.size(); ++t)
                acc += taps_[t] * x[t];
            out[f] = acc;
        }
        std::copy(work_.begin() + static_cast<std::ptrdiff_t>(fresh),
                  work_.begin() + static_cast<std::ptrdiff_t>(fresh + history), work_.begin());
    }
}

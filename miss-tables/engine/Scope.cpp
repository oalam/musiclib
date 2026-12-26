#include "engine/Scope.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    void Scope::push(const float* left, const float* right, int frames, double hertz, std::uint64_t voice) noexcept
    {
        if (voice != 0 && hertz > 0.0)
        {
            if (voice != voice_)
                phase_ = 0.0;
            voice_ = voice;
            hertz_ = hertz;
        }
        for (int i = 0; i < frames; ++i)
            ring_[static_cast<std::size_t>((written_ + static_cast<std::uint64_t>(i)) % size)] = 0.5f * (left[i] + right[i]);
        written_ += static_cast<std::uint64_t>(frames);
        if (hertz_ <= 0.0 || frames <= 0)
            return;
        // La periode qui finit dans ce bloc deplace l'ancre : le trace part
        // toujours du meme point de la periode et ne defile pas.
        const double step = hertz_ / sampleRate;
        phase_ += step * static_cast<double>(frames);
        if (phase_ >= 1.0)
        {
            phase_ -= std::floor(phase_);
            const auto back = static_cast<std::uint64_t>(std::llround(phase_ / step));
            anchor_ = written_ - std::min(back, written_);
        }
    }

    void Scope::read(ScopeFrame& out) const noexcept
    {
        out = {};
        if (hertz_ <= 0.0)
            return;
        out.hertz = static_cast<float>(hertz_);
        const auto period = static_cast<std::uint64_t>(std::clamp(std::llround(sampleRate / hertz_), 2LL, static_cast<long long>(size / 2)));
        // La periode doit etre entiere et encore dans le tampon.
        if (anchor_ < period || written_ - (anchor_ - period) > static_cast<std::uint64_t>(size))
            return;
        const std::uint64_t first = anchor_ - period;
        const int points = static_cast<int>(std::min<std::uint64_t>(period, ScopeFrame::columns));
        float peak = 0.0f;
        for (int c = 0; c < points; ++c)
        {
            const std::uint64_t from = period * static_cast<std::uint64_t>(c) / static_cast<std::uint64_t>(points);
            const std::uint64_t to = std::max(from + 1, period * static_cast<std::uint64_t>(c + 1) / static_cast<std::uint64_t>(points));
            float low = ring_[static_cast<std::size_t>((first + from) % size)];
            float high = low;
            for (std::uint64_t i = from; i < to; ++i)
            {
                const float x = ring_[static_cast<std::size_t>((first + i) % size)];
                if (!std::isfinite(x))
                {
                    out = {};
                    out.hertz = static_cast<float>(hertz_);
                    return;
                }
                low = std::min(low, x);
                high = std::max(high, x);
            }
            out.low[static_cast<std::size_t>(c)] = low;
            out.high[static_cast<std::size_t>(c)] = high;
            peak = std::max({peak, -low, high});
        }
        out.points = points;
        out.peak = peak;
    }

    void Scope::clear() noexcept
    {
        *this = {};
    }
}

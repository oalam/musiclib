// miss-track-fxref : reference de rendus de LoopFx (SPEC.md de miss-tables,
// « Slice 7 : effets », 7.A). Un signal calcule passe dans LoopFx, cas par
// cas ; une empreinte par cas sur la sortie standard. A lancer avant et apres
// une retouche qui ne doit pas changer le son : les deux sorties doivent etre
// identiques (`diff`).
#include "engine/LoopFx.h"

#include <cinttypes>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>

using namespace misstrack;

namespace
{
    constexpr double sampleRate = 48000.0;
    constexpr double samplesPerTick = 1000.0; // 120 BPM : 48 000 * 60 / 120 / 24
    constexpr int frames = 96000;             // 2 s : une mesure
    constexpr int half = frames / 2;

    struct Source // une basse, un accord, des coups de bruit sur les temps : grave, aigu et transitoires
    {
        std::uint32_t state = 0x1234567u;
        float noise() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return (float) (state >> 8) / 8388608.0f - 1.0f;
        }
        void next (int n, float& left, float& right, float& direct) noexcept
        {
            const double t = n / sampleRate;
            const double beat = std::fmod (t, 0.5);
            const auto hit = (float) std::exp (-beat * 30.0);
            const auto bass = (float) (0.5 * std::sin (2.0 * 3.14159265358979 * 55.0 * t));
            const auto chord = (float) (0.15 * (std::sin (2.0 * 3.14159265358979 * 440.0 * t) + std::sin (2.0 * 3.14159265358979 * 659.3 * t)));
            const float n1 = noise(), n2 = noise();
            left = bass + chord + 0.4f * hit * n1;
            right = bass - chord + 0.4f * hit * n2;
            direct = 0.9f * hit * (float) std::sin (2.0 * 3.14159265358979 * 60.0 * beat);
        }
    };

    using Setup = std::function<void (LoopFx&)>;

    // Empreinte FNV-1a de la sortie. `first` regle l'effet au depart, `second` a mi-course.
    void run (const std::string& name, const Setup& first, const Setup& second = {}, bool timed = true)
    {
        LoopFx fx;
        fx.prepare (sampleRate);
        if (timed)
        {
            fx.setSamplesPerTick (samplesPerTick);
            fx.setTick (0.0);
        }
        first (fx);
        Source source;
        std::uint64_t hash = 1469598103934665603ull;
        for (int n = 0; n < frames; ++n)
        {
            if (n == half && second)
                second (fx);
            float l = 0.0f, r = 0.0f, d = 0.0f;
            source.next (n, l, r, d);
            fx.process (l, r, d);
            for (const float v : { l, r })
            {
                std::uint32_t bits = 0;
                std::memcpy (&bits, &v, sizeof bits);
                for (int b = 0; b < 4; ++b)
                {
                    hash ^= (bits >> (8 * b)) & 0xffu;
                    hash *= 1099511628211ull;
                }
            }
        }
        std::printf ("%-28s %016" PRIx64 "\n", name.c_str(), hash);
    }

    Setup targets (ParamValues values)
    {
        return [values] (LoopFx& fx) { fx.setTargets (values); };
    }
}

int main()
{
    run ("neutre", targets ({}));

    // Chaque parametre seul, a trois valeurs, puis ramene au neutre a mi-course. Un second
    // vient avec son principal a 0,7.
    for (int p = 0; p < param::count; ++p)
    {
        const bool bipolar = param::bipolar[(std::size_t) p];
        const float steps[3] = { bipolar ? -0.7f : 0.25f, bipolar ? 0.3f : 0.6f, 1.0f };
        for (int s = 0; s < 3; ++s)
        {
            ParamValues on {};
            on[(std::size_t) p] = steps[s];
            ParamValues off {};
            if (const int main = param::principal (p); main >= 0)
                on[(std::size_t) main] = off[(std::size_t) main] = 0.7f;
            run (std::string (param::names[(std::size_t) p]) + " " + std::to_string (s), targets (on), targets (off));
        }
    }

    // Les 8 formes de NOISE.
    for (int t = 0; t < param::noiseTypes; ++t)
    {
        ParamValues v {};
        v[param::noise] = 0.8f;
        v[param::noise2] = ((float) t + 0.5f) / (float) param::noiseTypes;
        run (std::string ("NOISE ") + param::noiseNames[(std::size_t) t], targets (v),
             [v] (LoopFx& fx) { auto w = v; w[param::noise] = 0.3f; fx.setTargets (w); fx.restartNoise(); });
    }

    // Tout le gabarit d'origine, puis l'ordre renverse et les reglages du menu a mi-course.
    ParamValues all {};
    for (auto& v : all) v = 0.5f;
    all[param::filt] = -0.4f; all[param::gain] = 0.3f; all[param::rise] = 0.6f; all[param::frz] = 0.2f;
    const Setup menu = [all] (LoopFx& fx)
    {
        fx.setOrder ({ param::chor, param::flng, param::noise, param::comb, param::drop, param::duck, param::gate, param::kill, param::filt, param::lofi });
        fx.setDelayTicks (12);
        fx.setDelayFeedback (0.8f);
        fx.setResonance (0.9);
        fx.setTailLowCut (200.0);
        fx.setNoiseLevel (0.5f);
        fx.setNoiseTicks (96);
        fx.setNoiseQ (8.0);
        fx.setFlangerFeedback (0.85f);
        fx.setMotionOrigin (48.0);
        fx.reseedDrop();
        auto v = all;
        v[param::noise] = 1.0f; v[param::rise] = -0.5f; v[param::filt] = 0.6f;
        fx.setTargets (v);
    };
    run ("tout", targets (all));
    run ("tout puis menu", targets (all), menu);
    run ("tout sans tempo", targets (all), menu, false);
    run ("tout puis queues videes", targets (all), [] (LoopFx& fx) { fx.clearTails(); fx.setTargets ({}); });
    run ("tout puis tempo", targets (all), [] (LoopFx& fx) { fx.setSamplesPerTick (700.0); fx.setTick (13.5); });

    // Gel a fond puis relache ; delay et reverbe a fond dans une boucle a plein niveau (limiteur).
    ParamValues tail {};
    tail[param::dly] = 1.0f; tail[param::rev] = 1.0f; tail[param::gain] = 1.0f;
    ParamValues frozen = tail;
    frozen[param::frz] = 1.0f; frozen[param::rise] = 1.0f;
    run ("queues a fond", targets (tail), targets (frozen));
    run ("gel puis relache", targets (frozen), targets (tail));
    return 0;
}

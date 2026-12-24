#include "fx/Chorus.h"
#include "fx/Comb.h"
#include "fx/Delay.h"
#include "fx/DjFilter.h"
#include "fx/Lofi.h"
#include "fx/Noise.h"
#include "fx/Reverb.h"
#include "fx/Svf.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

// Le son des effets est couvert par les tests de LoopFx et par la reference
// `miss-track-fxref` de miss-track. Ici : la forme commune des classes.

namespace
{
    constexpr double rate = 48000.0;

    float sine (int n, double hz) { return (float) std::sin (2.0 * fx::pi * hz * n / rate); }
}

TEST_CASE ("fx : un insert au neutre laisse le signal intact", "[fx]")
{
    fx::Lofi lofi;
    fx::DjFilter filter;
    fx::Kill kill;
    fx::Comb comb;
    fx::Noise noise;
    fx::Chorus chorus;
    lofi.prepare (rate);
    filter.prepare (rate);
    kill.prepare (rate);
    comb.prepare (rate);
    noise.prepare (rate);
    chorus.prepare (rate);
    lofi.update (0.0f);
    filter.update (0.0f, 0.2);
    kill.update (0.0f);
    comb.update (0.0f, 5);
    noise.update (0.0f, fx::noise::up, false, 0.0, 16);
    chorus.update (0.0f, 0.5f);

    for (int n = 0; n < 512; ++n)
    {
        const float in = sine (n, 440.0);
        float l = in, r = -in;
        lofi.process (l, r);
        filter.process (l, r);
        kill.process (l, r);
        comb.process (l, r);
        noise.process (l, r);
        chorus.process (l, r);
        REQUIRE (l == in);
        REQUIRE (r == -in);
    }
}

TEST_CASE ("fx : le passe-bas de Svf laisse le grave et coupe l'aigu", "[fx]")
{
    auto peak = [] (double hz)
    {
        fx::Svf f;
        f.set (1000.0, 0.707, rate);
        float top = 0.0f;
        for (int n = 0; n < 9600; ++n)
        {
            const float out = f.lowPass (sine (n, hz));
            if (n > 4800)
                top = std::max (top, std::abs (out));
        }
        return top;
    };
    REQUIRE_THAT (peak (100.0), Catch::Matchers::WithinAbs (1.0, 0.02));
    REQUIRE (peak (8000.0) < 0.03f); // 3 octaves au-dessus, 12 dB par octave
}

TEST_CASE ("fx : le delay rend l'entree apres son temps, puis la reinjecte", "[fx][delay]")
{
    fx::Delay delay;
    delay.prepare (rate);
    REQUIRE_FALSE (delay.running());
    delay.start (1000.0);
    REQUIRE (delay.running());

    float first = 0.0f, second = 0.0f;
    for (int n = 0; n < 2400; ++n)
    {
        float l = 0.0f, r = 0.0f;
        delay.process (n == 0 ? 1.0f : 0.0f, 0.0f, l, r, 1000.0, 0.0f, 0.5f);
        if (n >= 990 && n < 1010)
            first = std::max (first, std::abs (l));
        if (n >= 1990 && n < 2010)
            second = std::max (second, std::abs (l));
        REQUIRE (r == 0.0f);
    }
    REQUIRE (first > 0.9f);
    REQUIRE (second > 0.05f); // reinjection a 50 %, coloree
    REQUIRE (second < 0.5f);
}

TEST_CASE ("fx : la duree de la reverbe se regle a la preparation", "[fx][reverb]")
{
    auto tail = [] (double seconds)
    {
        fx::Reverb reverb;
        reverb.prepare (rate, seconds);
        reverb.start();
        float level = 0.0f;
        for (int n = 0; n < 48000; ++n)
        {
            float l = 0.0f, r = 0.0f;
            reverb.process (n == 0 ? 1.0f : 0.0f, l, r);
            if (n >= 43200)
                level = std::max (level, std::abs (l));
        }
        return level;
    };
    REQUIRE (tail (0.5) < 0.1f * tail (3.0));
}

TEST_CASE ("fx : la duree de la reverbe se regle en jeu, comme a la preparation", "[fx][reverb]")
{
    // Reglee en jeu avant le son : la meme queue, au bit pres, que reglee a la preparation.
    auto render = [] (bool live)
    {
        fx::Reverb reverb;
        reverb.prepare (rate, live ? 3.0 : 0.5);
        if (live)
            reverb.setSeconds (0.5);
        reverb.start();
        std::vector<float> out;
        for (int n = 0; n < 24000; ++n)
        {
            float l = 0.0f, r = 0.0f;
            reverb.process (n == 0 ? 1.0f : 0.0f, l, r);
            out.push_back (l);
        }
        return out;
    };
    REQUIRE (render (true) == render (false));

    // Raccourcie pendant la queue : elle s'eteint plus vite.
    auto late = [] (bool shorten)
    {
        fx::Reverb reverb;
        reverb.prepare (rate, 3.0);
        reverb.start();
        float level = 0.0f;
        for (int n = 0; n < 48000; ++n)
        {
            if (shorten && n == 12000)
                reverb.setSeconds (0.3);
            float l = 0.0f, r = 0.0f;
            reverb.process (n == 0 ? 1.0f : 0.0f, l, r);
            if (n >= 43200)
                level = std::max (level, std::abs (l));
        }
        return level;
    };
    REQUIRE (late (true) < 0.05f * late (false));
}

TEST_CASE ("fx : le limiteur tient le plafond et laisse passer ce qui est dessous", "[fx]")
{
    fx::Limiter limiter;
    limiter.prepare (rate);
    float l = 0.5f, r = -0.25f;
    limiter.process (l, r, true);
    REQUIRE (l == 0.5f);
    REQUIRE (r == -0.25f);
    l = 2.0f;
    r = -1.0f;
    limiter.process (l, r, true);
    REQUIRE_THAT (l, Catch::Matchers::WithinAbs (fx::Limiter::ceiling, 1.0e-6));
    REQUIRE_THAT (r, Catch::Matchers::WithinAbs (-0.5, 1.0e-6));
}

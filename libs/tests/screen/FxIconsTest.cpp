#include "screen/FxIcons.h"

#include <catch2/catch_test_macros.hpp>

#include <functional>

using screen::Pen;
using screen::Screen;

namespace
{
    constexpr int X = 5, Y = 7, W = 58, H = 28;

    int lit (const Screen& s, int x, int y, int w, int h)
    {
        int n = 0;
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i)
                n += s.get (x + i, y + j) ? 1 : 0;
        return n;
    }

    Screen drawn (const std::function<void (const Pen&)>& draw)
    {
        Screen s;
        draw (Pen { s, X, Y, W, H });
        return s;
    }
}

TEST_CASE ("vignettes d'effet : chaque dessin remplit sa zone et n'en sort pas", "[screen][fxicons]")
{
    namespace fi = screen::fxicon;
    const std::function<void (const Pen&)> drawings[] = {
        [] (const Pen& p) { fi::filt (p, -0.5f, 20.0f); },
        [] (const Pen& p) { fi::filt (p, 0.0f, 20.0f); },
        [] (const Pen& p) { fi::kill (p, 0.5f); },
        [] (const Pen& p) { fi::lofi (p, 0.8f); },
        [] (const Pen& p) { fi::comb (p, 0.7f, 12); },
        [] (const Pen& p) { fi::comb2 (p, 36); },
        [] (const Pen& p) { fi::echoes (p, 0.8f, 0.6f, 10, false); },
        [] (const Pen& p) { fi::echoes (p, 1.0f, 0.6f, 10, true); },
        [] (const Pen& p) { fi::rev (p, 0.9f); },
        [] (const Pen& p) { fi::gain (p, -1.0f); },
        [] (const Pen& p) { fi::noise (p, 1.0f, fx::noise::band, 1.0f); },
        [] (const Pen& p) { fi::noise2 (p, fx::noise::dust); },
        [] (const Pen& p) { fi::chor (p, 1.0f, 0.3f); },
        [] (const Pen& p) { fi::chor2 (p, 1.0f); },
    };
    for (const auto& draw : drawings)
    {
        const Screen s = drawn (draw);
        REQUIRE (lit (s, X, Y, W, H) > 0);
        REQUIRE (lit (s, 0, 0, Screen::width, Screen::height) == lit (s, X, Y, W, H));
    }
}

TEST_CASE ("vignettes d'effet : le dessin suit la valeur", "[screen][fxicons]")
{
    namespace fi = screen::fxicon;
    const auto count = [] (const std::function<void (const Pen&)>& draw) { return lit (drawn (draw), X, Y, W, H); };

    // KILL : plus la coupure monte, moins il reste de son sous la courbe.
    REQUIRE (count ([] (const Pen& p) { fi::kill (p, 0.9f); }) < count ([] (const Pen& p) { fi::kill (p, 0.2f); }));
    // COMB : dents plus hautes avec la quantite, plus nombreuses avec la note.
    REQUIRE (count ([] (const Pen& p) { fi::comb (p, 1.0f, 0); }) > count ([] (const Pen& p) { fi::comb (p, 0.2f, 0); }));
    REQUIRE (count ([] (const Pen& p) { fi::comb (p, 0.5f, 36); }) > count ([] (const Pen& p) { fi::comb (p, 0.5f, 0); }));
    // Echos : la reinjection en garde davantage ; un pas plus long en montre moins.
    REQUIRE (count ([] (const Pen& p) { fi::echoes (p, 1.0f, 0.9f, 8, false); }) > count ([] (const Pen& p) { fi::echoes (p, 1.0f, 0.3f, 8, false); }));
    REQUIRE (count ([] (const Pen& p) { fi::echoes (p, 1.0f, 0.9f, 20, false); }) < count ([] (const Pen& p) { fi::echoes (p, 1.0f, 0.9f, 8, false); }));
    // NOISE : le nuage grandit avec la position ; a 0, le seul pointille du bas.
    REQUIRE (count ([] (const Pen& p) { fi::noise (p, 0.0f, fx::noise::white); }) == (W + 2) / 3);
    REQUIRE (count ([] (const Pen& p) { fi::noise (p, 1.0f, fx::noise::white); }) > count ([] (const Pen& p) { fi::noise (p, 0.4f, fx::noise::white); }));
    // GAIN : rien d'allume plein au neutre, le coin se remplit ensuite.
    REQUIRE (count ([] (const Pen& p) { fi::gain (p, 1.0f); }) > count ([] (const Pen& p) { fi::gain (p, 0.0f); }));
}

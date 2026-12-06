#include "ui/WaveformView.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinRel;
using mrsoundz::WaveformView;

TEST_CASE ("les graduations tombent sur 1, 2 ou 5 fois une puissance de dix", "[ui][waveform]")
{
    // 1 s sur 700 px : 70 px = 100 ms.
    REQUIRE_THAT (WaveformView::tickStepMs (1.0, 700), WithinRel (100.0, 1e-9));
    // 0,3 s sur 700 px : 70 px = 30 ms, arrondi a 50.
    REQUIRE_THAT (WaveformView::tickStepMs (0.3, 700), WithinRel (50.0, 1e-9));
    // 12 ms sur 700 px : 70 px = 1,2 ms, arrondi a 2.
    REQUIRE_THAT (WaveformView::tickStepMs (0.012, 700), WithinRel (2.0, 1e-9));
    // 2 ms sur 700 px : 70 px = 0,2 ms.
    REQUIRE_THAT (WaveformView::tickStepMs (0.002, 700), WithinRel (0.2, 1e-9));
    // 9 s sur 700 px : 70 px = 900 ms, arrondi a 1000.
    REQUIRE_THAT (WaveformView::tickStepMs (9.0, 700), WithinRel (1000.0, 1e-9));
}

TEST_CASE ("pas de graduation sans duree ni largeur", "[ui][waveform]")
{
    REQUIRE (WaveformView::tickStepMs (0.0, 700) == 0.0);
    REQUIRE (WaveformView::tickStepMs (1.0, 0) == 0.0);
}

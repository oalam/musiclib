#include "mk2/Leds.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

// Meme disposition que test_led_reports_layout de mr-brain/tests/test_hid_mk2.py.

using mk2::Button;
using mk2::ButtonLed;
using mk2::LedState;

TEST_CASE ("LED : disposition des trois rapports", "[mk2][leds]")
{
    LedState leds;
    leds.pads[1] = { 1, 2, 3 };
    leds.groups[2] = { 9, 8, 7 };
    leds.button (Button::control) = 255;
    leds.button (Button::noteRepeat) = 10;
    leds.button (Button::shift) = 5;
    leds.button (Button::masterPush) = 99; // sans LED : ignore

    const auto r = leds.reports();

    CHECK (r.pads[0] == 0x80);
    CHECK (r.pads.size() == 1 + 49);
    CHECK (r.pads[1 + 3] == 1);
    CHECK (r.pads[1 + 4] == 2);
    CHECK (r.pads[1 + 5] == 3);

    CHECK (r.groups[0] == 0x81);
    CHECK (r.groups.size() == 1 + 57);
    const std::array<std::uint8_t, 6> twice { 9, 8, 7, 9, 8, 7 };
    CHECK (std::equal (twice.begin(), twice.end(), r.groups.begin() + 1 + 12));
    CHECK (r.groups[1 + 55] == 5); // SHIFT

    CHECK (r.buttons[0] == 0x82);
    CHECK (r.buttons.size() == 1 + 32);
    CHECK (r.buttons[1 + 0] == 255);
    CHECK (r.buttons[1 + 30] == 10);
    CHECK (std::count (r.buttons.begin() + 1, r.buttons.end(), 99) == 0);
    CHECK (std::count (r.groups.begin() + 1, r.groups.end(), 99) == 0);
}

TEST_CASE ("LED eteintes : trois rapports a zero, identifiant a part", "[mk2][leds]")
{
    const auto r = LedState {}.reports();
    CHECK (std::all_of (r.pads.begin() + 1, r.pads.end(), [] (auto v) { return v == 0; }));
    CHECK (std::all_of (r.groups.begin() + 1, r.groups.end(), [] (auto v) { return v == 0; }));
    CHECK (std::all_of (r.buttons.begin() + 1, r.buttons.end(), [] (auto v) { return v == 0; }));
}

TEST_CASE ("LED des boutons : rapport et index", "[mk2][leds]")
{
    const auto at = [] (Button b) { return mk2::buttonLed (b); };

    CHECK (at (Button::control).report == ButtonLed::Report::buttons);
    CHECK (at (Button::control).index == 0);
    CHECK (at (Button::display1).index == 8);
    CHECK (at (Button::scene).index == 16);
    CHECK (at (Button::mute).index == 23);
    CHECK (at (Button::volume).index == 24);
    CHECK (at (Button::noteRepeat).index == 30);

    CHECK (at (Button::restart).report == ButtonLed::Report::groups);
    CHECK (at (Button::restart).index == 48);
    CHECK (at (Button::play).index == 52);
    CHECK (at (Button::shift).index == 55);

    CHECK (at (Button::masterPush).report == ButtonLed::Report::none);
    CHECK (at (Button::groupA).report == ButtonLed::Report::none);
    CHECK (at (Button::groupH).report == ButtonLed::Report::none);
}

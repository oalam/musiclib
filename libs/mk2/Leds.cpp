#include "mk2/Leds.h"

namespace mk2
{

namespace
{
    /** Ordre du rapport 0x82 (enum Led de cabl, 0 a 30). */
    constexpr std::array<Button, 31> buttonLedOrder {
        Button::control, Button::step, Button::browse, Button::sampling,
        Button::browseLeft, Button::browseRight, Button::all, Button::autoWrite,
        Button::display1, Button::display2, Button::display3, Button::display4,
        Button::display5, Button::display6, Button::display7, Button::display8,
        Button::scene, Button::pattern, Button::padMode, Button::navigate,
        Button::duplicate, Button::select, Button::solo, Button::mute,
        Button::volume, Button::swing, Button::tempo, Button::masterLeft,
        Button::masterRight, Button::enter, Button::noteRepeat,
    };

    constexpr int transportLedBase = 48; // apres les 8 groupes de 6 octets
}

ButtonLed buttonLed (Button button) noexcept
{
    if (button >= Button::restart && button <= Button::shift)
        return { ButtonLed::Report::groups, transportLedBase + ((int) button - (int) Button::restart) };

    for (std::size_t i = 0; i < buttonLedOrder.size(); ++i)
        if (buttonLedOrder[i] == button)
            return { ButtonLed::Report::buttons, (int) i };

    return {};
}

LedReports LedState::reports() const noexcept
{
    LedReports out;
    out.pads[0] = reportLedPads;
    out.groups[0] = reportLedGroups;
    out.buttons[0] = reportLedButtons;

    for (std::size_t i = 0; i < pads.size(); ++i)
    {
        out.pads[1 + 3 * i] = pads[i].r;
        out.pads[2 + 3 * i] = pads[i].g;
        out.pads[3 + 3 * i] = pads[i].b;
    }

    for (std::size_t i = 0; i < groups.size(); ++i)
        for (std::size_t led = 0; led < 2; ++led) // deux LED par bouton de groupe
        {
            const std::size_t at = 1 + 6 * i + 3 * led;
            out.groups[at] = groups[i].r;
            out.groups[at + 1] = groups[i].g;
            out.groups[at + 2] = groups[i].b;
        }

    for (int b = 0; b < buttonCount; ++b)
    {
        const auto where = buttonLed ((Button) b);
        const auto value = buttons[(std::size_t) b];
        if (where.report == ButtonLed::Report::buttons)
            out.buttons[(std::size_t) (1 + where.index)] = value;
        else if (where.report == ButtonLed::Report::groups)
            out.groups[(std::size_t) (1 + where.index)] = value;
    }
    return out;
}

} // namespace mk2

#include "host/Mk2Facade.h"

#include "engine/Messages.h"

#include <algorithm>

namespace misstrack::facade
{

namespace
{
    /** CC du bouton dans la table, ou -1 hors table. */
    int buttonController (::mk2::Button button) noexcept
    {
        switch (button)
        {
            case ::mk2::Button::masterPush: return cc::masterPush;
            case ::mk2::Button::shift:      return cc::shift;
            case ::mk2::Button::rec:        return cc::capture;
            case ::mk2::Button::erase:      return cc::clear;
            default:                        return -1;
        }
    }
}

void relative (int controller, int delta, Controls& out) noexcept
{
    while (delta != 0)
    {
        const int n = std::clamp (delta, -relativeMax, relativeMax);
        out.push ({ controller, cc::relativeCenter + n });
        delta -= n;
    }
}

Controls Translator::translate (const ::mk2::Event& event) noexcept
{
    Controls out;
    switch (event.kind)
    {
        case ::mk2::Event::Kind::encoder:
            if (event.index == 0)
                relative (cc::master, event.delta, out);
            else if (event.index <= ::mk2::encoderCount)
                relative (cc::encoderFirst + event.index - 1, event.delta, out);
            break;

        case ::mk2::Event::Kind::button:
        {
            // GROUP A a H : banques A a H, a l'appui.
            const int group = event.index - (int) ::mk2::Button::groupA;
            if (group >= 0 && group <= cc::bankLast - cc::bankFirst)
            {
                if (event.pressed)
                    out.push ({ cc::bankFirst + group, pressedValue });
                break;
            }
            // Boutons au-dessus des ecrans : boutons de scene, a l'appui et au relachement.
            const int scene = event.index - (int) ::mk2::Button::display1;
            if (scene >= 0 && scene <= cc::sceneLast - cc::sceneFirst)
            {
                scenes[(std::size_t) scene] = event.pressed;
                out.push ({ cc::sceneFirst + scene, event.pressed ? pressedValue : releasedValue });
                break;
            }
            const int controller = buttonController ((::mk2::Button) event.index);
            if (controller < 0)
                break;
            buttons[(std::size_t) (controller - cc::masterPush)] = event.pressed;
            out.push ({ controller, event.pressed ? pressedValue : releasedValue });
            break;
        }

        case ::mk2::Event::Kind::pad: // liberes, sans role (slice 13)
            break;
    }
    return out;
}

Controls Translator::releaseAll() noexcept
{
    Controls out;
    for (std::size_t i = 0; i < buttons.size(); ++i)
        if (buttons[i])
            out.push ({ cc::masterPush + (int) i, releasedValue });
    for (std::size_t i = 0; i < scenes.size(); ++i)
        if (scenes[i])
            out.push ({ cc::sceneFirst + (int) i, releasedValue });
    buttons.fill (false);
    scenes.fill (false);
    return out;
}

Held Translator::held() const noexcept
{
    return { buttons[(std::size_t) (cc::capture - cc::masterPush)] };
}

::mk2::LedState leds (const Status& status, const Held& held) noexcept
{
    ::mk2::LedState state;
    state.button (::mk2::Button::rec) = held.rec ? ::mk2::ledMax : ledRest;

    state.groups[(std::size_t) std::clamp (status.bank, 0, ::mk2::groupCount - 1)] = bankFull;

    const int first = status.bank * Scenes::types;
    for (int t = 0; t < Scenes::types; ++t)
    {
        auto& led = state.buttons[(std::size_t) ::mk2::Button::display1 + (std::size_t) t];
        if (status.scene[Scenes::b] == first + t)
            led = ::mk2::ledMax;
        else if ((status.sceneMask >> (first + t) & 1u) != 0)
            led = ledRest;
    }
    return state;
}

} // namespace misstrack::facade

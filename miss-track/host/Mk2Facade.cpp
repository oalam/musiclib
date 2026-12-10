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
            case ::mk2::Button::groupA:     return cc::buttonA;
            case ::mk2::Button::groupB:     return cc::buttonB;
            case ::mk2::Button::rec:        return cc::capture;
            case ::mk2::Button::erase:      return cc::clear;
            default:                        return -1;
        }
    }

    /** Index du rapport (et de la LED) depuis le rang de la scene, de 0 a 15. */
    std::size_t padOfScene (int rank) noexcept
    {
        return (std::size_t) ::mk2::padIndex (rank + 1); // rang borne par l'appelant : ne leve pas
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
            // GROUP E a H : pages 1 a 4 des pads, a l'appui.
            const int group = event.index - (int) ::mk2::Button::groupE;
            if (group >= 0 && group <= cc::pageLast - cc::pageFirst)
            {
                if (event.pressed)
                    out.push ({ cc::pageFirst + group, pressedValue });
                break;
            }
            const int controller = buttonController ((::mk2::Button) event.index);
            if (controller < 0)
                break;
            buttons[(std::size_t) (controller - cc::masterPush)] = event.pressed;
            out.push ({ controller, event.pressed ? pressedValue : releasedValue });
            break;
        }

        case ::mk2::Event::Kind::pad:
        {
            if (event.index < 0 || event.index >= ::mk2::padCount)
                break;
            bool& down = pads[(std::size_t) event.index];
            if (down == event.pressed)
                break;
            down = event.pressed;
            const int label = ::mk2::padLabel (event.index); // index borne plus haut : ne leve pas
            out.push ({ cc::padFirst + label - 1, event.pressed ? pressedValue : releasedValue });
            break;
        }
    }
    return out;
}

Controls Translator::releaseAll() noexcept
{
    Controls out;
    for (std::size_t i = 0; i < buttons.size(); ++i)
        if (buttons[i])
            out.push ({ cc::masterPush + (int) i, releasedValue });
    for (int rank = 0; rank < ::mk2::padCount; ++rank)
        if (pads[padOfScene (rank)])
            out.push ({ cc::padFirst + rank, releasedValue });
    buttons.fill (false);
    pads.fill (false);
    return out;
}

Held Translator::held() const noexcept
{
    return { buttons[(std::size_t) (cc::buttonA - cc::masterPush)],
             buttons[(std::size_t) (cc::buttonB - cc::masterPush)],
             buttons[(std::size_t) (cc::capture - cc::masterPush)] };
}

::mk2::LedState leds (const Status& status, const Held& held) noexcept
{
    ::mk2::LedState state;
    state.button (::mk2::Button::rec) = held.rec ? ::mk2::ledMax : ledRest;

    const std::array<bool, 2> sideHeld { held.a, held.b };
    for (std::size_t side = 0; side < 2; ++side)
    {
        if (sideHeld[side])
            state.groups[side] = sideFull[side];
        else if (status.scene[side] >= 0)
            state.groups[side] = sideRest[side];
    }

    // Page des pads : GROUP E a H, la page courante en pleine lumiere.
    for (int p = 0; p <= cc::pageLast - cc::pageFirst; ++p)
        state.groups[(std::size_t) (4 + p)] = p == status.page ? sideFull[0] : ::mk2::Rgb {};

    const int first = status.page * ::mk2::padCount; // les pads montrent les 16 scenes de la page
    for (int rank = 0; rank < ::mk2::padCount; ++rank)
        if ((status.sceneMask >> (first + rank) & 1u) != 0)
            state.pads[padOfScene (rank)] = sceneGroupDim[(std::size_t) (rank / 4)];

    for (int side = 1; side >= 0; --side) // A en dernier : il l'emporte sur B
    {
        if (status.heldSide >= 0 && status.heldSide != side)
            continue;
        const int rank = status.scene[(std::size_t) side] - first; // hors de la page : rien, l'ecran donne le numero
        if (rank >= 0 && rank < ::mk2::padCount)
            state.pads[padOfScene (rank)] = sideFull[(std::size_t) side];
    }
    return state;
}

} // namespace misstrack::facade

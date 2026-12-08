#include "engine/Menu.h"

#include <algorithm>
#include <cstdio>

namespace mrtrackz
{

namespace menu
{
    int lineCount (Page page) noexcept
    {
        switch (page)
        {
            case Page::root: return 2;
            case Page::fx:   return 1 + settingCount;
            case Page::closed: break;
        }
        return 0;
    }

    const char* lineName (Page page, int line) noexcept
    {
        if (line <= 0 || line >= lineCount (page))
            return "BACK";
        return page == Page::root ? "FX" : items[(std::size_t) (line - 1)].name;
    }

    int settingOf (Page page, int line) noexcept
    {
        return page == Page::fx && line >= 1 && line <= settingCount ? line - 1 : -1;
    }

    void valueText (int setting, int value, char* out, std::size_t size) noexcept
    {
        const auto rank = (std::size_t) std::clamp (value, 0, 3);
        if (setting == delayTime)
            std::snprintf (out, size, "%s", delayNames[rank]);
        else if (setting == retrigDivision)
            std::snprintf (out, size, "%s", retrigNames[rank]);
        else
            std::snprintf (out, size, "%d%%", value);
    }
}

void Menu::press() noexcept
{
    using menu::Page;
    switch (state.page)
    {
        case Page::closed:
            state.page = Page::root;
            state.cursor = 0;
            break;
        case Page::root:
            if (state.cursor == 0)
                close();
            else
            {
                state.page = Page::fx;
                state.cursor = 0;
            }
            break;
        case Page::fx:
            if (state.cursor == 0) // BACK : retour a la racine, sur la rubrique quittee
            {
                state.page = Page::root;
                state.cursor = 1;
                state.editing = false;
            }
            else
                state.editing = ! state.editing;
            break;
    }
}

bool Menu::turn (int steps) noexcept
{
    if (! isOpen())
        return false;

    const int setting = menu::settingOf (state.page, state.cursor);
    if (state.editing && setting >= 0)
    {
        const auto& item = menu::items[(std::size_t) setting];
        auto& value = state.values[(std::size_t) setting];
        const int before = value;
        value = std::clamp (value + steps * item.step, item.min, item.max);
        return value != before;
    }

    state.cursor = std::clamp (state.cursor + steps, 0, menu::lineCount (state.page) - 1);
    return false;
}

void Menu::close() noexcept
{
    state.page = menu::Page::closed;
    state.cursor = 0;
    state.editing = false;
}

} // namespace mrtrackz

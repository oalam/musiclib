#include "engine/Menu.h"

#include <algorithm>
#include <cstdio>

namespace misstrack
{

namespace menu
{
    int lineCount (Page page) noexcept
    {
        switch (page)
        {
            case Page::root:  return 4;
            case Page::fx:    return 1 + settingCount;
            case Page::scene: return 3;
            case Page::project: return 4;
            case Page::closed: break;
        }
        return 0;
    }

    const char* lineName (Page page, int line) noexcept
    {
        if (line <= 0 || line >= lineCount (page))
            return "BACK";
        if (page == Page::root)
            return line == 1 ? "FX" : line == 2 ? "SCENE" : "PROJECT";
        if (page == Page::project)
            return line == projectLine ? "PROJ" : line == 2 ? "LOAD" : "SAVE";
        if (page == Page::scene)
            return line == 1 ? "CLR A" : "CLR B";
        return items[(std::size_t) (line - 1)].name;
    }

    int settingOf (Page page, int line) noexcept
    {
        return page == Page::fx && line >= 1 && line <= settingCount ? line - 1 : -1;
    }

    Action actionOf (Page page, int line) noexcept
    {
        if (page == Page::scene)
            return line == 1 ? Action::clearSceneA : line == 2 ? Action::clearSceneB : Action::none;
        if (page == Page::project)
            return line == 2 ? Action::loadProject : line == 3 ? Action::saveProject : Action::none;
        return Action::none;
    }

    void valueText (int setting, int value, char* out, std::size_t size) noexcept
    {
        const auto rank = (std::size_t) std::clamp (value, 0, 3);
        if (setting == delayTime)
            std::snprintf (out, size, "%s", delayNames[rank]);
        else if (setting == retrigDivision)
            std::snprintf (out, size, "%s", retrigNames[rank]);
        else if (setting == lowCut)
            std::snprintf (out, size, "%s", lowCutNames[rank]);
        else if (setting == lfoWave)
            std::snprintf (out, size, "%s", lfoWaveNames[rank]);
        else if (setting == retrigMode)
            std::snprintf (out, size, "%s", retrigModeNames[(std::size_t) std::clamp (value, 0, 1)]);
        else if (setting == noiseTime)
            std::snprintf (out, size, "%s", noiseTimeNames[(std::size_t) std::clamp (value, 0, 4)]);
        else if (setting == noiseRes)
            std::snprintf (out, size, "%s", noiseResNames[(std::size_t) std::clamp (value, 0, 1)]);
        else
            std::snprintf (out, size, "%d%%", value);
    }
}

menu::Action Menu::press() noexcept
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
                state.page = state.cursor == 1 ? Page::fx : state.cursor == 2 ? Page::scene : Page::project;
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
        case Page::scene:
        case Page::project:
            if (state.cursor == 0)
            {
                state.cursor = state.page == Page::scene ? 2 : 3;
                state.page = Page::root;
                state.editing = false;
            }
            else if (menu::actionOf (state.page, state.cursor) == menu::Action::none) // `PROJ` : numero vise
                state.editing = ! state.editing;
            else if (! state.confirming) // premier appui : demande de confirmation
                state.confirming = true;
            else
            {
                state.confirming = false;
                return menu::actionOf (state.page, state.cursor);
            }
            break;
    }
    return menu::Action::none;
}

bool Menu::turn (int steps) noexcept
{
    if (! isOpen())
        return false;

    state.confirming = false; // la molette annule une demande de confirmation
    const int setting = menu::settingOf (state.page, state.cursor);
    if (state.editing && setting >= 0)
    {
        const auto& item = menu::items[(std::size_t) setting];
        auto& value = state.values[(std::size_t) setting];
        const int before = value;
        value = std::clamp (value + steps * item.step, item.min, item.max);
        return value != before;
    }

    if (state.editing && state.page == menu::Page::project && state.cursor == menu::projectLine)
    {
        state.project = std::clamp (state.project + steps, 0, menu::projectCount - 1);
        return false;
    }

    state.cursor = std::clamp (state.cursor + steps, 0, menu::lineCount (state.page) - 1);
    return false;
}

void Menu::setValues (const menu::Values& values) noexcept
{
    for (std::size_t i = 0; i < values.size(); ++i)
        state.values[i] = std::clamp (values[i], menu::items[i].min, menu::items[i].max);
}

void Menu::setProject (int number) noexcept
{
    state.project = std::clamp (number, 0, menu::projectCount - 1);
}

void Menu::close() noexcept
{
    state.page = menu::Page::closed;
    state.cursor = 0;
    state.editing = false;
    state.confirming = false;
}

} // namespace misstrack

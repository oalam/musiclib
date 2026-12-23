#include "engine/Mod.h"

#include <array>

namespace misstables
{
    namespace
    {
        constexpr std::array<std::string_view, source::count> names{
            "env1", "env2", "env3", "lfo1", "lfo2", "lfo3", "lfo4",
            "op1.env", "op2.env", "op3.env", "op4.env", "amp.env",
            "velocity", "pressure", "key", "wheel", "bend",
            "macro1", "macro2", "macro3", "macro4", "macro5", "macro6", "macro7", "macro8"};
    }

    std::string_view sourceName(int id)
    {
        return id < 0 || id >= source::count ? std::string_view{} : names[static_cast<std::size_t>(id)];
    }

    int findSource(std::string_view name)
    {
        for (std::size_t i = 0; i < names.size(); ++i)
            if (names[i] == name)
                return static_cast<int>(i);
        return source::none;
    }
}

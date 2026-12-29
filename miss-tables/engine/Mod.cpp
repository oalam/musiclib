#include "engine/Mod.h"

#include "engine/Params.h"

#include <array>
#include <utility>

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

    namespace
    {
        // Debut du nom d'un parametre vers le module ecrit a l'ecran. Les
        // macros, les routes et les effets forment chacun un seul module.
        constexpr std::array<std::pair<std::string_view, std::string_view>, 22> groupNames{{
            {"op1", "OP1"}, {"op2", "OP2"}, {"op3", "OP3"}, {"op4", "OP4"}, {"source", "SRC"}, {"matrix", "MATRIX"},
            {"filter1", "FILTER1"}, {"filter2", "FILTER2"}, {"resonator", "RESO"}, {"amp", "AMP"},
            {"env1", "ENV1"}, {"env2", "ENV2"}, {"env3", "ENV3"}, {"lfo1", "LFO1"}, {"lfo2", "LFO2"}, {"lfo3", "LFO3"}, {"lfo4", "LFO4"},
            {"route", "ROUTE"}, {"fx", "FX"}, {"macro", "MACRO"}, {"voice", "VOICE"}, {"accent", "ACCENT"}}};

        int groupOfName(std::string_view name)
        {
            std::string_view head = name.substr(0, name.find('.'));
            // Le pied / largeur de la voix se regle en page 2 de FILTER1 (slice 24).
            if (name == "filter.base" || name == "filter.width")
                head = "filter1";
            for (const std::string_view whole : {std::string_view("route"), std::string_view("fx"), std::string_view("macro")})
                if (head.substr(0, whole.size()) == whole)
                    head = whole;
            for (std::size_t g = 0; g < groupNames.size(); ++g)
                if (groupNames[g].first == head)
                    return static_cast<int>(g);
            return -1;
        }

        bool endsWith(std::string_view text, std::string_view tail)
        {
            return text.size() >= tail.size() && text.substr(text.size() - tail.size()) == tail;
        }
    }

    const std::vector<DestGroup>& destGroups()
    {
        static const std::vector<DestGroup> groups = []
        {
            std::vector<DestGroup> g;
            for (const auto& [head, shown] : groupNames)
                g.push_back({std::string(shown), {}});
            const auto& table = paramTable();
            for (std::size_t i = 0; i < table.size(); ++i)
            {
                const ParamInfo& info = table[i];
                const int at = groupOfName(info.name);
                if (at < 0 || !info.continuous || endsWith(info.name, ".attack") || endsWith(info.name, ".decay") || endsWith(info.name, ".release") || endsWith(info.name, ".delay"))
                    continue;
                g[static_cast<std::size_t>(at)].ids.push_back(static_cast<int>(i));
            }
            return g;
        }();
        return groups;
    }

    int destGroupOf(int id)
    {
        if (id < 0 || id >= param::count)
            return -1;
        return groupOfName(paramTable()[static_cast<std::size_t>(id)].name);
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

#include "engine/Block.h"

#include "engine/Effects.h"
#include "engine/Filters.h"
#include "engine/Params.h"
#include "engine/Processor.h"
#include "engine/Resonator.h"
#include "engine/Source.h"

#include <algorithm>

namespace misstables
{
    namespace
    {
        template <class Table>
        std::string_view labelIn(const Table& table, int type, int index)
        {
            if (type < 1 || type > static_cast<int>(table.size()))
                return {};
            const auto& labels = table[static_cast<std::size_t>(type - 1)].info.labels;
            return index < static_cast<int>(labels.size()) ? labels[static_cast<std::size_t>(index)] : std::string_view{};
        }
    }

    const CaseInfo* caseAt(const BlockInfo& info, int index)
    {
        for (const CaseInfo& c : info.cases)
            if (caseIndex(c) == index)
                return &c;
        return nullptr;
    }

    std::string checkCases(const BlockInfo& info, const std::vector<std::string_view>& reserved, int maxCases)
    {
        const std::string who = std::string(info.name) + " : ";
        if (static_cast<int>(info.cases.size()) > maxCases)
            return who + "plus de " + std::to_string(maxCases) + " cases";
        for (std::size_t i = 0; i < info.cases.size(); ++i)
        {
            const CaseInfo& c = info.cases[i];
            const std::string what = who + "declaration " + std::to_string(i + 1) + " (" + std::string(c.key) + ") : ";
            if (c.key.empty())
                return what + "nom de patch vide";
            for (const char ch : c.key)
                if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')))
                    return what + "nom de patch hors minuscules et chiffres";
            if (std::find(reserved.begin(), reserved.end(), c.key) != reserved.end())
                return what + "nom de patch reserve";
            const auto dots = std::count(c.label.begin(), c.label.end(), '.');
            if (c.label.empty() || c.label.size() > (dots == 1 || c.label == "RATIO" ? 5u : 4u))
                return what + "nom court vide ou trop long";
            if (c.title.empty())
                return what + "nom long vide";
            if (c.def < 0.0f || c.def > 1.0f)
                return what + "defaut hors de 0 a 1";
            if (c.steps < 0 || c.steps == 1)
                return what + "nombre de crans a 0 ou au moins 2";
            if (c.page < 1 || c.page > 4 || c.encoder < 0 || c.encoder > 7)
                return what + "place hors des 4 pages de 8";
            for (std::size_t j = 0; j < i; ++j)
            {
                if (info.cases[j].key == c.key)
                    return what + "nom de patch en double";
                if (info.cases[j].page == c.page && info.cases[j].encoder == c.encoder)
                    return what + "place deja prise";
            }
        }
        return {};
    }

    std::string_view blockLabel(int id, int type)
    {
        // Source : le nom court de la case pour une machine ; harmonics,
        // timbre, morph, aux pour un modele de Plaits.
        if (param::isSourceCase(id))
        {
            const int index = id - param::srcCaseFirst;
            const BlockInfo* info = sourceInfo(type);
            if (info != nullptr && info->machine())
            {
                const CaseInfo* declared = caseAt(*info, index);
                return declared != nullptr ? declared->label : std::string_view{};
            }
            return labelIn(sourceTable(), type, index);
        }
        // Resonateur : structure, brightness, damping, position.
        if (id >= param::resoStructure && id <= param::resoPosition)
            return labelIn(resonatorTable(), type, id - param::resoStructure);
        // Filtre : cutoff, res, morph, pour chacun des deux filtres.
        for (int f = 0; f < numFilters; ++f)
        {
            if (id == param::ofFilter(f, flt::cutoff))
                return labelIn(filterTable(), type, 0);
            if (id == param::ofFilter(f, flt::res))
                return labelIn(filterTable(), type, 1);
            if (id == param::ofFilter(f, flt::morph))
                return labelIn(filterTable(), type, 2);
        }
        // Effet de partie : value, pour chacune des 8 cases.
        for (int c = 0; c < efx::cases; ++c)
            if (id == param::ofFx(c, efx::value))
                return labelIn(effectTable(), type, 0);
        // Traitement d'operateur : amount, pour chaque emplacement de chaque operateur.
        if (id >= 0 && id < numOps * param::perOp)
        {
            const int p = id % param::perOp;
            if (p == op::proc1Amount || p == op::proc2Amount)
                return labelIn(processorTable(), type, 0);
        }
        return {};
    }
}

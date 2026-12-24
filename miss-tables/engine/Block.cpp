#include "engine/Block.h"

#include "engine/Effects.h"
#include "engine/Filters.h"
#include "engine/Params.h"
#include "engine/Processor.h"
#include "engine/Resonator.h"
#include "engine/Source.h"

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

    std::string_view blockLabel(int id, int type)
    {
        // Source : harmonics, timbre, morph, aux.
        if (id >= param::srcHarmonics && id <= param::srcAux)
            return labelIn(sourceTable(), type, id - param::srcHarmonics);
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

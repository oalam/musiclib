#include "host/Schema.h"

#include "engine/Icons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace misstables::host
{
    namespace
    {
        constexpr float silent = 1.0e-4f; // en dessous : case ou sortie tenue pour nulle

        constexpr std::string_view names[Schema::blockCount] {
            "OP 1", "OP 2", "OP 3", "OP 4", "SRC", "MATRIX", "MIXER", "FILTER 1", "FILTER 2", "RESO", "AMP",
            "ENV 1", "ENV 2", "ENV 3", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "STEPS", "MOD", "FX", "BUS"};

        // Nom en clair de la valeur d'un reglage a choix ; vide pour un reglage continu.
        std::string choice(const Patch& patch, int id)
        {
            const ParamInfo& info = icon::infoOf(id);
            const auto rank = static_cast<std::size_t>(std::max(0.0f, std::round(icon::valueOf(patch, id))));
            return rank < info.values.size() ? info.values[rank] : std::string();
        }

        Schema::Block sourceBlock(int source)
        {
            if (source >= source::env1 && source <= source::env3)
                return static_cast<Schema::Block>(Schema::env1 + (source - source::env1));
            if (source >= source::lfo1 && source <= source::lfo4)
                return static_cast<Schema::Block>(Schema::lfo1 + (source - source::lfo1));
            return Schema::none; // velocite, molettes, macros : pas de bloc
        }

        // Bloc du module d'une destination : les noms de destGroups() sont ceux des pages.
        Schema::Block destBlock(int dest)
        {
            const int group = destGroupOf(dest);
            if (group < 0)
                return Schema::none;
            const std::string& name = destGroups()[static_cast<std::size_t>(group)].name;
            return name == "ROUTE" ? Schema::mod : blockOf({}, name);
        }

        // Rangement des operateurs : distance au porteur le plus proche, en cases de la matrice.
        void place(const MatrixState& state, std::array<Schema::Place, numOps>& places)
        {
            std::array<int, numOps> rank;
            rank.fill(-1);
            bool any = false;
            for (int op = 0; op < numOps; ++op)
                if (state.out[static_cast<std::size_t>(op)] > silent)
                {
                    rank[static_cast<std::size_t>(op)] = 0;
                    any = true;
                }
            if (!any)
                rank.fill(0); // aucun porteur : rien ne sort, les quatre restent en colonne
            for (int pass = 1; pass < numOps; ++pass)
                for (int from = 0; from < numOps; ++from)
                {
                    if (rank[static_cast<std::size_t>(from)] >= 0)
                        continue;
                    for (int to = 0; to < numOps; ++to)
                        if (to != from && rank[static_cast<std::size_t>(to)] == pass - 1
                            && state.depth[static_cast<std::size_t>(cellIndex(from, to))] > silent)
                            rank[static_cast<std::size_t>(from)] = pass;
                }
            for (int op = 0; op < numOps; ++op)
            {
                auto& p = places[static_cast<std::size_t>(op)];
                p.carrier = any && rank[static_cast<std::size_t>(op)] == 0;
                // Ni porteur ni modulateur d'un porteur : range a gauche des porteurs.
                p.rank = rank[static_cast<std::size_t>(op)] < 0 ? 1 : rank[static_cast<std::size_t>(op)];
            }
            for (int op = 0; op < numOps; ++op)
            {
                auto& p = places[static_cast<std::size_t>(op)];
                p.row = 0;
                p.rows = 0;
                for (int other = 0; other < numOps; ++other)
                    if (places[static_cast<std::size_t>(other)].rank == p.rank)
                    {
                        if (other < op)
                            ++p.row;
                        ++p.rows;
                    }
            }
        }
    }

    std::string_view blockName(Schema::Block block)
    {
        return block >= 0 && block < Schema::blockCount ? names[block] : std::string_view();
    }

    Schema::Block blockOf(std::string_view module, std::string_view page)
    {
        const auto starts = [page](std::string_view prefix) { return page.substr(0, prefix.size()) == prefix; };
        const auto numbered = [page](Schema::Block first, std::size_t at, int count)
        {
            const int n = at < page.size() ? page[at] - '1' : -1;
            return n >= 0 && n < count ? static_cast<Schema::Block>(first + n) : Schema::none;
        };
        if (module == "SRC")
            return Schema::src;
        if (module == "STEPS")
            return Schema::steps;
        if (starts("OP"))
            return numbered(Schema::op1, 2, numOps);
        if (starts("FILTER"))
            return numbered(Schema::filter1, 6, numFilters);
        if (starts("ENV"))
            return numbered(Schema::env1, 3, numEnvs);
        if (starts("LFO"))
            return numbered(Schema::lfo1, 3, numLfos);
        if (starts("SRC"))
            return Schema::src;
        if (starts("MATRIX"))
            return Schema::matrix;
        if (starts("MIXER"))
            return Schema::mixer;
        if (starts("RESO"))
            return Schema::reso;
        if (starts("AMP"))
            return Schema::amp;
        if (starts("STEPS"))
            return Schema::steps;
        if (starts("MOD"))
            return Schema::mod;
        if (starts("FX"))
            return Schema::fx;
        if (starts("BUS"))
            return Schema::bus;
        return Schema::none;
    }

    Schema describe(const Patch& patch, std::string_view module, std::string_view page)
    {
        Schema schema;
        schema.focus = blockOf(module, page);
        schema.parallel = std::round(icon::valueOf(patch, param::filterRouting)) == 1.0f;

        // Matrice : les fleches et les sorties sont celles qu'on entend ; les
        // places, celles de l'emplacement le plus proche.
        const float position = icon::valueOf(patch, param::matrixPosition);
        const MatrixState heard = patch.matrices.at(position);
        place(patch.matrices.at(std::round(position)), schema.places);
        schema.out = heard.out;
        for (int from = 0; from < numOps; ++from)
            for (int to = 0; to < numOps; ++to)
            {
                const auto cell = static_cast<std::size_t>(cellIndex(from, to));
                if (heard.depth[cell] > silent)
                    schema.cells.push_back({from, to, heard.type[cell], heard.depth[cell]});
            }
        // La position compte les emplacements pris (MatrixList::at) : le plus proche est le n-ieme pris.
        int taken = 0;
        for (std::size_t s = 0; s < numSlots; ++s)
        {
            schema.slots[s] = patch.matrices.slots[s].used;
            taken += schema.slots[s] ? 1 : 0;
        }
        int nth = std::clamp(static_cast<int>(std::round(position)), 1, std::max(1, taken));
        for (std::size_t s = 0; s < numSlots && schema.slot < 0; ++s)
            if (schema.slots[s] && --nth == 0)
                schema.slot = static_cast<int>(s);
        char text[16];
        std::snprintf(text, sizeof text, "pos %.1f", static_cast<double>(position));
        schema.nodes[Schema::matrix].note = text;

        // Operateur eteint : il ne sort pas et ne module personne.
        for (int op = 0; op < numOps; ++op)
        {
            bool heardSomewhere = heard.out[static_cast<std::size_t>(op)] > silent;
            for (int to = 0; to < numOps && !heardSomewhere; ++to)
                heardSomewhere = to != op && heard.depth[static_cast<std::size_t>(cellIndex(op, to))] > silent;
            schema.nodes[static_cast<std::size_t>(Schema::op1 + op)].off = !heardSomewhere;
        }

        // Source et resonateur : eteints sans modele, sinon le nom du modele.
        for (const auto& [block, id] : {std::pair{Schema::src, param::srcModel}, std::pair{Schema::reso, param::resoType}})
        {
            const std::string name = choice(patch, id);
            schema.nodes[static_cast<std::size_t>(block)].off = name.empty() || name == "OFF";
            if (!schema.nodes[static_cast<std::size_t>(block)].off)
                schema.nodes[static_cast<std::size_t>(block)].note = name;
        }

        // Modulation : une enveloppe ou un LFO sans route est eteint ; MOD sans
        // route aussi ; STEPS sans liste de pas.
        for (int b = Schema::env1; b <= Schema::lfo4; ++b)
            schema.nodes[static_cast<std::size_t>(b)].off = true;
        bool anyRoute = false;
        for (const Route& route : patch.routes)
        {
            if (route.source == source::none || route.dest < 0 || route.dest >= param::count)
                continue;
            anyRoute = true;
            const Schema::Block from = sourceBlock(route.source);
            if (from == Schema::none)
                continue;
            schema.nodes[static_cast<std::size_t>(from)].off = false;
            schema.nodes[static_cast<std::size_t>(from)].modulates = true;
            const Schema::Block to = destBlock(route.dest);
            if (to == Schema::none || schema.focus == Schema::none || (from != schema.focus && to != schema.focus))
                continue;
            const auto same = [from, to](const Schema::Wire& w) { return w.from == from && w.to == to; };
            if (std::none_of(schema.wires.begin(), schema.wires.end(), same))
                schema.wires.push_back({from, to});
        }
        schema.nodes[Schema::mod].off = !anyRoute;
        schema.nodes[Schema::steps].off = std::all_of(patch.steps.begin(), patch.steps.end(), [](const StepList& s) { return s.count == 0; });
        return schema;
    }
}

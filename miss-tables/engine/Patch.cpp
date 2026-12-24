#include "engine/Patch.h"

#include "engine/TableBank.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>

namespace misstables
{
    namespace
    {
        using nlohmann::json;

        CellType cellType(const std::string& name)
        {
            if (name == "phase")
                return CellType::phase;
            if (name == "sync")
                return CellType::sync;
            if (name == "ring")
                return CellType::ring;
            throw PatchError("type de case inconnu : " + name);
        }

        int operatorNumber(const json& cell, const char* key)
        {
            const int n = cell.at(key).get<int>();
            if (n < 1 || n > numOps)
                throw PatchError(std::string("operateur hors de 1 a 4 dans « ") + key + " »");
            return n - 1;
        }

        MatrixState parseMatrix(const json& m)
        {
            MatrixState s;
            if (m.contains("preset"))
            {
                const auto name = m.at("preset").get<std::string>();
                if (!matrixPreset(name, s))
                    throw PatchError("prereglage de matrice inconnu : " + name);
            }
            if (m.contains("cells"))
                for (const auto& cell : m.at("cells"))
                {
                    const auto c = static_cast<std::size_t>(cellIndex(operatorNumber(cell, "from"), operatorNumber(cell, "to")));
                    const float depth = cell.at("depth").get<float>();
                    if (depth < 0.0f || depth > 1.0f)
                        throw PatchError("profondeur de case hors de 0 a 1");
                    s.depth[c] = depth;
                    s.type[c] = cellType(cell.value("type", std::string("phase")));
                }
            if (m.contains("out"))
            {
                const auto& out = m.at("out");
                if (!out.is_array() || out.size() != numOps)
                    throw PatchError("« out » attend 4 niveaux");
                for (std::size_t o = 0; o < numOps; ++o)
                {
                    s.out[o] = out[o].get<float>();
                    if (s.out[o] < 0.0f || s.out[o] > 1.0f)
                        throw PatchError("niveau de sortie hors de 0 a 1");
                }
            }
            return s;
        }

        void parseParams(const json& params, Patch& patch, const std::filesystem::path& tableFolder)
        {
            for (const auto& [name, value] : params.items())
            {
                const int id = findParam(name);
                if (id < 0)
                    throw PatchError("parametre inconnu : " + name);
                const auto& info = paramTable()[static_cast<std::size_t>(id)];
                float v = 0.0f;
                const bool isTable = id < numOps * param::perOp && id % param::perOp == op::table;
                if (isTable && value.is_string()) // table d'usine ou de fichier, par son nom
                {
                    try
                    {
                        v = static_cast<float>(tableBank().resolve(value.get<std::string>(), tableFolder));
                    }
                    catch (const TableError& e)
                    {
                        throw PatchError(name + " : " + e.what());
                    }
                }
                else if (value.is_string()) // parametre a choix : la valeur se cite par son nom
                {
                    const auto text = value.get<std::string>();
                    const auto it = std::find(info.values.begin(), info.values.end(), text);
                    if (it == info.values.end())
                        throw PatchError("valeur inconnue pour " + name + " : " + text);
                    v = static_cast<float>(it - info.values.begin());
                }
                else
                    v = value.get<float>();
                if (v < info.min || v > info.max)
                    throw PatchError("valeur hors plage pour " + name);
                patch.params[static_cast<std::size_t>(id)] = v;
            }
        }
    }

    namespace
    {
        void parseRoutes(const nlohmann::json& list, Patch& patch)
        {
            if (!list.is_array() || list.size() > numRoutes)
                throw PatchError("« routes » attend au plus 32 routes");
            for (std::size_t i = 0; i < list.size(); ++i)
            {
                if (list[i].is_null()) // route libre
                    continue;
                const auto sourceText = list[i].at("source").get<std::string>();
                const auto destText = list[i].at("dest").get<std::string>();
                const int src = findSource(sourceText);
                if (src == source::none)
                    throw PatchError("source de modulation inconnue : " + sourceText);
                const int dest = findParam(destText);
                if (dest < 0)
                    throw PatchError("destination de modulation inconnue : " + destText);
                if (!paramTable()[static_cast<std::size_t>(dest)].continuous)
                    throw PatchError("destination non continue : " + destText);
                const float depth = list[i].at("depth").get<float>();
                if (depth < -1.0f || depth > 1.0f)
                    throw PatchError("profondeur de route hors de -1 a 1");
                patch.routes[i] = {src, dest};
                patch.params[static_cast<std::size_t>(param::ofRoute(static_cast<int>(i)))] = depth;
            }
        }
    }

    namespace
    {
        // "wavelists": { "op1": [ { "table": "saw" }, null, { "table": "harmo", "cycle": 32 } ] }
        void parseWavelists(const nlohmann::json& lists, Patch& patch, const std::filesystem::path& tableFolder)
        {
            if (!lists.is_object())
                throw PatchError("« wavelists » attend une liste par operateur (op1 a op4)");
            for (const auto& [key, list] : lists.items())
            {
                int o = -1;
                for (int i = 0; i < numOps; ++i)
                    if (key == "op" + std::to_string(i + 1))
                        o = i;
                if (o < 0)
                    throw PatchError("liste de formes : operateur inconnu : " + key);
                if (!list.is_array() || list.size() > maxWaveSlots)
                    throw PatchError("liste de formes de " + key + " : au plus 8 emplacements");
                std::vector<std::complex<float>> spectrum;
                int frames = 0;
                for (const auto& slot : list)
                {
                    if (slot.is_null()) // emplacement vide, saute
                        continue;
                    const auto name = slot.at("table").get<std::string>();
                    const int cycle = slot.value("cycle", 1);
                    try
                    {
                        const Wavetable& table = tableBank().at(tableBank().resolve(name, tableFolder));
                        if (cycle < 1 || cycle > table.frames())
                            throw PatchError("liste de formes de " + key + " : la table " + name + " a "
                                             + std::to_string(table.frames()) + " cycle(s), pas de cycle " + std::to_string(cycle));
                        const auto* from = table.spectrum().data() + static_cast<std::size_t>((cycle - 1) * Wavetable::bins);
                        spectrum.insert(spectrum.end(), from, from + Wavetable::bins);
                        ++frames;
                    }
                    catch (const TableError& e)
                    {
                        throw PatchError("liste de formes de " + key + " : " + e.what());
                    }
                }
                patch.wavelists[static_cast<std::size_t>(o)] =
                    frames == 0 ? nullptr : std::make_shared<const Wavetable>(Wavetable::fromSpectrum(std::move(spectrum), frames));
            }
        }
    }

    namespace
    {
        // "bus": { "delay.time": "1/8", "delay.feedback": 0.6, "reverb.time": 5 }
        // Les reglages absents prennent leur valeur par defaut.
        BusParams parseBus(const nlohmann::json& object)
        {
            if (!object.is_object())
                throw PatchError("« bus » attend un objet de reglages");
            BusParams params = defaultBus();
            for (const auto& [name, value] : object.items())
            {
                const int id = findBusParam(name);
                if (id < 0)
                    throw PatchError("reglage du bus inconnu : " + name);
                const auto& info = busTable()[static_cast<std::size_t>(id)];
                float v = 0.0f;
                if (value.is_string()) // reglage a crans : la valeur se cite par son nom
                {
                    const auto text = value.get<std::string>();
                    const auto it = std::find(info.values.begin(), info.values.end(), text);
                    if (it == info.values.end())
                        throw PatchError("valeur inconnue pour bus." + name + " : " + text);
                    v = static_cast<float>(it - info.values.begin());
                }
                else
                    v = value.get<float>();
                if (v < info.min || v > info.max)
                    throw PatchError("valeur hors plage pour bus." + name);
                params[static_cast<std::size_t>(id)] = v;
            }
            return params;
        }
    }

    Patch defaultPatch()
    {
        Patch p;
        p.name = "init";
        const auto& table = paramTable();
        for (std::size_t i = 0; i < table.size(); ++i)
            p.params[i] = table[i].def;
        p.matrices.slots[0].used = true;
        matrixPreset("PARA", p.matrices.slots[0].state);
        return p;
    }

    Patch parsePatch(std::string_view text, const std::filesystem::path& tableFolder)
    {
        try
        {
            const json root = json::parse(text);
            Patch patch = defaultPatch();
            patch.name = root.value("name", std::string("sans nom"));
            if (root.contains("params"))
                parseParams(root.at("params"), patch, tableFolder);
            if (root.contains("wavelists"))
                parseWavelists(root.at("wavelists"), patch, tableFolder);
            if (root.contains("routes"))
                parseRoutes(root.at("routes"), patch);
            if (root.contains("bus"))
                patch.bus = parseBus(root.at("bus"));
            if (root.contains("matrices"))
            {
                const auto& list = root.at("matrices");
                if (!list.is_array() || list.size() > numSlots)
                    throw PatchError("« matrices » attend au plus 8 emplacements");
                patch.matrices = {};
                for (std::size_t i = 0; i < list.size(); ++i)
                    if (!list[i].is_null()) // null : emplacement vide, saute
                    {
                        patch.matrices.slots[i].used = true;
                        patch.matrices.slots[i].state = parseMatrix(list[i]);
                    }
            }
            return patch;
        }
        catch (const json::exception& e)
        {
            throw PatchError(std::string("patch illisible : ") + e.what());
        }
    }

    Patch loadPatchFile(const std::filesystem::path& path)
    {
        std::ifstream file(path);
        if (!file)
            throw PatchError("fichier de patch introuvable : " + path.string());
        std::ostringstream text;
        text << file.rdbuf();
        return parsePatch(text.str(), std::filesystem::absolute(path).parent_path().parent_path() / "tables");
    }
}

#include "engine/Patch.h"

#include "engine/Wavetable.h"

#include <nlohmann/json.hpp>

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

        void parseParams(const json& params, Patch& patch)
        {
            for (const auto& [name, value] : params.items())
            {
                const int id = findParam(name);
                if (id < 0)
                    throw PatchError("parametre inconnu : " + name);
                const auto& info = paramTable()[static_cast<std::size_t>(id)];
                float v = 0.0f;
                if (value.is_string()) // une table ou un mode de phase se cite par son nom
                {
                    const auto text = value.get<std::string>();
                    const bool isTable = name.ends_with(".table");
                    const bool isPhase = name.ends_with(".phase");
                    const int table = isTable ? findFactoryTable(text) : -1;
                    if (isTable && table >= 0)
                        v = static_cast<float>(table);
                    else if (isPhase && text == "RESET")
                        v = phaseReset;
                    else if (isPhase && text == "FREE")
                        v = phaseFree;
                    else
                        throw PatchError("valeur inconnue pour " + name + " : " + text);
                }
                else
                    v = value.get<float>();
                if (v < info.min || v > info.max)
                    throw PatchError("valeur hors plage pour " + name);
                patch.params[static_cast<std::size_t>(id)] = v;
            }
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

    Patch parsePatch(std::string_view text)
    {
        try
        {
            const json root = json::parse(text);
            Patch patch = defaultPatch();
            patch.name = root.value("name", std::string("sans nom"));
            if (root.contains("params"))
                parseParams(root.at("params"), patch);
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
        return parsePatch(text.str());
    }
}

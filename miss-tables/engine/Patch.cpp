#include "engine/Patch.h"

#include "engine/Effects.h"
#include "engine/Source.h"
#include "engine/TableBank.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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

        constexpr std::string_view sourcePrefix = "source.";

        // Rang du parametre que nomme name, -1 s'il n'existe pas. Une case de
        // la source se cite aussi par les noms que srccase::find accepte pour
        // le modele en service (slice 13.A).
        int resolveParam(std::string_view name, const BlockInfo* model)
        {
            const int id = findParam(name);
            if (id >= 0 || name.substr(0, sourcePrefix.size()) != sourcePrefix)
                return id;
            const int c = srccase::find(model, name.substr(sourcePrefix.size()));
            return c < 0 ? -1 : param::ofSourceCase(c);
        }

        const BlockInfo* sourceModelOf(const Patch& patch)
        {
            return sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)]));
        }

        void parseParam(const std::string& name, const json& value, int id, Patch& patch, const std::filesystem::path& tableFolder);

        // Anciens patchs (ARBITRAGES.md, slice 26.A) : jusqu'a la v0.78, un
        // second (COMB2, DIST2...) se posait dans une case. Il est converti
        // ici vers son reglage hors case, par la loi que le moteur appliquait
        // a la valeur de la case, et la case est liberee. Seule la premiere
        // case d'un second compte, comme avant ; un reglage deja ecrit sous
        // son nouveau nom l'emporte. Une route qui visait la case suit le
        // reglage s'il est continu, sinon elle est retiree.
        struct LegacySecond
        {
            std::string_view type; // ancienne valeur de fxN.type
            std::string_view name; // reglage qui la remplace
            int steps;             // nombre de crans ; 0 : la vitesse du chorus, en Hz
            const char* const* names; // noms des crans, nul : le rang s'ecrit en nombre
        };

        const std::array<LegacySecond, 7>& legacySeconds()
        {
            static const std::array<LegacySecond, 7> list{{
                {"COMB2", "fx.comb.note", fx::comb::notes, nullptr},
                {"CHOR2", "fx.chor.rate", 0, nullptr},
                {"NOISE2", "fx.noise.type", fx::noise::types, fx::noise::names.data()},
                {"DIST2", "fx.dist.type", fx::dist::types, fx::dist::names.data()},
                {"GATE2", "fx.gate.div", fx::gate::divisions, fx::gate::names.data()},
                {"FLNG2", "fx.flng.rate", fx::flanger::rates, fx::flanger::names.data()},
                {"LFO2", "fx.lfo.rate", fx::lfo::rates, fx::lfo::names.data()},
            }};
            return list;
        }

        // Le nombre decimal le plus court qui redonne v a la lecture.
        double shortest(float v)
        {
            char text[32];
            for (int digits = 1; digits <= 9; ++digits)
            {
                std::snprintf(text, sizeof text, "%.*g", digits, static_cast<double>(v));
                if (std::strtof(text, nullptr) == v)
                    break;
            }
            return std::strtod(text, nullptr);
        }

        template <typename Json>
        void convertLegacyEffects(Json& params, Json* routes)
        {
            if (!params.is_object())
                return;
            std::array<bool, 7> seen{};
            for (int c = 1; c <= efx::cases; ++c)
            {
                const std::string typeKey = "fx" + std::to_string(c) + ".type";
                const std::string valueKey = "fx" + std::to_string(c) + ".value";
                const auto type = params.find(typeKey);
                if (type == params.end() || !type->is_string())
                    continue;
                const auto& list = legacySeconds();
                const auto second = std::find_if(list.begin(), list.end(), [&](const LegacySecond& s) { return s.type == type->template get<std::string>(); });
                if (second == list.end())
                    continue;
                const auto value = params.find(valueKey);
                const float v = std::clamp(value != params.end() && value->is_number() ? value->template get<float>() : 0.0f, 0.0f, 1.0f);
                bool& done = seen[static_cast<std::size_t>(second - list.begin())];
                const std::string name(second->name);
                if (!done && !params.contains(name))
                {
                    if (second->steps == 0)
                        params[name] = shortest(std::clamp(static_cast<float>(fx::chorus::hz(static_cast<double>(v))), static_cast<float>(fx::chorus::slowHz),
                                                           static_cast<float>(fx::chorus::fastHz)));
                    else
                    {
                        const int step = std::clamp(static_cast<int>(v * static_cast<float>(second->steps)), 0, second->steps - 1);
                        if (second->names != nullptr)
                            params[name] = second->names[step];
                        else
                            params[name] = step;
                    }
                }
                done = true;
                params.erase(typeKey);
                params.erase(valueKey);
                if (routes == nullptr || !routes->is_array())
                    continue;
                const bool continuous = paramTable()[static_cast<std::size_t>(findParam(name))].continuous;
                for (auto route = routes->begin(); route != routes->end();)
                {
                    if (route->is_object() && route->value("dest", std::string()) == valueKey)
                    {
                        if (!continuous)
                        {
                            route = routes->erase(route);
                            continue;
                        }
                        (*route)["dest"] = name;
                    }
                    ++route;
                }
            }
        }

        // Ancien patch (avant la slice 26.G) : la vitesse du chorus etait un
        // reglage de la partie, fx.chor.rate. Le chorus est desormais commun :
        // la valeur va a chorus.speed de l'objet "bus" (cree s'il manque ; un
        // chorus.speed deja ecrit l'emporte), une route qui la visait est
        // retiree. Apres convertLegacyEffects, qui ecrit fx.chor.rate pour un
        // ancien CHOR2.
        template <typename Json>
        void convertLegacyChorus(Json& root)
        {
            if (!root.is_object() || !root.contains("params") || !root["params"].is_object())
                return;
            const std::string legacy(bus::legacyChorusRate);
            if (root.contains("routes") && root["routes"].is_array())
            {
                auto& routes = root["routes"];
                for (auto route = routes.begin(); route != routes.end();)
                {
                    if (route->is_object() && route->value("dest", std::string()) == legacy)
                        route = routes.erase(route);
                    else
                        ++route;
                }
            }
            auto& params = root["params"];
            if (!params.contains(legacy))
                return;
            const auto value = params[legacy];
            params.erase(legacy);
            if (!value.is_number())
                throw PatchError("valeur inconnue pour fx.chor.rate");
            const std::string speed(bus::chorusSpeedName);
            const auto& info = busTable()[bus::chorusSpeed];
            const float hz = value.template get<float>();
            if (hz < info.min || hz > info.max)
                throw PatchError("valeur hors plage pour fx.chor.rate");
            if (hz == info.def || (root.contains("bus") && root["bus"].is_object() && root["bus"].contains(speed)))
                return;
            root["bus"][speed] = value;
        }

        // Chaine d'effets par defaut (ARBITRAGES.md, slice 30) : une case que
        // le patch ne cite pas, ou qu'un ancien patch cite a OFF, porte
        // l'effet de la chaine, a 0 : hors circuit, le son du patch ne change
        // pas. Une valeur ecrite sans type n'avait pas d'effet : elle est
        // remise a 0.
        void applyChain(Patch& patch, std::array<bool, efx::cases> cited)
        {
            std::array<int, efx::cases> types{};
            for (int c = 0; c < efx::cases; ++c)
            {
                const auto k = static_cast<std::size_t>(c);
                types[k] = static_cast<int>(patch.params[static_cast<std::size_t>(param::ofFx(c, efx::type))]);
                cited[k] = cited[k] && types[k] != efx::off;
            }
            efx::fillChain(types, cited);
            for (int c = 0; c < efx::cases; ++c)
            {
                const auto k = static_cast<std::size_t>(c);
                if (cited[k])
                    continue;
                patch.params[static_cast<std::size_t>(param::ofFx(c, efx::type))] = static_cast<float>(types[k]);
                patch.params[static_cast<std::size_t>(param::ofFx(c, efx::value))] = 0.0f;
            }
        }

        void parseParams(const json& params, Patch& patch, const std::filesystem::path& tableFolder)
        {
            // source.model d'abord, quel que soit l'ordre des cles : il nomme
            // les cases de la source et leur donne leurs valeurs par defaut.
            if (const auto model = params.find("source.model"); model != params.end())
                parseParam("source.model", *model, param::srcModel, patch, tableFolder);
            const BlockInfo* source = sourceModelOf(patch);
            if (source != nullptr && source->machine())
                for (int c = 0; c < numSourceCases; ++c)
                    patch.params[static_cast<std::size_t>(param::ofSourceCase(c))] = srccase::def(source, c);
            std::array<bool, numSourceCases> written{};
            std::array<bool, efx::cases> cited{};
            for (const auto& [name, value] : params.items())
            {
                const int id = resolveParam(name, source);
                if (id < 0)
                    throw PatchError("parametre inconnu : " + name);
                for (int c = 0; c < efx::cases; ++c)
                    cited[static_cast<std::size_t>(c)] = cited[static_cast<std::size_t>(c)] || id == param::ofFx(c, efx::type);
                if (param::isSourceCase(id))
                {
                    bool& seen = written[static_cast<std::size_t>(id - param::srcCaseFirst)];
                    if (seen)
                        throw PatchError("case de la source ecrite deux fois : " + name);
                    seen = true;
                }
                parseParam(name, value, id, patch, tableFolder);
            }
            applyChain(patch, cited);
        }

        void parseParam(const std::string& name, const json& value, int id, Patch& patch, const std::filesystem::path& tableFolder)
        {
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
                const int dest = resolveParam(destText, sourceModelOf(patch)); // une case de la source par son nom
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
        // "steps": { "lfo1": [0, 7, 12, 3], "lfo3": [0, -12] } : demi-tons, -24 a 24
        void parseSteps(const nlohmann::json& lists, Patch& patch)
        {
            if (!lists.is_object())
                throw PatchError("« steps » attend une liste par LFO (lfo1 a lfo4)");
            for (const auto& [key, list] : lists.items())
            {
                int l = -1;
                for (int i = 0; i < numLfos; ++i)
                    if (key == "lfo" + std::to_string(i + 1))
                        l = i;
                if (l < 0)
                    throw PatchError("« steps » : LFO inconnu « " + key + " »");
                if (!list.is_array() || list.empty() || list.size() > static_cast<std::size_t>(lfo::maxSteps))
                    throw PatchError("« steps » : « " + key + " » attend 1 a 64 pas");
                StepList& steps = patch.steps[static_cast<std::size_t>(l)];
                steps = {};
                for (const auto& step : list)
                {
                    if (!step.is_number())
                        throw PatchError("« steps » : un pas de « " + key + " » n'est pas un nombre");
                    const float semitones = step.get<float>();
                    if (semitones < -lfo::stepSpan || semitones > lfo::stepSpan)
                        throw PatchError("« steps » : un pas de « " + key + " » sort de -24 a 24 demi-tons");
                    steps.values[static_cast<std::size_t>(steps.count++)] = semitones / lfo::stepSpan;
                }
            }
        }

        // "cc": { "20": "filter1.cutoff", "21": "bus.delay.feedback", "22": "level" }
        CcTable parseCc(const nlohmann::json& object)
        {
            if (!object.is_object())
                throw PatchError("« cc » attend un objet : numero de CC vers nom de reglage");
            if (object.size() > static_cast<std::size_t>(ccmap::entries))
                throw PatchError("« cc » attend au plus 16 entrees");
            CcTable table{};
            std::size_t used = 0;
            for (const auto& [key, value] : object.items())
            {
                int number = -1;
                if (!key.empty() && key.size() <= 3 && key.find_first_not_of("0123456789") == std::string::npos)
                    number = std::stoi(key);
                if (!ccmap::allowed(number))
                    throw PatchError("« cc » : numero hors de 20 a 31 et de 102 a 119 : " + key);
                const int target = value.is_string() ? findCcTarget(value.get<std::string>()) : -1;
                if (target < 0)
                    throw PatchError("« cc » : reglage inconnu pour le CC " + key);
                for (std::size_t i = 0; i < used; ++i)
                    if (table[i].target == target || table[i].number == number)
                        throw PatchError("« cc » : reglage ou numero cite deux fois : CC " + key);
                table[used++] = {number, target};
            }
            return table;
        }

        // "bus": { "delay.time": "1/8", "delay.feedback": 0.6, "reverb.time": 5 }
        // Les reglages absents prennent leur valeur par defaut.
        BusParams parseBus(const nlohmann::json& object)
        {
            if (!object.is_object())
                throw PatchError("« bus » attend un objet de reglages");
            BusParams params = defaultBus();
            // Ancien patch (avant la slice 26.F) : un seul coupe-bas, pour
            // l'entree du delay et celle de la reverbe. Il pose les deux
            // passe-haut ; celui que le patch cite lui-meme l'emporte.
            if (const auto cut = object.find(std::string(bus::legacyLowCut)); cut != object.end())
            {
                if (!cut->is_number())
                    throw PatchError("valeur inconnue pour bus.lowcut");
                const float v = cut->get<float>();
                if (v < 0.0f || v > 1000.0f)
                    throw PatchError("valeur hors plage pour bus.lowcut");
                params[bus::delayHpf] = v;
                params[bus::reverbHpf] = v;
            }
            for (const auto& [name, value] : object.items())
            {
                if (name == bus::legacyLowCut)
                    continue;
                const int id = findBusParam(name);
                if (id < 0)
                    throw PatchError("reglage du bus inconnu : " + name);
                const auto& info = busTable()[static_cast<std::size_t>(id)];
                float v = 0.0f;
                if (value.is_string() && id == bus::delayTime) // ancien patch : le temps par son nom (slice 26.E)
                {
                    const auto text = value.get<std::string>();
                    const auto it = std::find(bus::legacyTimeNames.begin(), bus::legacyTimeNames.end(), text);
                    if (it == bus::legacyTimeNames.end())
                        throw PatchError("valeur inconnue pour bus." + name + " : " + text);
                    v = static_cast<float>(bus::legacyTimeSteps[static_cast<std::size_t>(it - bus::legacyTimeNames.begin())]);
                }
                else if (value.is_string()) // reglage a crans : la valeur se cite par son nom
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
            json root = json::parse(text);
            if (root.is_object() && root.contains("params"))
                convertLegacyEffects(root["params"], root.contains("routes") ? &root["routes"] : nullptr);
            convertLegacyChorus(root);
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
            if (root.contains("steps"))
                parseSteps(root.at("steps"), patch);
            if (root.contains("cc"))
                patch.cc = parseCc(root.at("cc"));
            if (root.contains("level"))
            {
                const auto& level = root.at("level");
                if (!level.is_number() || level.get<float>() < patchlevel::minDb || level.get<float>() > patchlevel::maxDb)
                    throw PatchError("« level » attend un niveau en dB, de -24 a 12");
                patch.levelDb = level.get<float>();
            }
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


    CcTable defaultCcTable()
    {
        CcTable table{};
        table[0] = {20, param::ofFilter(0, flt::cutoff)};
        table[1] = {21, param::ofFilter(0, flt::res)};
        table[2] = {22, ccmap::level};
        return table;
    }

    std::string ccTargetName(int target)
    {
        if (target >= 0 && target < param::count)
            return paramTable()[static_cast<std::size_t>(target)].name;
        if (ccmap::isBus(target))
            return "bus." + busTable()[static_cast<std::size_t>(target - ccmap::busFirst)].name;
        return target == ccmap::level ? "level" : std::string();
    }

    int findCcTarget(std::string_view name)
    {
        if (name == "level")
            return ccmap::level;
        if (name.substr(0, 4) == "bus.")
        {
            const int id = findBusParam(name.substr(4));
            return id < 0 ? -1 : ccmap::busFirst + id;
        }
        return findParam(name);
    }

    CcTable ccTableOf(const Patch& patch)
    {
        return patch.cc ? *patch.cc : defaultCcTable();
    }

    int ccTargetOf(const Patch& patch, int number)
    {
        if (!ccmap::allowed(number))
            return -1;
        if (!patch.cc) // table par defaut, sans copie
            return number == 20 ? param::ofFilter(0, flt::cutoff) : number == 21 ? param::ofFilter(0, flt::res) : number == 22 ? ccmap::level : -1;
        for (const auto& entry : *patch.cc)
            if (entry.number == number)
                return entry.target;
        return -1;
    }

    int assignCc(Patch& patch, int target)
    {
        if (target < 0 || target >= ccmap::targetCount)
            return -1;
        CcTable table = ccTableOf(patch);
        for (const auto& entry : table)
            if (entry.number >= 0 && entry.target == target)
                return entry.number;
        for (auto& entry : table)
        {
            if (entry.number >= 0)
                continue;
            for (int number = 0; number < 128; ++number)
            {
                bool taken = !ccmap::allowed(number);
                for (const auto& other : table)
                    taken = taken || other.number == number;
                if (taken)
                    continue;
                entry = {number, target};
                patch.cc = table;
                return number;
            }
        }
        return -1;
    }

    int releaseCc(Patch& patch, int target)
    {
        CcTable table = ccTableOf(patch);
        for (auto& entry : table)
            if (entry.number >= 0 && entry.target == target)
            {
                const int number = entry.number;
                entry = {};
                patch.cc = table;
                return number;
            }
        return -1;
    }

    void setStep(Patch& patch, int id, float value)
    {
        if (id < 0 || id >= lfo::stepIds)
            return;
        StepList& steps = patch.steps[static_cast<std::size_t>(lfo::lfoOfStep(id))];
        if (lfo::isLength(id))
            steps.count = std::clamp(static_cast<int>(std::lround(value)), 1, lfo::maxSteps);
        else
            steps.values[static_cast<std::size_t>(lfo::indexOfStep(id))] = std::clamp(value, -lfo::stepSpan, lfo::stepSpan) / lfo::stepSpan;
    }

    void setMatrix(Patch& patch, int slot, int id, float value)
    {
        if (slot < 0 || slot >= numSlots || id < 0 || id >= mtx::ids || !patch.matrices.slots[static_cast<std::size_t>(slot)].used)
            return;
        MatrixState& state = patch.matrices.slots[static_cast<std::size_t>(slot)].state;
        if (id < mtx::outFirst)
            state.depth[static_cast<std::size_t>(id)] = std::clamp(value, 0.0f, 1.0f);
        else if (id < mtx::typeFirst)
            state.out[static_cast<std::size_t>(id - mtx::outFirst)] = std::clamp(value, 0.0f, 1.0f);
        else
            state.type[static_cast<std::size_t>(id - mtx::typeFirst)] = static_cast<CellType>(std::clamp(static_cast<int>(value), 0, static_cast<int>(CellType::ring)));
    }

    float matrixOf(const Patch& patch, int id)
    {
        const int slot = patch.matrices.nearest(patch.params[static_cast<std::size_t>(param::matrixPosition)]);
        if (slot < 0 || id < 0 || id >= mtx::ids)
            return 0.0f;
        const MatrixState& state = patch.matrices.slots[static_cast<std::size_t>(slot)].state;
        if (id < mtx::outFirst)
            return state.depth[static_cast<std::size_t>(id)];
        if (id < mtx::typeFirst)
            return state.out[static_cast<std::size_t>(id - mtx::outFirst)];
        return static_cast<float>(state.type[static_cast<std::size_t>(id - mtx::typeFirst)]);
    }

    void setRoute(Patch& patch, int route, int source, int dest)
    {
        if (route < 0 || route >= numRoutes || source < source::none || source >= source::count)
            return;
        Route& target = patch.routes[static_cast<std::size_t>(route)];
        float& depth = patch.params[static_cast<std::size_t>(param::ofRoute(route))];
        if (source == source::none)
        {
            target = {};
            depth = 0.0f;
            return;
        }
        const bool usable = dest >= 0 && dest < param::count && paramTable()[static_cast<std::size_t>(dest)].continuous;
        if (target.source == source::none)
        {
            depth = 0.0f;
            target.dest = param::ofOp(0, op::level);
        }
        target.source = source;
        if (usable)
            target.dest = dest;
    }

    float stepOf(const Patch& patch, int id)
    {
        if (id < 0 || id >= lfo::stepIds)
            return 0.0f;
        const StepList& steps = patch.steps[static_cast<std::size_t>(lfo::lfoOfStep(id))];
        if (lfo::isLength(id))
            return static_cast<float>(steps.count);
        return std::round(steps.values[static_cast<std::size_t>(lfo::indexOfStep(id))] * lfo::stepSpan * 100.0f) / 100.0f;
    }

    std::string updatePatchJson(std::string_view text, const Patch& edited, const std::filesystem::path& tableFolder)
    {
        const Patch base = parsePatch(text, tableFolder);
        try
        {
            auto root = nlohmann::ordered_json::parse(text);
            // Un ancien second pose dans une case (slice 26.A) est recrit sous
            // son nom de reglage : le fichier sauve n'en porte plus.
            if (root.is_object() && root.contains("params"))
                convertLegacyEffects(root["params"], root.contains("routes") ? &root["routes"] : nullptr);
            convertLegacyChorus(root);
            if (!root.contains("name"))
                root["name"] = edited.name;
            // Cases de la source (slice 13.A) : une seule forme ecrite par
            // case, le nom que lui donne le modele de `edited`. Quand le
            // modele change et qu'une machine est en jeu, les noms et les
            // defauts des cases changent avec lui : elles sont toutes recrites.
            const BlockInfo* sourceBefore = sourceModelOf(base);
            const BlockInfo* sourceNow = sourceModelOf(edited);
            const bool recase = sourceNow != sourceBefore
                                && ((sourceNow != nullptr && sourceNow->machine()) || (sourceBefore != nullptr && sourceBefore->machine()));
            // Retire du texte les cles qui citent la case `id` (toutes les
            // cases si id < 0) sous un autre nom que `keep`.
            const auto dropCase = [&root, sourceBefore](int id, const std::string& keep) {
                if (!root.contains("params"))
                    return;
                auto& params = root["params"];
                for (auto it = params.begin(); it != params.end();)
                {
                    const int cited = resolveParam(it.key(), sourceBefore);
                    const bool hit = id < 0 ? param::isSourceCase(cited) : cited == id;
                    it = hit && it.key() != keep ? params.erase(it) : std::next(it);
                }
            };
            if (recase)
                dropCase(-1, {});
            const auto& table = paramTable();
            // Routes (slice 8.H) : des qu'une source ou une destination
            // differe de ce que le texte donne, la liste est recrite en
            // entier. Une route libre au milieu s'ecrit null, celles de fin
            // sont omises ; sans route, la cle disparait.
            bool rerouted = false;
            for (std::size_t r = 0; r < edited.routes.size(); ++r)
                rerouted = rerouted || edited.routes[r].source != base.routes[r].source
                           || (edited.routes[r].source != source::none && edited.routes[r].dest != base.routes[r].dest);
            if (rerouted)
            {
                auto list = nlohmann::ordered_json::array();
                std::size_t used = 0;
                for (std::size_t r = 0; r < edited.routes.size(); ++r)
                    if (edited.routes[r].source != source::none && edited.routes[r].dest >= 0)
                        used = r + 1;
                for (std::size_t r = 0; r < used; ++r)
                {
                    const Route& route = edited.routes[r];
                    if (route.source == source::none || route.dest < 0)
                    {
                        list.push_back(nullptr);
                        continue;
                    }
                    const std::string dest = param::isSourceCase(route.dest)
                                                 ? std::string(sourcePrefix) + srccase::name(sourceNow, route.dest - param::srcCaseFirst)
                                                 : table[static_cast<std::size_t>(route.dest)].name;
                    auto item = nlohmann::ordered_json::object();
                    item["source"] = std::string(sourceName(route.source));
                    item["dest"] = dest;
                    item["depth"] = shortest(edited.params[static_cast<std::size_t>(param::ofRoute(static_cast<int>(r)))]);
                    list.push_back(std::move(item));
                }
                if (used > 0)
                    root["routes"] = std::move(list);
                else
                    root.erase("routes");
                // Une profondeur ecrite dans "params" ferait double emploi.
                if (root.contains("params"))
                    for (int r = 0; r < numRoutes; ++r)
                        root["params"].erase(table[static_cast<std::size_t>(param::ofRoute(r))].name);
            }
            for (std::size_t i = 0; i < table.size(); ++i)
            {
                const float v = edited.params[i];
                const int id = static_cast<int>(i);
                if (rerouted && id >= param::routeFirst && id < param::routeFirst + numRoutes)
                    continue; // ecrite avec sa route
                if (param::isSourceCase(id))
                {
                    const int c = id - param::srcCaseFirst;
                    if (recase ? v == srccase::def(sourceNow, c) : v == base.params[i])
                        continue;
                    const std::string name = std::string(sourcePrefix) + srccase::name(sourceNow, c);
                    dropCase(id, name);
                    root["params"][name] = shortest(v);
                    continue;
                }
                // Reglage de page d'un effet (slice 26.B) : ecrit au plus
                // court. Revenu a son defaut, sa ligne quitte le fichier.
                if (param::isFxSetting(id) && v == table[i].def)
                {
                    if (root.contains("params"))
                        root["params"].erase(table[i].name);
                    continue;
                }
                if (v == base.params[i])
                    continue;
                if (id >= param::routeFirst && id < param::routeFirst + numRoutes)
                {
                    // La profondeur d'une route vit dans sa route, qui l'emporte a la lecture.
                    const auto r = static_cast<std::size_t>(id - param::routeFirst);
                    if (root.contains("routes") && r < root["routes"].size() && root["routes"][r].is_object())
                    {
                        root["routes"][r]["depth"] = shortest(v);
                        continue;
                    }
                }
                const auto& info = table[i];
                const auto index = static_cast<std::size_t>(v);
                const bool isTable = id < numOps * param::perOp && id % param::perOp == op::table;
                auto& slot = root["params"][info.name];
                if (isTable)
                    slot = std::string(tableBank().name(static_cast<int>(index)));
                else if (!info.continuous && index < info.values.size())
                    slot = info.values[index];
                else
                    slot = shortest(v);
            }
            // Table de CC (slice 29.C) : recrite en entier quand elle differe
            // de ce que le texte donne.
            if (edited.cc != base.cc)
            {
                if (edited.cc)
                {
                    auto object = nlohmann::json::object();
                    for (const auto& entry : *edited.cc)
                        if (entry.number >= 0)
                            object[std::to_string(entry.number)] = ccTargetName(entry.target);
                    root["cc"] = std::move(object);
                }
                else
                    root.erase("cc");
            }
            // Niveau du patch : ecrit quand il differe de ce que le texte donne.
            if (edited.levelDb != base.levelDb)
                root["level"] = shortest(edited.levelDb);
            // Reglages du bus : ceux qui different de ce que le texte donne
            // (ses valeurs, ou celles par defaut s'il n'a pas d'objet "bus").
            if (edited.bus)
            {
                const BusParams reference = base.bus.value_or(defaultBus());
                // Ancien coupe-bas commun (avant la slice 26.F) : sa ligne est
                // retiree, les deux passe-haut qu'il posait sont ecrits.
                const std::string legacyCut(bus::legacyLowCut);
                const bool hadLowCut = root.contains("bus") && root["bus"].contains(legacyCut);
                if (hadLowCut)
                    root["bus"].erase(legacyCut);
                for (std::size_t b = 0; b < reference.size(); ++b)
                {
                    const float v = (*edited.bus)[b];
                    const auto& info = busTable()[b];
                    // Au plus court (slice 26.B) : un reglage au defaut n'est
                    // pas ecrit, sa ligne est retiree. L'objet "bus" reste,
                    // meme vide : c'est lui qui dit que le patch regle le bus.
                    if (v == info.def)
                    {
                        if (root.contains("bus"))
                            root["bus"].erase(info.name);
                        continue;
                    }
                    if (v == reference[b] && !(hadLowCut && (b == bus::delayHpf || b == bus::reverbHpf)))
                        continue;
                    const auto index = static_cast<std::size_t>(std::max(0.0f, v));
                    auto& slot = root["bus"][info.name];
                    if (index < info.values.size())
                        slot = info.values[index];
                    else
                        slot = shortest(v);
                }
            }
            // Listes de pas : celle d'un LFO est recrite quand elle differe de
            // ce que le texte donne, au centieme de demi-ton ; les autres
            // restent telles qu'elles sont ecrites.
            for (int l = 0; l < numLfos; ++l)
            {
                const StepList& now = edited.steps[static_cast<std::size_t>(l)];
                const StepList& before = base.steps[static_cast<std::size_t>(l)];
                bool same = now.count == before.count;
                for (int i = 0; same && i < now.count; ++i)
                    same = stepOf(edited, lfo::stepId(l, i)) == stepOf(base, lfo::stepId(l, i));
                if (same)
                    continue;
                const std::string key = "lfo" + std::to_string(l + 1);
                if (now.count <= 0)
                {
                    root["steps"].erase(key);
                    if (root["steps"].empty())
                        root.erase("steps");
                    continue;
                }
                auto list = nlohmann::ordered_json::array();
                for (int i = 0; i < now.count; ++i)
                {
                    const float semitones = stepOf(edited, lfo::stepId(l, i));
                    if (semitones == std::round(semitones))
                        list.push_back(static_cast<int>(semitones));
                    else
                        list.push_back(std::round(static_cast<double>(semitones) * 100.0) / 100.0);
                }
                root["steps"][key] = std::move(list);
            }
            // Matrices (slice 8.G) : un emplacement dont une case ou une sortie
            // differe de ce que le texte donne est recrit en cases et en
            // sorties, a la place du prereglage qu'il citait. Le type d'une
            // case a zero ne s'entend pas : il n'est ni compare ni ecrit.
            for (std::size_t s = 0; s < edited.matrices.slots.size(); ++s)
            {
                const MatrixSlot& now = edited.matrices.slots[s];
                const MatrixSlot& before = base.matrices.slots[s];
                if (!now.used || !before.used)
                    continue;
                bool same = now.state.out == before.state.out && now.state.depth == before.state.depth;
                for (std::size_t c = 0; same && c < numCells; ++c)
                    same = now.state.depth[c] == 0.0f || now.state.type[c] == before.state.type[c];
                if (same)
                    continue;
                // Patch sans liste : la matrice par defaut (PARA) est l'emplacement A.
                if (!root.contains("matrices"))
                    root["matrices"] = nlohmann::ordered_json::array();
                auto& list = root["matrices"];
                while (list.size() <= s)
                    list.push_back(nullptr);
                constexpr std::array<const char*, 3> typeNames{"phase", "sync", "ring"};
                auto cells = nlohmann::ordered_json::array();
                for (int from = 0; from < numOps; ++from)
                    for (int to = 0; to < numOps; ++to)
                    {
                        const auto c = static_cast<std::size_t>(cellIndex(from, to));
                        if (now.state.depth[c] <= 0.0f)
                            continue;
                        auto cell = nlohmann::ordered_json::object();
                        cell["from"] = from + 1;
                        cell["to"] = to + 1;
                        cell["depth"] = shortest(now.state.depth[c]);
                        if (now.state.type[c] != CellType::phase)
                            cell["type"] = typeNames[static_cast<std::size_t>(now.state.type[c])];
                        cells.push_back(std::move(cell));
                    }
                auto out = nlohmann::ordered_json::array();
                for (const float level : now.state.out)
                    out.push_back(shortest(level));
                auto item = nlohmann::ordered_json::object();
                item["cells"] = std::move(cells);
                item["out"] = std::move(out);
                list[s] = std::move(item);
            }
            // Chaine d'effets par defaut (slice 30) : seules les cases qui
            // s'en ecartent sont ecrites. Une case a 0 sur l'effet de la
            // chaine quitte le fichier ; une case qui joue (valeur non nulle)
            // ecrit toujours son type, pour ne pas dependre de la chaine. Si
            // le texte ne rend pas les 8 cases de `edited` (un effet deplace
            // par la regle des doublons), les 8 types sont ecrits.
            {
                const auto& infos = paramTable();
                const auto typeName = [&infos](int c, float type) {
                    const auto& names = infos[static_cast<std::size_t>(param::ofFx(c, efx::type))].values;
                    const auto index = static_cast<std::size_t>(std::max(0.0f, type));
                    return index < names.size() ? names[index] : std::string("OFF");
                };
                const auto key = [&infos](int c, efx::Param which) { return infos[static_cast<std::size_t>(param::ofFx(c, which))].name; };
                const auto at = [&edited](int c, efx::Param which) { return edited.params[static_cast<std::size_t>(param::ofFx(c, which))]; };
                for (int c = 0; c < efx::cases; ++c)
                {
                    const float type = at(c, efx::type);
                    const float value = at(c, efx::value);
                    if (value != 0.0f)
                        root["params"][key(c, efx::type)] = typeName(c, type);
                    else if (static_cast<int>(type) == efx::chain[static_cast<std::size_t>(c)] && root.contains("params"))
                    {
                        root["params"].erase(key(c, efx::type));
                        root["params"].erase(key(c, efx::value));
                    }
                }
                const Patch back = parsePatch(root.dump(), tableFolder);
                bool same = true;
                for (int c = 0; c < efx::cases; ++c)
                    same = same && back.params[static_cast<std::size_t>(param::ofFx(c, efx::type))] == at(c, efx::type)
                           && back.params[static_cast<std::size_t>(param::ofFx(c, efx::value))] == at(c, efx::value);
                if (!same)
                    for (int c = 0; c < efx::cases; ++c)
                    {
                        root["params"][key(c, efx::type)] = typeName(c, at(c, efx::type));
                        if (at(c, efx::value) != 0.0f)
                            root["params"][key(c, efx::value)] = shortest(at(c, efx::value));
                    }
            }
            return root.dump(2) + "\n";
        }
        catch (const json::exception& e)
        {
            throw PatchError(std::string("patch illisible : ") + e.what());
        }
    }

    std::filesystem::path tableFolderOf(const std::filesystem::path& path)
    {
        // Les tables sont dans le dossier `tables` voisin du dossier des
        // patchs. Un patch range dans un sous-dossier (patches/bass/) remonte
        // jusqu'au premier parent qui en a un ; a defaut, le voisin direct.
        std::filesystem::path folder = std::filesystem::absolute(path).parent_path();
        std::filesystem::path tables = folder.parent_path() / "tables";
        for (std::filesystem::path up = folder.parent_path(); !up.empty(); up = up.parent_path())
        {
            if (std::filesystem::is_directory(up / "tables"))
            {
                tables = up / "tables";
                break;
            }
            if (up == up.root_path())
                break;
        }
        return tables;
    }

    Patch loadPatchFile(const std::filesystem::path& path)
    {
        std::ifstream file(path);
        if (!file)
            throw PatchError("fichier de patch introuvable : " + path.string());
        std::ostringstream text;
        text << file.rdbuf();
        return parsePatch(text.str(), tableFolderOf(path));
    }
}

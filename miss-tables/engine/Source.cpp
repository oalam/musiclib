#include "engine/Source.h"

#include "engine/Params.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace misstables
{
    struct Sources::Impl
    {
        struct Unit
        {
            std::vector<std::unique_ptr<SourceModel>> models; // un par classe de la table
            int model = 0;      // 0 : OFF
            float last = 0.0f;  // dernier echantillon rendu, pour le retour a la cadence du moteur
            float level = 0.0f; // niveau a la fin du bloc precedent
            bool wasActive = false;

            explicit Unit(const std::vector<SourceEntry>& table)
            {
                for (const SourceEntry& entry : table)
                    models.push_back(entry.make());
            }
        };

        explicit Impl(const std::vector<SourceEntry>& table)
        {
            units.reserve(static_cast<std::size_t>(numVoices));
            for (int v = 0; v < numVoices; ++v)
                units.emplace_back(table);
            for (const SourceEntry& entry : table)
                machine.push_back(entry.info.machine());
        }

        std::vector<Unit> units;
        std::vector<bool> machine; // par modele : vrai pour une machine (une seule sortie)
        std::array<float, blockSize> out{};
        std::array<float, blockSize> aux{};
    };

    Sources::Sources(const std::vector<SourceEntry>& table) : impl_(std::make_unique<Impl>(table)) {}
    Sources::~Sources() = default;

    const BlockInfo* sourceInfo(int model)
    {
        const auto& table = sourceTable();
        return model < 1 || model > static_cast<int>(table.size()) ? nullptr : &table[static_cast<std::size_t>(model - 1)].info;
    }

    namespace srccase
    {
        namespace
        {
            constexpr std::array<std::string_view, 4> plaits{"harmonics", "timbre", "morph", "aux"};

            // Rang de la case que nomme « mN », -1 si key n'a pas cette forme.
            int numbered(std::string_view key)
            {
                if (key.size() < 2 || key.size() > 3 || key[0] != 'm')
                    return -1;
                int n = 0;
                for (const char ch : key.substr(1))
                {
                    if (ch < '0' || ch > '9')
                        return -1;
                    n = n * 10 + (ch - '0');
                }
                return key[1] != '0' && n >= 1 && n <= numSourceCases ? n - 1 : -1;
            }
        }

        const std::vector<std::string_view>& reserved()
        {
            static const std::vector<std::string_view> names{"model", "pitch", "level", plaits[0], plaits[1], plaits[2], plaits[3]};
            return names;
        }

        std::string check(const BlockInfo& model)
        {
            for (const CaseInfo& c : model.cases)
                if (numbered(c.key) >= 0)
                    return std::string(model.name) + " : nom de patch reserve (" + std::string(c.key) + ")";
            return checkCases(model, reserved(), numSourceCases);
        }

        int find(const BlockInfo* model, std::string_view key)
        {
            if (const int n = numbered(key); n >= 0)
                return n;
            for (std::size_t i = 0; i < plaits.size(); ++i)
                if (key == plaits[i])
                    return static_cast<int>(i);
            if (model != nullptr)
                for (const CaseInfo& c : model->cases)
                    if (key == c.key)
                        return caseIndex(c);
            return -1;
        }

        std::string name(const BlockInfo* model, int index)
        {
            const auto i = static_cast<std::size_t>(index);
            if (model != nullptr && model->machine())
            {
                const CaseInfo* declared = caseAt(*model, index);
                return declared != nullptr ? std::string(declared->key) : "m" + std::to_string(index + 1);
            }
            return i < plaits.size() ? std::string(plaits[i]) : "m" + std::to_string(index + 1);
        }

        float def(const BlockInfo* model, int index)
        {
            if (model != nullptr && model->machine())
            {
                const CaseInfo* declared = caseAt(*model, index);
                return declared != nullptr ? declared->def : 0.0f;
            }
            return paramTable()[static_cast<std::size_t>(param::ofSourceCase(index))].def;
        }
    }

    bool srccase::resets(const BlockInfo* from, const BlockInfo* to)
    {
        return from != to && ((from != nullptr && from->machine()) || (to != nullptr && to->machine()));
    }

    void Sources::process(std::array<VoiceBus, numVoices>& buses, int n, int factor)
    {
        Impl& impl = *impl_;
        factor = std::max(1, factor);
        const int frames = std::min(n / factor, blockSize);
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            VoiceBus& bus = buses[v];
            Impl::Unit& u = impl.units[v];
            const int model = bus.active ? std::clamp(bus.source.model, 0, static_cast<int>(u.models.size())) : 0;
            if (model == 0 || frames == 0)
            {
                u.wasActive = false;
                u.model = 0;
                continue;
            }
            SourceModel& engine = *u.models[static_cast<std::size_t>(model - 1)];
            const bool start = bus.fresh || !u.wasActive || model != u.model;
            if (model != u.model)
                engine.reset();
            if (start)
            {
                u.level = bus.source.level;
                u.last = 0.0f;
            }
            u.model = model;
            u.wasActive = true;

            std::array<float, numSourceCases> cases;
            for (std::size_t c = 0; c < cases.size(); ++c)
                cases[c] = std::clamp(bus.source.cases[c], 0.0f, 1.0f);
            SourceModel::Frame p{};
            p.note = std::clamp(bus.source.note, 0.0f, 127.0f);
            p.harmonics = cases[0];
            p.timbre = cases[1];
            p.morph = cases[2];
            p.accent = std::clamp(bus.source.accent, 0.0f, 1.0f);
            p.gate = bus.source.gate;
            p.cases = cases.data();
            for (int at = 0; at < frames; at += chunk)
            {
                // La note frappe le modele a sa premiere tranche, puis le tient.
                p.strike = start && at == 0;
                engine.render(p, impl.out.data() + at, impl.aux.data() + at, std::min(chunk, frames - at));
            }

            // Melange des deux sorties du modele (pour une machine, la case 4
            // est une case comme les autres : sortie principale seule), puis
            // retour a la cadence du moteur par interpolation lineaire.
            const float blend = impl.machine[static_cast<std::size_t>(model - 1)] ? 0.0f : cases[3];
            const float levelStep = (bus.source.level - u.level) / static_cast<float>(frames * factor);
            const float inv = 1.0f / static_cast<float>(factor);
            int s = 0;
            for (int i = 0; i < frames; ++i)
            {
                const auto k = static_cast<std::size_t>(i);
                float now = impl.out[k] * (1.0f - blend) + impl.aux[k] * blend;
                if (!std::isfinite(now))
                    now = 0.0f;
                for (int f = 1; f <= factor; ++f, ++s)
                {
                    const float x = (u.last + (now - u.last) * static_cast<float>(f) * inv) * u.level * 0.7071f; // au centre
                    bus.left[0][static_cast<std::size_t>(s)] += x;
                    bus.right[0][static_cast<std::size_t>(s)] += x;
                    u.level += levelStep;
                }
                u.last = now;
            }
        }
    }
}

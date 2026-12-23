#include "engine/Params.h"

#include "engine/Wavetable.h"

namespace misstables
{
    namespace
    {
        // Chaque bloc declare ses parametres ; la table est leur mise bout a bout.
        void declareOperator(std::vector<ParamInfo>& t, int o)
        {
            const std::string p = "op" + std::to_string(o + 1) + ".";
            const auto lastTable = static_cast<float>(factoryTableCount() - 1);
            t.push_back({p + "ratio", 0.25f, 32.0f, 1.0f, true});
            t.push_back({p + "detune", -100.0f, 100.0f, 0.0f, true}); // cents
            t.push_back({p + "level", 0.0f, 1.0f, 1.0f, true});
            t.push_back({p + "pan", -1.0f, 1.0f, 0.0f, true});
            t.push_back({p + "table", 0.0f, lastTable, 0.0f, false});
            t.push_back({p + "position", 0.0f, 1.0f, 0.0f, true});
            t.push_back({p + "env.attack", 0.0f, 10.0f, 0.001f, true}); // secondes
            t.push_back({p + "env.decay", 0.0f, 10.0f, 0.2f, true});
            t.push_back({p + "env.sustain", 0.0f, 1.0f, 1.0f, true});
            t.push_back({p + "env.release", 0.0f, 10.0f, 0.05f, true});
            t.push_back({p + "phase", phaseReset, phaseFree, phaseReset, false}); // RESET ou FREE
        }

        void declareAmp(std::vector<ParamInfo>& t)
        {
            t.push_back({"amp.attack", 0.0f, 10.0f, 0.002f, true});
            t.push_back({"amp.decay", 0.0f, 10.0f, 0.2f, true});
            t.push_back({"amp.sustain", 0.0f, 1.0f, 1.0f, true});
            t.push_back({"amp.release", 0.0f, 10.0f, 0.05f, true});
            t.push_back({"amp.level", 0.0f, 1.0f, 0.8f, true});
        }

        void declareMatrix(std::vector<ParamInfo>& t)
        {
            t.push_back({"matrix.position", 1.0f, static_cast<float>(numSlots), 1.0f, true});
        }

        std::vector<ParamInfo> build()
        {
            std::vector<ParamInfo> t;
            for (int o = 0; o < numOps; ++o)
                declareOperator(t, o);
            declareAmp(t);
            declareMatrix(t);
            return t;
        }
    }

    const std::vector<ParamInfo>& paramTable()
    {
        static const std::vector<ParamInfo> table = build();
        return table;
    }

    int findParam(std::string_view name)
    {
        const auto& t = paramTable();
        for (std::size_t i = 0; i < t.size(); ++i)
            if (t[i].name == name)
                return static_cast<int>(i);
        return -1;
    }
}

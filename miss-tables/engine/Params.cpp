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
            std::vector<std::string> tables;
            for (int i = 0; i < factoryTableCount(); ++i)
                tables.emplace_back(factoryTableName(i));
            t.push_back({p + "table", 0.0f, lastTable, 0.0f, false, tables});
            t.push_back({p + "position", 0.0f, 1.0f, 0.0f, true});
            t.push_back({p + "env.attack", 0.0f, 10.0f, 0.001f, true}); // secondes
            t.push_back({p + "env.decay", 0.0f, 10.0f, 0.2f, true});
            t.push_back({p + "env.sustain", 0.0f, 1.0f, 1.0f, true});
            t.push_back({p + "env.release", 0.0f, 10.0f, 0.05f, true});
            t.push_back({p + "phase", phaseReset, phaseFree, phaseReset, false, {"RESET", "FREE"}});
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

        // Modulation (SPEC.md, « Modulation : 32 routes »).
        void declareModulation(std::vector<ParamInfo>& t)
        {
            t.push_back({"voice.pitch", -24.0f, 24.0f, 0.0f, true}); // demi-tons
            for (int e = 0; e < numEnvs; ++e)
            {
                const std::string p = "env" + std::to_string(e + 1) + ".";
                t.push_back({p + "attack", 0.0f, 10.0f, 0.001f, true});
                t.push_back({p + "decay", 0.0f, 10.0f, 0.2f, true});
                t.push_back({p + "sustain", 0.0f, 1.0f, 0.0f, true});
                t.push_back({p + "release", 0.0f, 10.0f, 0.05f, true});
            }
            for (int l = 0; l < numLfos; ++l)
            {
                const std::string p = "lfo" + std::to_string(l + 1) + ".";
                t.push_back({p + "rate", 0.02f, 150.0f, 2.0f, true}); // Hz
                t.push_back({p + "shape", 0.0f, static_cast<float>(lfo::shapeCount - 1), 0.0f, false,
                             {"sine", "triangle", "ramp", "saw", "square", "random"}});
                t.push_back({p + "mode", 0.0f, static_cast<float>(lfo::modeCount - 1), 0.0f, false, {"FRE", "TRG"}});
            }
            for (int m = 0; m < numMacros; ++m)
                t.push_back({"macro" + std::to_string(m + 1), 0.0f, 1.0f, 0.0f, true});
            for (int r = 0; r < numRoutes; ++r)
                t.push_back({"route" + std::to_string(r + 1) + ".depth", -1.0f, 1.0f, 0.0f, true});
        }

        std::vector<ParamInfo> build()
        {
            std::vector<ParamInfo> t;
            for (int o = 0; o < numOps; ++o)
                declareOperator(t, o);
            declareAmp(t);
            declareMatrix(t);
            declareModulation(t);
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

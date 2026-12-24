#include "host/Facade.h"

#include "engine/TableBank.h"

#include <algorithm>
#include <cmath>

namespace misstables::host
{
    namespace
    {
        enum class Curve { linear, octaves, time };

        bool endsWith(std::string_view text, std::string_view tail)
        {
            return text.size() >= tail.size() && text.substr(text.size() - tail.size()) == tail;
        }

        Curve curveOf(const ParamInfo& info)
        {
            if (info.octaves)
                return Curve::octaves;
            if (info.min == 0.0f && (endsWith(info.name, ".attack") || endsWith(info.name, ".decay") || endsWith(info.name, ".release")))
                return Curve::time;
            return Curve::linear;
        }

        // Place dans la course, de 0 a 1, et retour.
        double toCourse(const ParamInfo& info, Curve curve, double v)
        {
            const double min = info.min, max = info.max;
            switch (curve)
            {
                case Curve::octaves: return std::log(v / min) / std::log(max / min);
                case Curve::time:    return std::cbrt(v / max);
                case Curve::linear:  break;
            }
            return (v - min) / (max - min);
        }

        double fromCourse(const ParamInfo& info, Curve curve, double t)
        {
            const double min = info.min, max = info.max;
            switch (curve)
            {
                case Curve::octaves: return min * std::pow(max / min, t);
                case Curve::time:    return max * t * t * t;
                case Curve::linear:  break;
            }
            return min + t * (max - min);
        }
    }

    Facade::Facade()
    {
        const auto add = [this](std::string name, std::initializer_list<const char*> pageNames)
        {
            Module m{std::move(name), {}, 0};
            for (const char* p : pageNames)
                if (const icon::Page* page = icon::findPage(p))
                    m.pages.push_back(page);
            if (!m.pages.empty())
                modules_.push_back(std::move(m));
        };
        add("OP 1", {"OP1", "OP1ENV", "OP1MUT"});
        add("OP 2", {"OP2", "OP2ENV", "OP2MUT"});
        add("OP 3", {"OP3", "OP3ENV", "OP3MUT"});
        add("OP 4", {"OP4", "OP4ENV", "OP4MUT"});
        add("SRC", {"SRC"});
        add("MATRIX", {"MATRIX"});
        add("MIXER", {"MIXER"});
        add("FILTER", {"FILTER1", "FILTER2"});
        add("RESO", {"RESO"});
        add("AMP", {"AMP"});
        add("ENV", {"ENV1", "ENV2", "ENV3"});
        add("LFO", {"LFO1", "LFO2", "LFO3", "LFO4"});
        add("FX", {"FX", "FX2", "FXDIST"});
        add("BUS", {"BUS"});
    }

    const icon::Page& Facade::page() const
    {
        const Module& m = modules_[static_cast<std::size_t>(module_)];
        return *m.pages[static_cast<std::size_t>(m.shown)];
    }

    void Facade::stepModule(int direction)
    {
        const int n = moduleCount();
        module_ = ((module_ + direction) % n + n) % n;
        rest_.fill(0);
    }

    void Facade::stepPage(int direction)
    {
        Module& m = modules_[static_cast<std::size_t>(module_)];
        const int n = static_cast<int>(m.pages.size());
        m.shown = ((m.shown + direction) % n + n) % n;
        rest_.fill(0);
    }

    std::optional<Facade::Change> Facade::turn(int encoder, int steps, bool fine, const Patch& patch, bool alt)
    {
        if (encoder < 0 || encoder >= 8 || steps == 0)
            return std::nullopt;
        const auto e = static_cast<std::size_t>(encoder);
        int id = page().ids[e];
        if (id < 0 || id >= icon::idCount)
            return std::nullopt;
        if (alt)
        {
            id = icon::effectTypeOf(id);
            if (id < 0)
                return std::nullopt;
        }
        const ParamInfo& info = icon::infoOf(id);
        const float now = icon::valueOf(patch, id);
        float next = now;
        if (!info.continuous)
        {
            int& rest = rest_[e];
            if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
                rest = 0;
            rest += steps;
            const int notches = rest / notch;
            rest -= notches * notch;
            // Une table se choisit parmi celles de la banque, pas dans toute sa capacite.
            const bool isTable = id < numOps * param::perOp && id % param::perOp == op::table;
            const float max = isTable ? std::min(info.max, static_cast<float>(tableBank().count() - 1)) : info.max;
            next = std::clamp(std::round(now) + static_cast<float>(notches), info.min, max);
        }
        else
        {
            const Curve curve = curveOf(info);
            const double t = toCourse(info, curve, std::clamp(now, info.min, info.max))
                           + static_cast<double>(steps) / (course * (fine ? fineDivider : 1));
            next = std::clamp(static_cast<float>(fromCourse(info, curve, std::clamp(t, 0.0, 1.0))), info.min, info.max);
        }
        if (next == now)
            return std::nullopt;
        return Change{id, next};
    }
}

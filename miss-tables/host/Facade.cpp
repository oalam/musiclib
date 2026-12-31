#include "host/Facade.h"

#include "engine/Effects.h"
#include "engine/Source.h"

#include "engine/TableBank.h"

#include <algorithm>
#include <cmath>

namespace misstables::host
{
    namespace
    {
        // Courses des cases : engine/Params.h (courseOf, atCourse), partagees
        // avec les CC de jeu.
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
        source_ = moduleCount();
        add("SRC", {"SRC"});
        add("MATRIX", {"MATRIX", "MATRIXA", "MATRIXB", "MATRIXOUT"});
        add("MIXER", {"MIXER"});
        add("FILTER", {"FILTER1", "FILTER1B", "FILTER2"});
        add("RESO", {"RESO"});
        add("AMP", {"AMP"});
        add("ENV", {"ENV1", "ENV2", "ENV3"});
        lfo_ = moduleCount();
        add("LFO", {"LFO1", "LFO2", "LFO3", "LFO4"});
        steps_ = moduleCount();
        modules_.push_back({"STEPS", {&icon::noStepPage()}, 0});
        mod_ = moduleCount();
        add("MOD", {"MOD1", "MOD2", "MOD3", "MOD4"});
        fx_ = moduleCount();
        add("FX", {"FX"});
        // Menu des reglages des effets (slice 26.B) : ses pages suivent la
        // chaine du patch (follow) ; sans patch, la page BUS seule.
        fxSet_ = moduleCount();
        modules_.push_back({"FXSET", {icon::findPage("BUS")}, 0});
        for (int z = 0; z < zoneCount; ++z)
            zoneLast_[static_cast<std::size_t>(z)] = zoneFirst(z);
    }

    namespace
    {
        // Une zone : des modules qui se suivent dans la facade. `walk` : un
        // appui repete parcourt les pages du module avant de passer au suivant.
        struct ZoneEntry
        {
            std::string_view module;
            bool walk;
        };
        struct Zone
        {
            std::string_view name;
            std::array<ZoneEntry, 4> entries;
            int count;
        };
        constexpr std::array<Zone, Facade::zoneCount> zones{{
            {"OP", {{{"OP 1", false}, {"OP 2", false}, {"OP 3", false}, {"OP 4", false}}}, 4},
            {"MATRIX", {{{"MATRIX", true}}}, 1},
            {"SRC", {{{"SRC", false}, {"MIXER", false}}}, 2},
            {"FILTER", {{{"FILTER", true}, {"RESO", false}}}, 2},
            {"AMP", {{{"AMP", false}}}, 1},
            {"ENV", {{{"ENV", true}}}, 1},
            {"LFO", {{{"LFO", true}, {"STEPS", false}, {"MOD", false}}}, 3},
            {"FX", {{{"FX", false}, {"FXSET", false}}}, 2},
        }};
    }

    std::string_view Facade::zoneName(int zone)
    {
        return zone >= 0 && zone < zoneCount ? zones[static_cast<std::size_t>(zone)].name : std::string_view{};
    }

    int Facade::moduleNamed(std::string_view name) const
    {
        for (int m = 0; m < moduleCount(); ++m)
            if (modules_[static_cast<std::size_t>(m)].name == name)
                return m;
        return 0;
    }

    int Facade::zoneFirst(int zone) const
    {
        return moduleNamed(zones[static_cast<std::size_t>(zone)].entries[0].module);
    }

    int Facade::zone() const
    {
        const std::string_view name = modules_[static_cast<std::size_t>(module_)].name;
        for (int z = 0; z < zoneCount; ++z)
        {
            const Zone& zone = zones[static_cast<std::size_t>(z)];
            for (int e = 0; e < zone.count; ++e)
                if (zone.entries[static_cast<std::size_t>(e)].module == name)
                    return z;
        }
        return 0;
    }

    void Facade::pressZone(int zone)
    {
        if (zone == modZone)
        {
            // ENV puis LFO, STEPS, MOD : arrive au bout de l'une, l'appui passe a l'autre.
            constexpr int envZone = 5, lfoZone = 6;
            const int now = this->zone();
            if (now != envZone && now != lfoZone)
            {
                pressZone(modLast_);
                return;
            }
            const Zone& here = zones[static_cast<std::size_t>(now)];
            const Module& shown = modules_[static_cast<std::size_t>(module_)];
            const ZoneEntry& last = here.entries[static_cast<std::size_t>(here.count - 1)];
            const bool end = last.module == shown.name && (!last.walk || shown.shown + 1 >= static_cast<int>(shown.pages.size()));
            if (!end)
            {
                pressZone(now);
                return;
            }
            modLast_ = now == envZone ? lfoZone : envZone;
            module_ = zoneFirst(modLast_);
            modules_[static_cast<std::size_t>(module_)].shown = 0;
            zoneLast_[static_cast<std::size_t>(modLast_)] = module_;
            rest_.fill(0);
            touched_ = -1;
            return;
        }
        if (zone < 0 || zone >= zoneCount)
            return;
        const Zone& z = zones[static_cast<std::size_t>(zone)];
        if (this->zone() != zone)
            module_ = zoneLast_[static_cast<std::size_t>(zone)];
        else
        {
            int entry = 0;
            while (z.entries[static_cast<std::size_t>(entry)].module != modules_[static_cast<std::size_t>(module_)].name)
                ++entry;
            Module& shown = modules_[static_cast<std::size_t>(module_)];
            if (z.entries[static_cast<std::size_t>(entry)].walk && shown.shown + 1 < static_cast<int>(shown.pages.size()))
                ++shown.shown;
            else
            {
                const ZoneEntry& next = z.entries[static_cast<std::size_t>((entry + 1) % z.count)];
                module_ = moduleNamed(next.module);
                if (next.walk)
                    modules_[static_cast<std::size_t>(module_)].shown = 0;
            }
        }
        // Le bouton FX revient toujours aux 8 cases depuis une autre zone.
        zoneLast_[static_cast<std::size_t>(zone)] = module_ == fxSet_ ? fx_ : module_;
        rest_.fill(0);
        touched_ = -1;
    }

    void Facade::openFxPages()
    {
        module_ = fxSet_;
        modules_[static_cast<std::size_t>(fxSet_)].shown = 0;
        rest_.fill(0);
        touched_ = -1;
    }

    void Facade::closeFxPages()
    {
        if (module_ != fxSet_)
            return;
        module_ = fx_;
        rest_.fill(0);
        touched_ = -1;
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
        touched_ = -1;
    }

    void Facade::stepPage(int direction)
    {
        Module& m = modules_[static_cast<std::size_t>(module_)];
        const int n = static_cast<int>(m.pages.size());
        m.shown = ((m.shown + direction) % n + n) % n;
        rest_.fill(0);
        touched_ = -1;
    }

    icon::Marks Facade::marks() const
    {
        const Module& m = modules_[static_cast<std::size_t>(module_)];
        return {static_cast<int>(m.pages.size()), m.shown, touched_};
    }

    bool Facade::touch(int encoder)
    {
        if (encoder < 0 || encoder >= 8 || page().ids[static_cast<std::size_t>(encoder)] < 0 || encoder == touched_)
            return false;
        touched_ = encoder;
        return true;
    }

    bool Facade::release()
    {
        if (touched_ < 0)
            return false;
        touched_ = -1;
        return true;
    }

    bool Facade::replacePages(int module, std::vector<const icon::Page*> pages, bool stayLast)
    {
        Module& m = modules_[static_cast<std::size_t>(module)];
        if (pages == m.pages)
            return false;
        const icon::Page* before = m.pages[static_cast<std::size_t>(m.shown)];
        const bool wasLast = m.shown == static_cast<int>(m.pages.size()) - 1;
        // La page montree reste si elle existe encore ; sinon la derniere a ce rang ou avant.
        const auto kept = std::find(pages.begin(), pages.end(), before);
        const int last = static_cast<int>(pages.size()) - 1;
        m.shown = stayLast && wasLast ? last : kept != pages.end() ? static_cast<int>(kept - pages.begin()) : std::min(m.shown, last);
        m.pages = std::move(pages);
        const bool changed = m.pages[static_cast<std::size_t>(m.shown)] != before;
        if (changed && module_ == module)
        {
            rest_.fill(0);
            touched_ = -1;
        }
        return changed && module_ == module;
    }

    bool Facade::follow(const Patch& patch)
    {
        const bool source = replacePages(source_, icon::sourcePages(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)])), true);
        std::vector<const icon::Page*> pages;
        for (int l = 0; l < numLfos; ++l)
        {
            if (static_cast<int>(patch.params[static_cast<std::size_t>(param::ofLfo(l, lfo::shape))]) != lfo::step)
                continue;
            const int count = std::max(1, (patch.steps[static_cast<std::size_t>(l)].count + 7) / 8);
            for (int p = 0; p < count; ++p)
                pages.push_back(&icon::stepPage(l, p));
        }
        if (pages.empty())
            pages.push_back(&icon::noStepPage());
        const bool steps = replacePages(steps_, std::move(pages), false);
        // Module LFO (slice 32) : la page LFOnB, qui porte le nombre de pas,
        // ne suit que les LFO en forme step.
        std::vector<const icon::Page*> lfoPages;
        for (int l = 0; l < numLfos; ++l)
        {
            const std::string name = "LFO" + std::to_string(l + 1);
            lfoPages.push_back(icon::findPage(name));
            if (static_cast<int>(patch.params[static_cast<std::size_t>(param::ofLfo(l, lfo::shape))]) == lfo::step)
                lfoPages.push_back(icon::findPage(name + "B"));
        }
        const bool lfos = replacePages(lfo_, std::move(lfoPages), false);
        const bool effects = replacePages(fxSet_, icon::effectPages(patch), false);
        return source || steps || lfos || effects;
    }

    std::vector<Facade::Change> Facade::alongWith(const Change& change, const Patch& patch)
    {
        std::vector<Change> more;
        if (change.id != param::srcModel)
            return more;
        const BlockInfo* from = sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)]));
        const BlockInfo* to = sourceInfo(static_cast<int>(change.value));
        if (!srccase::resets(from, to))
            return more;
        for (int c = 0; c < numSourceCases; ++c)
        {
            const int id = param::ofSourceCase(c);
            const float def = srccase::def(to, c);
            if (patch.params[static_cast<std::size_t>(id)] != def)
                more.push_back({id, def});
        }
        return more;
    }

    namespace
    {
        // Vrai : la case se regle dans ce patch (gestes de page, slice 14.D).
        bool editable(int id, const Patch& patch)
        {
            if (id < 0 || id >= icon::allCount)
                return false;
            if (icon::isLfoDest(id) || icon::isLfoDepth(id)) // deux vues sur une route : hors des gestes de page
                return false;
            if (icon::isRouteDepth(id))
                return patch.routes[static_cast<std::size_t>(id - param::routeFirst)].source != source::none;
            if (icon::isMatrix(id)) // rien sans emplacement pris
                return patch.matrices.nearest(patch.params[static_cast<std::size_t>(param::matrixPosition)]) >= 0;
            if (icon::isStepValue(id))
                return lfo::indexOfStep(id - icon::stepFirst) < patch.steps[static_cast<std::size_t>(lfo::lfoOfStep(id - icon::stepFirst))].count;
            if (icon::isStep(id)) // nombre de pas : rien sur un LFO sans liste
                return icon::valueOf(patch, id) >= icon::infoOf(id).min;
            return true;
        }

        float defaultOf(int id, const Patch& patch)
        {
            if (param::isSourceCase(id))
                return srccase::def(sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)])), id - param::srcCaseFirst);
            return icon::infoOf(id).def;
        }

        bool isOpField(int id, int field) { return id >= 0 && id < numOps * param::perOp && id % param::perOp == field; }

        // Ce que le hasard epargne : choix de modele ou de type, niveaux en
        // derniere case, nombre de pas.
        bool spared(int id)
        {
            if (id == param::fxNoiseType || id == param::fxDistType || id == param::fxClipShape || id == param::fxClipGain || id == param::fxEqGain) // gains de sortie, TYP d'un effet : un choix de type
                return true;
            if (id == param::srcModel || id == param::resoType || id == param::ampLevel || id == param::srcLevel || id == param::fxNoiseLevel || icon::isLevel(id)
                || id == icon::busFirst + bus::drive || id == icon::busFirst + bus::delayVolume
                || id == icon::busFirst + bus::reverbVolume || id == icon::busFirst + bus::chorusVolume
                || id == icon::busFirst + bus::ceiling) // niveaux et overdrive du bus : epargnes par le hasard
                return true;
            if (isOpField(id, op::proc1Type) || isOpField(id, op::proc2Type) || isOpField(id, op::level))
                return true;
            if (id >= param::filterFirst && id < param::filterRouting && (id - param::filterFirst) % flt::count == flt::type)
                return true;
            if (icon::isMatrixOut(id)) // niveaux de sortie de la matrice
                return true;
            return icon::isStep(id) && !icon::isStepValue(id);
        }

        // Ecrit `value` pour `id` si elle differe ; le modele de la source
        // entraine ses cases (`cases` : la valeur visee de la case c).
        template <typename Cases>
        void put(std::vector<Facade::Change>& out, const Patch& patch, int id, float value, Cases cases)
        {
            if (icon::valueOf(patch, id) == value)
                return;
            out.push_back({id, value});
            if (id != param::srcModel)
                return;
            for (int c = 0; c < numSourceCases; ++c)
                if (const float v = cases(c); patch.params[static_cast<std::size_t>(param::ofSourceCase(c))] != v)
                    out.push_back({param::ofSourceCase(c), v});
        }
    }

    std::optional<Facade::Change> Facade::reset(int encoder, const Patch& patch) const
    {
        if (encoder < 0 || encoder >= 8)
            return std::nullopt;
        const int id = page().ids[static_cast<std::size_t>(encoder)];
        if (!editable(id, patch) || icon::valueOf(patch, id) == defaultOf(id, patch))
            return std::nullopt;
        return Change{id, defaultOf(id, patch)};
    }

    std::vector<Facade::Change> Facade::pageDefaults(const Patch& patch) const
    {
        std::vector<Change> out;
        for (const int id : page().ids)
            if (editable(id, patch))
            {
                const float def = defaultOf(id, patch);
                const BlockInfo* to = id == param::srcModel ? sourceInfo(static_cast<int>(def)) : nullptr;
                put(out, patch, id, def, [to](int c) { return srccase::def(to, c); });
            }
        return out;
    }

    std::vector<Facade::Change> Facade::pageSaved(const Patch& patch, const Patch& saved) const
    {
        std::vector<Change> out;
        for (const int id : page().ids)
        {
            if (id < 0 || id >= icon::allCount)
                continue;
            // Un pas ou une route que le patch sauve n'a pas : rien a reprendre.
            if (!editable(id, patch) || !editable(id, saved))
                continue;
            put(out, patch, id, icon::valueOf(saved, id), [&saved](int c) { return saved.params[static_cast<std::size_t>(param::ofSourceCase(c))]; });
        }
        return out;
    }

    std::vector<Facade::Change> Facade::pageRandom(const Patch& patch, std::uint32_t& state) const
    {
        const auto draw = [&state] { state = state * 1664525u + 1013904223u; return static_cast<double>(state >> 8) / 16777216.0; }; // de 0 a 1 exclu
        const auto whole = [&draw](float low, float high) { return low + std::floor(static_cast<float>(draw()) * (high - low + 1.0f)); };
        std::vector<Change> out;
        for (const int id : page().ids)
        {
            if (!editable(id, patch) || spared(id))
                continue;
            const ParamInfo& info = icon::infoOf(id);
            float next;
            const CaseInfo* stepped = nullptr;
            if (param::isSourceCase(id))
                if (const BlockInfo* model = sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)])); model != nullptr)
                    if (const CaseInfo* declared = caseAt(*model, id - param::srcCaseFirst); declared != nullptr && declared->steps > 1)
                        stepped = declared;
            if (stepped != nullptr)
                next = caseValue(static_cast<int>(whole(0.0f, static_cast<float>(stepped->steps - 1))), stepped->steps);
            else if (isOpField(id, op::table))
                next = whole(0.0f, static_cast<float>(factoryTableCount() - 1));
            else if (icon::isStepValue(id) || id == param::srcPitch || id == param::resoPitch || id == param::fxCombNote || !info.continuous)
                next = whole(info.min, info.max);
            else
                next = std::clamp(static_cast<float>(atCourse(info, draw())), info.min, info.max);
            if (next != icon::valueOf(patch, id))
                out.push_back({id, next});
        }
        return out;
    }

    bool Facade::continuousAt(int encoder, const Patch& patch) const
    {
        if (encoder < 0 || encoder >= 8)
            return false;
        const int id = page().ids[static_cast<std::size_t>(encoder)];
        if (id < 0 || id >= icon::allCount)
            return false;
        if (icon::isStepValue(id) || id == param::srcPitch || id == param::resoPitch || id == param::fxCombNote)
            return false;
        if (param::isSourceCase(id))
            if (const BlockInfo* model = sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)])); model != nullptr)
                if (const CaseInfo* declared = caseAt(*model, id - param::srcCaseFirst); declared != nullptr && declared->steps > 1)
                    return false;
        return icon::infoOf(id).continuous;
    }

    namespace
    {
        // Vrai : `id` est la valeur d'une case d'effet dont l'effet ne va que de 0 a 1
        // (tout sauf FILT, GAIN et LFO), ou d'une case sans effet.
        bool oneWayFx(int id, const Patch& patch)
        {
            const int at = id - param::fxFirst;
            if (at < 0 || at >= efx::cases * efx::count || at % efx::count != efx::value)
                return false;
            const auto type = static_cast<std::size_t>(icon::valueOf(patch, param::ofFx(at / efx::count, efx::type)));
            return !(type >= 1 && type <= effectTable().size() && effectTable()[type - 1].bipolar);
        }
    }

    std::optional<Facade::Change> Facade::turn(int encoder, int steps, bool fine, const Patch& patch, bool alt, bool option)
    {
        if (encoder < 0 || encoder >= 8 || steps == 0)
            return std::nullopt;
        const auto e = static_cast<std::size_t>(encoder);
        int id = page().ids[e];
        if (id < 0 || id >= icon::allCount)
            return std::nullopt;
        // DEST et DEP d'un LFO (slice 32) : la route principale du LFO.
        if (icon::isLfoDest(id))
            return turnLfoDest(encoder, id - icon::lfoDestFirst, steps, alt || option, patch);
        if (icon::isLfoDepth(id))
        {
            const int route = icon::mainRoute(patch, id - icon::lfoDepthFirst);
            if (route < 0 || alt || option) // sans cible, rien a doser
                return std::nullopt;
            id = param::ofRoute(route);
        }
        if (icon::isMatrix(id))
        {
            // Matrice (slice 8.G) : sans touche, la profondeur ou le niveau
            // de sortie suit la course d'un reglage continu, plus bas. `alt`
            // (Ctrl) sur une case : son type, un cran tous les `notch` pas.
            if (option || !editable(id, patch) || (alt && icon::isMatrixOut(id)))
                return std::nullopt;
            if (alt)
            {
                int& rest = rest_[e];
                if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
                    rest = 0;
                rest += steps;
                const int notches = rest / notch;
                rest -= notches * notch;
                const int cell = id - icon::matrixFirst;
                const int now = static_cast<int>(matrixOf(patch, mtx::typeFirst + cell));
                const int next = std::clamp(now + notches, 0, static_cast<int>(CellType::ring));
                if (next == now)
                    return std::nullopt;
                return Change{icon::matrixTypeFirst + cell, static_cast<float>(next)};
            }
        }
        if (icon::isStepValue(id))
        {
            const int sub = id - icon::stepFirst;
            if (alt || lfo::indexOfStep(sub) >= patch.steps[static_cast<std::size_t>(lfo::lfoOfStep(sub))].count)
                return std::nullopt;
            const int per = fine ? notch / fineDivider : notch;
            int& rest = rest_[e];
            if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
                rest = 0;
            rest += steps;
            const int notches = rest / per;
            rest -= notches * per;
            if (notches == 0)
                return std::nullopt;
            const float now = icon::valueOf(patch, id);
            const float moved = fine ? std::round((now + 0.01f * static_cast<float>(notches)) * 100.0f) / 100.0f
                                     : std::round(now) + static_cast<float>(notches);
            const float next = std::clamp(moved, -lfo::stepSpan, lfo::stepSpan);
            if (next == now)
                return std::nullopt;
            return Change{id, next};
        }
        if (icon::isRouteDepth(id))
        {
            // Route (slice 8.H) : Ctrl ou Alt tenue, un cran tous les `notch`
            // pas ; sans touche, la profondeur suit la course d'un reglage
            // continu, plus bas. Une route libre n'a que sa source a regler.
            const int route = id - param::routeFirst;
            const bool free = patch.routes[static_cast<std::size_t>(route)].source == source::none;
            if (alt || option)
            {
                int& rest = rest_[e];
                if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
                    rest = 0;
                rest += steps;
                const int notches = rest / notch;
                rest -= notches * notch;
                if (notches == 0 || (option && free))
                    return std::nullopt;
                return turnRoute(route, notches, !option, alt && option, patch);
            }
            if (free)
                return std::nullopt;
        }
        else if (option)
            return std::nullopt;
        if (id == param::srcPitch || id == param::resoPitch)
        {
            // TUNE, PIT de la source (slice 13.C) et PIT du resonateur (slice
            // 14.A), comme sur le Digitone : un demi-ton entier
            // par cran ; `fine` : un centieme tous les `notch / fineDivider`
            // pas ; `alt` (FUNC) : d'octave en octave, sur les multiples de 12.
            const int per = fine && !alt ? notch / fineDivider : notch;
            int& rest = rest_[e];
            if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
                rest = 0;
            rest += steps;
            const int notches = rest / per;
            rest -= notches * per;
            if (notches == 0)
                return std::nullopt;
            const ParamInfo& pitch = icon::infoOf(id);
            const float now = icon::valueOf(patch, id);
            float moved;
            if (alt)
            {
                // Hors d'une octave juste, le premier cran rejoint la plus proche dans le sens du geste.
                const float octaves = now / 12.0f;
                const float from = notches > 0 ? std::floor(octaves) : std::ceil(octaves);
                moved = 12.0f * (from + static_cast<float>(notches));
            }
            else if (fine)
                moved = std::round((now + 0.01f * static_cast<float>(notches)) * 100.0f) / 100.0f;
            else
            {
                // Hors d'un demi-ton juste, le premier cran rejoint le voisin dans le sens du geste.
                const float from = notches > 0 ? std::floor(now) : std::ceil(now);
                moved = from + static_cast<float>(notches);
            }
            const float next = std::clamp(moved, pitch.min, pitch.max);
            if (next == now)
                return std::nullopt;
            return Change{id, next};
        }
        const bool isTable = id < numOps * param::perOp && id % param::perOp == op::table;
        if (alt && !isTable)
        {
            id = icon::effectTypeOf(id);
            if (id < 0)
                return std::nullopt;
        }
        const ParamInfo& info = icon::infoOf(id);
        const float now = icon::valueOf(patch, id);
        float next = now;
        // Case a crans d'une machine : continue pour le moteur, a crans a l'encodeur.
        const CaseInfo* stepped = nullptr;
        if (param::isSourceCase(id))
            if (const BlockInfo* model = sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)])); model != nullptr)
                if (const CaseInfo* declared = caseAt(*model, id - param::srcCaseFirst); declared != nullptr && declared->steps > 1)
                    stepped = declared;
        if (stepped != nullptr)
        {
            int& rest = rest_[e];
            if ((rest > 0) != (steps > 0))
                rest = 0;
            rest += steps;
            const int notches = rest / notch;
            rest -= notches * notch;
            if (notches == 0)
                return std::nullopt;
            next = caseValue(std::clamp(caseStep(now, stepped->steps) + notches, 0, stepped->steps - 1), stepped->steps);
        }
        else if (!info.continuous || id == param::fxCombNote) // la note du peigne : continue pour une route, un demi-ton par cran a l'encodeur
        {
            int& rest = rest_[e];
            if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
                rest = 0;
            rest += steps;
            const int notches = rest / notch;
            rest -= notches * notch;
            // Pas de cran, ou nombre de pas d'un LFO sans liste (0, sous sa plage) tourne vers le bas.
            if (notches == 0 || (now < info.min && notches < 0))
                return std::nullopt;
            // Une table se choisit par dossier, dans le catalogue, pas par son rang dans la banque.
            if (isTable)
                return turnTable(id, notches, alt, now);
            // Type d'une case d'effet (slice 30) : OFF n'est plus un choix, et un effet
            // deja pose dans une autre case est saute. Butee aux deux bouts.
            if (const int slot = icon::fxCaseOfType(id); slot >= 0)
            {
                std::array<bool, efx::typeCount> taken{};
                for (int c = 0; c < efx::cases; ++c)
                    if (c != slot)
                        taken[static_cast<std::size_t>(std::clamp(static_cast<int>(icon::valueOf(patch, param::ofFx(c, efx::type))), 0, efx::typeCount - 1))] = true;
                int type = static_cast<int>(now);
                const int way = notches > 0 ? 1 : -1;
                for (int left = std::abs(notches); left > 0; --left)
                {
                    int probe = type + way;
                    while (probe > efx::off && probe < efx::typeCount && taken[static_cast<std::size_t>(probe)])
                        probe += way;
                    if (probe <= efx::off || probe >= efx::typeCount)
                        break;
                    type = probe;
                }
                if (type == static_cast<int>(now))
                    return std::nullopt;
                return Change{id, static_cast<float>(type)};
            }
            next = std::clamp(std::round(now) + static_cast<float>(notches), info.min, info.max);
        }
        else if (oneWayFx(id, patch))
        {
            // Case d'un effet a un seul sens : la plage du reglage va de -1 a 1 (FILT,
            // GAIN, LFO), l'effet ne lit que de 0 a 1. La course entiere couvre 0 a 1 et
            // bute a 0 : tourner sous 0 ne creuse plus une valeur negative, invisible et
            // inaudible, qu'il fallait remonter avant d'entendre l'effet. Une valeur
            // negative deja dans un patch repart de 0.
            const double t = static_cast<double>(std::clamp(now, 0.0f, info.max)) / info.max
                           + static_cast<double>(steps) / (course * (fine ? fineDivider : 1));
            next = static_cast<float>(std::clamp(t, 0.0, 1.0)) * info.max;
        }
        else
        {
            const double t = courseOf(info, std::clamp(now, info.min, info.max))
                           + static_cast<double>(steps) / (course * (fine ? fineDivider : 1));
            next = std::clamp(static_cast<float>(atCourse(info, std::clamp(t, 0.0, 1.0))), info.min, info.max);
        }
        if (next == now)
            return std::nullopt;
        return Change{id, next};
    }

    // DEST de la page LFOn (ARBITRAGES.md, slice 32) : un cran tous les
    // `notch` pas, applique a chaque cran. Sans route : le premier cran vers
    // le haut ouvre la premiere route libre avec ce LFO pour source (sa cible
    // de depart est celle d'une route neuve, a profondeur 0). Avec une route :
    // la liste des cibles a plat, module apres module ; sous la premiere,
    // « --- » : la route est liberee. `module` (Ctrl ou Alt) : de module en module.
    std::optional<Facade::Change> Facade::turnLfoDest(int encoder, int lfo, int steps, bool module, const Patch& patch)
    {
        int& rest = rest_[static_cast<std::size_t>(encoder)];
        if ((rest > 0) != (steps > 0)) // demi-tour : le cran entame est abandonne
            rest = 0;
        rest += steps;
        const int notches = rest / notch;
        rest -= notches * notch;
        if (notches == 0)
            return std::nullopt;
        const int route = icon::mainRoute(patch, lfo);
        if (route < 0)
        {
            if (notches < 0)
                return std::nullopt;
            for (int r = 0; r < numRoutes; ++r)
                if (patch.routes[static_cast<std::size_t>(r)].source == source::none)
                    return Change{icon::routeSourceFirst + r, static_cast<float>(source::lfo1 + lfo)};
            return std::nullopt; // les 32 routes sont prises
        }
        if (module)
            return turnRoute(route, notches, false, true, patch);
        std::vector<int> flat;
        for (const auto& ids : icon::offeredDests(patch, route))
            flat.insert(flat.end(), ids.begin(), ids.end());
        if (flat.empty())
            return std::nullopt;
        const int now = patch.routes[static_cast<std::size_t>(route)].dest;
        const auto found = std::find(flat.begin(), flat.end(), now);
        const int index = (found == flat.end() ? 0 : static_cast<int>(found - flat.begin())) + notches;
        if (index < 0)
            return Change{icon::routeSourceFirst + route, static_cast<float>(source::none)};
        const int next = flat[static_cast<std::size_t>(std::min(index, static_cast<int>(flat.size()) - 1))];
        if (next == now)
            return std::nullopt;
        return Change{icon::routeDestFirst + route, static_cast<float>(next)};
    }

    bool Facade::aim()
    {
        if (aim_ != Aim::idle)
            return false;
        for (const int id : page().ids)
            if (icon::isLfoDest(id))
            {
                aim_ = Aim::armed;
                aimLfo_ = id - icon::lfoDestFirst;
                return true;
            }
        return false;
    }

    bool Facade::endAim()
    {
        if (aim_ == Aim::idle)
            return false;
        aim_ = Aim::idle;
        return true;
    }

    std::optional<std::vector<Facade::Change>> Facade::aimAt(int encoder, const Patch& patch)
    {
        if (aim_ != Aim::armed || encoder < 0 || encoder >= 8)
            return std::nullopt;
        const int id = page().ids[static_cast<std::size_t>(encoder)];
        if (id < 0)
            return std::nullopt;
        // La route principale du LFO ; a defaut, la premiere route libre.
        const int main = icon::mainRoute(patch, aimLfo_);
        int route = main;
        for (int r = 0; route < 0 && r < numRoutes; ++r)
            if (patch.routes[static_cast<std::size_t>(r)].source == source::none)
                route = r;
        if (route < 0)
            return std::nullopt; // les 32 routes sont prises
        bool offered = false;
        for (const auto& ids : icon::offeredDests(patch, route))
            offered = offered || std::find(ids.begin(), ids.end(), id) != ids.end();
        if (!offered)
            return std::nullopt;
        std::vector<Change> changes;
        if (main < 0)
            changes.push_back({icon::routeSourceFirst + route, static_cast<float>(source::lfo1 + aimLfo_)});
        // Une route neuve s'ouvre sur op1.level (setRoute) : rien a ecrire si c'est la cible visee.
        if ((main < 0 ? param::ofOp(0, op::level) : patch.routes[static_cast<std::size_t>(route)].dest) != id)
            changes.push_back({icon::routeDestFirst + route, static_cast<float>(id)});
        // Retour a la page du LFO : DEST montre la cible, DEP est sous la main.
        Module& m = modules_[static_cast<std::size_t>(lfo_)];
        for (std::size_t p = 0; p < m.pages.size(); ++p)
            if (std::find(m.pages[p]->ids.begin(), m.pages[p]->ids.end(), icon::lfoDestFirst + aimLfo_) != m.pages[p]->ids.end())
            {
                module_ = lfo_;
                m.shown = static_cast<int>(p);
                zoneLast_[static_cast<std::size_t>(zone())] = module_;
            }
        rest_.fill(0);
        touched_ = -1;
        aim_ = Aim::spent;
        return changes;
    }

    std::optional<Facade::Change> Facade::turnRoute(int route, int notches, bool source, bool module, const Patch& patch)
    {
        const Route& now = patch.routes[static_cast<std::size_t>(route)];
        if (source)
        {
            const int next = std::clamp(now.source + notches, static_cast<int>(source::none), source::count - 1);
            if (next == now.source)
                return std::nullopt;
            return Change{icon::routeSourceFirst + route, static_cast<float>(next)};
        }
        const std::vector<std::vector<int>> groups = icon::offeredDests(patch, route);
        const int count = static_cast<int>(groups.size());
        int group = destGroupOf(now.dest);
        if (group < 0)
            group = 0;
        int next = now.dest;
        if (module)
        {
            // Module voisin qui a un reglage a proposer, son premier reglage.
            const int direction = notches > 0 ? 1 : -1;
            for (int left = std::abs(notches); left > 0; --left)
            {
                int g = group + direction;
                while (g >= 0 && g < count && groups[static_cast<std::size_t>(g)].empty())
                    g += direction;
                if (g < 0 || g >= count)
                    break;
                group = g;
                next = groups[static_cast<std::size_t>(group)].front();
            }
        }
        else
        {
            const std::vector<int>& ids = groups[static_cast<std::size_t>(group)];
            if (ids.empty())
                return std::nullopt;
            // Une destination lue du fichier et non proposee : le premier
            // cran rejoint le reglage propose voisin, dans le sens du geste.
            const auto at = std::lower_bound(ids.begin(), ids.end(), now.dest);
            int index = static_cast<int>(at - ids.begin());
            const bool listed = at != ids.end() && *at == now.dest;
            index += listed || notches < 0 ? notches : notches - 1;
            next = ids[static_cast<std::size_t>(std::clamp(index, 0, static_cast<int>(ids.size()) - 1))];
        }
        if (next == now.dest)
            return std::nullopt;
        return Change{icon::routeDestFirst + route, static_cast<float>(next)};
    }

    std::optional<Facade::Change> Facade::turnTable(int id, int notches, bool folder, float now)
    {
        auto& bank = tableBank();
        const std::string current(bank.name(static_cast<int>(now)));
        // Un fichier refuse sort du catalogue : le tour suivant le saute.
        for (;;)
        {
            const auto name = folder ? catalog_.stepFolder(current, notches) : catalog_.step(current, notches);
            if (!name)
                return std::nullopt;
            if (bank.find(*name) < 0 && bank.full())
                return std::nullopt; // rien a retirer pour l'instant : la table reste
            try
            {
                const auto next = static_cast<float>(bank.resolve(*name, catalog_.folder()));
                if (next == now)
                    return std::nullopt;
                return Change{id, next};
            }
            catch (const TableError&)
            {
                catalog_.reject(*name);
            }
        }
    }
}

#include "app/ProjectStore.h"

namespace misstrack::projectStore
{

namespace
{
    constexpr int formatVersion = 1;
    constexpr const char* emptyCase = "--";

    juce::File lastFile() { return folder().getChildFile ("last-project.txt"); }

    template <typename Values>
    juce::var list (const Values& values)
    {
        juce::Array<juce::var> out;
        for (const int v : values)
            out.add (v);
        return out;
    }

    /** Remplit `values` depuis une liste JSON. Une liste plus courte vient d'une version
        d'avant (moins de parametres, moins de reglages) : ce qui manque garde sa valeur. */
    template <typename Values>
    bool read (const juce::var& source, Values& values)
    {
        const auto* items = source.getArray();
        if (items == nullptr || items->size() > (int) values.size())
            return false;
        for (int i = 0; i < items->size(); ++i)
            values[(std::size_t) i] = (int) (*items)[i];
        return true;
    }
}

juce::File folder()
{
    // Sur le Mac, JUCE rend `~/Library` : le dossier des donnees d'application est un cran dessous.
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("mr-trackz");
}

juce::File file (int number)
{
    return folder().getChildFile ("project-" + juce::String (number + 1) + ".json");
}

bool save (int number, const ProjectData& data)
{
    juce::Array<juce::var> scenes;
    for (const auto& scene : data.bank) // une scene : une valeur en pas bruts par parametre, null sans verrou
    {
        juce::Array<juce::var> locks;
        for (std::size_t i = 0; i < scene.raw.size(); ++i)
            locks.add (scene.locked[i] ? juce::var (scene.raw[i]) : juce::var());
        scenes.add (locks);
    }

    juce::Array<juce::var> starts; // une scene : le depart de chaque verrou, null sans depart (SPEC.md, « Slice 14 »)
    for (const auto& scene : data.bank)
    {
        juce::Array<juce::var> values;
        for (std::size_t i = 0; i < scene.start.size(); ++i)
            values.add (scene.locked[i] && scene.started[i] ? juce::var (scene.start[i]) : juce::var());
        starts.add (values);
    }

    juce::Array<juce::var> templates; // une scene : ses 8 cases, par nom de parametre, "--" pour une case vide
    for (const auto& scene : data.bank)
    {
        juce::Array<juce::var> names;
        for (const int c : scene.cases)
            names.add (c == param::none ? emptyCase : param::names[(std::size_t) c]);
        templates.add (names);
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("version", formatVersion);
    root->setProperty ("slots", list (data.slots)); // rang de la scene en A et en B, -1 : vide
    root->setProperty ("settings", list (data.settings));
    root->setProperty ("current", list (data.current));
    root->setProperty ("scenes", scenes);
    root->setProperty ("starts", starts);
    root->setProperty ("cases", templates);

    const auto target = file (number);
    return target.getParentDirectory().createDirectory().wasOk()
        && target.replaceWithText (juce::JSON::toString (juce::var (root)));
}

bool load (int number, ProjectData& data)
{
    const auto source = file (number);
    if (! source.existsAsFile())
        return false;
    const auto root = juce::JSON::parse (source);
    if ((int) root.getProperty ("version", 0) != formatVersion)
        return false;

    ProjectData read_;
    for (int i = 0; i < param::count; ++i) // valeurs courantes absentes d'un projet d'avant : au neutre
        read_.current[(std::size_t) i] = param::neutral (i);
    const auto* scenes = root.getProperty ("scenes", {}).getArray();
    if (scenes == nullptr || scenes->size() > (int) read_.bank.size() // 16 scenes avant la 4.F : les autres restent vierges
        || ! read (root.getProperty ("slots", {}), read_.slots)
        || ! read (root.getProperty ("settings", {}), read_.settings)
        || ! read (root.getProperty ("current", {}), read_.current))
        return false;

    for (std::size_t s = 0; s < (std::size_t) scenes->size(); ++s)
    {
        const auto* locks = (*scenes)[(int) s].getArray();
        if (locks == nullptr || locks->size() > (int) read_.bank[s].raw.size())
            return false;
        for (std::size_t i = 0; i < (std::size_t) locks->size(); ++i) // 8 verrous avant la 10.D : les autres parametres restent sans verrou
        {
            const auto& value = (*locks)[(int) i];
            read_.bank[s].locked[i] = ! value.isVoid();
            read_.bank[s].raw[i] = value.isVoid() ? 0 : (int) value;
        }
    }
    // Departs : absents d'un projet d'avant la slice 14, qui joue alors sans depart.
    // Un depart n'existe jamais sans son arrivee : sans verrou, il est ignore.
    if (const auto* starts = root.getProperty ("starts", {}).getArray())
    {
        if (starts->size() > scenes->size())
            return false;
        for (std::size_t s = 0; s < (std::size_t) starts->size(); ++s)
        {
            const auto* values = (*starts)[(int) s].getArray();
            if (values == nullptr || values->size() > (int) read_.bank[s].start.size())
                return false;
            for (std::size_t i = 0; i < (std::size_t) values->size(); ++i)
            {
                const auto& value = (*values)[(int) i];
                read_.bank[s].started[i] = ! value.isVoid() && read_.bank[s].locked[i];
                read_.bank[s].start[i] = read_.bank[s].started[i] ? (int) value : 0;
            }
        }
    }
    // Gabarits : absents d'un projet d'avant la slice 10, qui garde alors le gabarit par defaut.
    // Un nom inconnu devient une case vide.
    if (const auto* templates = root.getProperty ("cases", {}).getArray())
    {
        if (templates->size() != scenes->size())
            return false;
        for (std::size_t s = 0; s < (std::size_t) templates->size(); ++s)
        {
            const auto* names = (*templates)[(int) s].getArray();
            if (names == nullptr || names->size() != param::cases)
                return false;
            for (int i = 0; i < param::cases; ++i)
            {
                const auto name = (*names)[i].toString();
                int found = param::none;
                for (int p = 0; p < param::count; ++p)
                    if (name == param::names[(std::size_t) p])
                        found = p;
                read_.bank[s].cases[(std::size_t) i] = (std::int8_t) found;
            }
        }
    }
    else
    {
        for (std::size_t s = 0; s < (std::size_t) scenes->size(); ++s) // projet d'avant la slice 10 : les 8 cases de l'epoque, pour que ses verrous jouent
            read_.bank[s].cases = param::legacyCases;
    }
    data = read_;
    return true;
}

int last()
{
    const auto text = lastFile().loadFileAsString().trim();
    return text.isEmpty() ? -1 : text.getIntValue() - 1;
}

void setLast (int number)
{
    if (lastFile().getParentDirectory().createDirectory().wasOk())
        lastFile().replaceWithText (juce::String (number + 1));
}

} // namespace misstrack::projectStore

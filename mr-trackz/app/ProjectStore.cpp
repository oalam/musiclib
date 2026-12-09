#include "app/ProjectStore.h"

namespace mrtrackz::projectStore
{

namespace
{
    constexpr int formatVersion = 1;
    constexpr const char* emptyCase = "--";

    juce::File folder()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("mr-trackz");
    }

    juce::File lastFile() { return folder().getChildFile ("last-project.txt"); }

    template <typename Values>
    juce::var list (const Values& values)
    {
        juce::Array<juce::var> out;
        for (const int v : values)
            out.add (v);
        return out;
    }

    /** Remplit `values` depuis une liste JSON de la meme longueur. */
    template <typename Values>
    bool read (const juce::var& source, Values& values)
    {
        const auto* items = source.getArray();
        if (items == nullptr || items->size() != (int) values.size())
            return false;
        for (std::size_t i = 0; i < values.size(); ++i)
            values[i] = (int) (*items)[(int) i];
        return true;
    }
}

juce::File file (int number)
{
    return folder().getChildFile ("project-" + juce::String (number + 1) + ".json");
}

bool save (int number, const ProjectData& data)
{
    juce::Array<juce::var> scenes;
    for (const auto& scene : data.bank) // une scene : 8 valeurs en pas bruts, null sans verrou
    {
        juce::Array<juce::var> locks;
        for (std::size_t i = 0; i < scene.raw.size(); ++i)
            locks.add (scene.locked[i] ? juce::var (scene.raw[i]) : juce::var());
        scenes.add (locks);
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
    const auto* scenes = root.getProperty ("scenes", {}).getArray();
    if (scenes == nullptr || scenes->size() != (int) read_.bank.size()
        || ! read (root.getProperty ("slots", {}), read_.slots)
        || ! read (root.getProperty ("settings", {}), read_.settings)
        || ! read (root.getProperty ("current", {}), read_.current))
        return false;

    for (std::size_t s = 0; s < read_.bank.size(); ++s)
    {
        const auto* locks = (*scenes)[(int) s].getArray();
        if (locks == nullptr || locks->size() != (int) read_.bank[s].raw.size())
            return false;
        for (std::size_t i = 0; i < read_.bank[s].raw.size(); ++i)
        {
            const auto& value = (*locks)[(int) i];
            read_.bank[s].locked[i] = ! value.isVoid();
            read_.bank[s].raw[i] = value.isVoid() ? 0 : (int) value;
        }
    }
    // Gabarits : absents d'un projet d'avant la slice 10, qui garde alors le gabarit par defaut.
    // Un nom inconnu devient une case vide.
    if (const auto* templates = root.getProperty ("cases", {}).getArray())
    {
        if (templates->size() != (int) read_.bank.size())
            return false;
        for (std::size_t s = 0; s < read_.bank.size(); ++s)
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

} // namespace mrtrackz::projectStore

#include "data/FolderList.h"

namespace mrsoundz
{

namespace
{
    juce::PropertiesFile::Options options()
    {
        juce::PropertiesFile::Options o;
        o.millisecondsBeforeSaving = -1;   // ecriture explicite a chaque changement
        return o;
    }
}

juce::File FolderList::defaultSettingsFile()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile ("mr-soundz").getChildFile ("folders.settings");
}

FolderList::FolderList() : FolderList (defaultSettingsFile()) {}

FolderList::FolderList (const juce::File& settingsFile)
    : properties (settingsFile, options())
{
    juce::StringArray paths;
    paths.addLines (properties.getValue ("folders"));
    for (const auto& path : paths)
        if (juce::File::isAbsolutePath (path))
            list.addIfNotAlreadyThere (juce::File (path));

    const auto saved = properties.getValue ("current");
    if (juce::File::isAbsolutePath (saved) && list.contains (juce::File (saved)))
        currentFolder = juce::File (saved);
}

bool FolderList::add (const juce::File& folder)
{
    if (folder == juce::File() || list.contains (folder))
        return false;

    list.add (folder);
    save();
    return true;
}

void FolderList::remove (const juce::File& folder)
{
    list.removeAllInstancesOf (folder);
    if (currentFolder == folder)
        currentFolder = juce::File();
    save();
}

void FolderList::setCurrent (const juce::File& folder)
{
    currentFolder = list.contains (folder) ? folder : juce::File();
    save();
}

void FolderList::save()
{
    juce::StringArray paths;
    for (const auto& folder : list)
        paths.add (folder.getFullPathName());

    properties.setValue ("folders", paths.joinIntoString ("\n"));
    properties.setValue ("current", currentFolder.getFullPathName());
    properties.save();
}

} // namespace mrsoundz

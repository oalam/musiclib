#include "data/FolderSource.h"

#include <algorithm>
#include <map>

namespace mrsoundz::FolderSource
{

bool isAudioFile (const juce::File& file)
{
    static const juce::StringArray extensions { ".wav", ".aif", ".aiff", ".flac", ".ogg", ".mp3", ".m4a" };
    return ! file.getFileName().startsWithChar ('.')
           && extensions.contains (file.getFileExtension().toLowerCase());
}

std::vector<Cell> scanFolders (const juce::File& root)
{
    std::map<juce::String, int> counts;
    if (root.isDirectory())
    {
        for (const auto& item : juce::RangedDirectoryIterator (root, true, "*", juce::File::findFiles))
        {
            const auto file = item.getFile();
            if (isAudioFile (file))
                ++counts[file.getParentDirectory().getRelativePathFrom (root).replaceCharacter ('\\', '/')];
        }
    }

    std::vector<Cell> cells;
    for (const auto& [folder, count] : counts)
    {
        Cell cell;
        cell.folder = folder == "." ? juce::String() : folder;
        cell.candidates = count;
        cells.push_back (cell);
    }

    std::sort (cells.begin(), cells.end(),
               [] (const Cell& a, const Cell& b) { return a.folder.compareNatural (b.folder) < 0; });
    return cells;
}

std::vector<Entry> listFiles (const juce::File& directory)
{
    std::vector<Entry> entries;
    if (! directory.isDirectory())
        return entries;

    for (const auto& file : directory.findChildFiles (juce::File::findFiles, false))
    {
        if (! isAudioFile (file))
            continue;

        Entry entry;
        entry.source = file.getFullPathName();
        entry.name = file.getFileNameWithoutExtension();
        entry.selected = true;
        entries.push_back (entry);
    }

    std::sort (entries.begin(), entries.end(),
               [] (const Entry& a, const Entry& b) { return a.name.compareNatural (b.name) < 0; });
    return entries;
}

} // namespace mrsoundz::FolderSource

#include "host/PatchBrowser.h"

#include <algorithm>
#include <system_error>
#include <vector>

namespace misstables::host
{
    namespace
    {
        namespace fs = std::filesystem;

        // Fichiers de patch d'un dossier, tries par nom. Un dossier illisible rend une liste vide.
        std::vector<fs::path> patchesIn(const fs::path& folder)
        {
            std::vector<fs::path> files;
            std::error_code error;
            for (fs::directory_iterator it(folder, error), end; ! error && it != end; it.increment(error))
                if (it->is_regular_file(error) && it->path().extension() == ".json")
                    files.push_back(it->path());
            std::sort(files.begin(), files.end());
            return files;
        }

        // Rang voisin de `index` dans une liste de `size` elements, en boucle.
        std::size_t wrap(std::size_t index, int direction, std::size_t size)
        {
            const auto n = static_cast<long long>(size);
            const long long step = direction >= 0 ? 1 : -1;
            return static_cast<std::size_t>(((static_cast<long long>(index) + step) % n + n) % n);
        }
    }

    std::optional<fs::path> siblingPatch(const fs::path& current, int direction)
    {
        const auto files = patchesIn(current.parent_path());
        const auto here = std::find(files.begin(), files.end(), current);
        if (here == files.end() || files.size() < 2)
            return std::nullopt;
        return files[wrap(static_cast<std::size_t>(here - files.begin()), direction, files.size())];
    }

    std::optional<fs::path> siblingFolder(const fs::path& current, int direction)
    {
        const fs::path folder = current.parent_path();
        std::vector<fs::path> folders;
        std::error_code error;
        for (fs::directory_iterator it(folder.parent_path(), error), end; ! error && it != end; it.increment(error))
            if (it->is_directory(error) && (it->path() == folder || ! patchesIn(it->path()).empty()))
                folders.push_back(it->path());
        std::sort(folders.begin(), folders.end());
        const auto here = std::find(folders.begin(), folders.end(), folder);
        if (here == folders.end() || folders.size() < 2)
            return std::nullopt;
        const auto files = patchesIn(folders[wrap(static_cast<std::size_t>(here - folders.begin()), direction, folders.size())]);
        if (files.empty())
            return std::nullopt;
        return files.front();
    }
}

#include "host/PatchBrowser.h"

#include <algorithm>
#include <cctype>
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

    std::optional<fs::path> siblingFolder(const fs::path& current, int direction, std::string_view skip)
    {
        const fs::path folder = current.parent_path();
        std::vector<fs::path> folders;
        std::error_code error;
        for (fs::directory_iterator it(folder.parent_path(), error), end; ! error && it != end; it.increment(error))
            if (it->is_directory(error)
                && (it->path() == folder || (it->path().filename() != skip && ! patchesIn(it->path()).empty())))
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

    PatchList listPatches(const fs::path& current)
    {
        PatchList list;
        list.family = current.parent_path().filename().string();
        const auto files = patchesIn(current.parent_path());
        for (std::size_t i = 0; i < files.size(); ++i)
        {
            list.names.push_back(files[i].stem().string());
            if (files[i] == current)
                list.current = static_cast<int>(i);
        }
        return list;
    }

    namespace
    {
        // La police n'a que des capitales : le reste devient une espace.
        std::string printable(std::string_view s, std::size_t most)
        {
            std::string out;
            for (const char c : s.substr(0, most))
            {
                const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                out += screen::Screen::hasGlyph(upper) ? upper : ' ';
            }
            return out;
        }
    }

    void drawPatchList(screen::Screen& screen, const PatchList& list, int part)
    {
        constexpr int banner = 10, rowHeight = 9, rows = (screen::Screen::height - banner) / rowHeight;
        const int width = screen.columns();
        const auto most = static_cast<std::size_t>((width - 4) / (screen::Screen::glyphWidth + 1));
        const int count = static_cast<int>(list.names.size());

        screen.fill(0, 0, width, banner - 1);
        screen.text(2, 1, "P" + std::to_string(part + 1) + " " + printable(list.family, most / 2), 1, false);
        const std::string rank = std::to_string(list.current + 1) + "/" + std::to_string(count);
        screen.text(width - 2 - screen::Screen::textWidth(rank), 1, rank, 1, false);

        // Fenetre de `rows` lignes, le patch courant au milieu quand la liste depasse.
        const int first = std::clamp(list.current - rows / 2, 0, std::max(0, count - rows));
        for (int row = 0; row < rows && first + row < count; ++row)
        {
            const int y = banner + row * rowHeight;
            const bool here = first + row == list.current;
            if (here)
                screen.fill(0, y, width, rowHeight);
            screen.text(2, y + 1, printable(list.names[static_cast<std::size_t>(first + row)], most), 1, ! here);
        }
    }
}

#include "host/TableCatalog.h"

#include "engine/Wavetable.h"

#include <algorithm>
#include <map>

namespace misstables::host
{
    namespace
    {
        namespace fs = std::filesystem;

        bool hidden(const fs::path& part)
        {
            const std::string text = part.string();
            return !text.empty() && (text.front() == '_' || text.front() == '.');
        }

        // Les fichiers .wav de `root`, ranges par dossier relatif.
        void collect(const fs::path& root, bool skipTiers, std::map<std::string, std::set<std::string>>& byFolder)
        {
            std::error_code error;
            if (!fs::is_directory(root, error))
                return;
            for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, error), end;
                 !error && it != end; it.increment(error))
            {
                const fs::path relative = it->path().lexically_relative(root);
                const bool tiers = skipTiers && it.depth() == 0 && relative.filename() == "tiers";
                if (it->is_directory(error))
                {
                    if (tiers || hidden(relative.filename()))
                        it.disable_recursion_pending();
                    continue;
                }
                if (hidden(relative.filename()) || relative.extension() != ".wav")
                    continue;
                const std::string folder = relative.parent_path().generic_string();
                const std::string stem = relative.stem().string();
                byFolder[folder].insert(folder.empty() ? stem : folder + "/" + stem);
            }
        }
    }

    TableCatalog::TableCatalog() { scan({}); }

    void TableCatalog::scan(const std::filesystem::path& tables)
    {
        if (!groups_.empty() && tables == folder_)
            return;
        folder_ = tables;
        rejected_.clear();
        groups_.clear();
        Group factory{"usine", {}};
        for (int i = 0; i < factoryTableCount(); ++i)
            factory.names.emplace_back(factoryTableName(i));
        std::map<std::string, std::set<std::string>> byFolder;
        if (!tables.empty())
        {
            collect(tables, true, byFolder);
            collect(tables / "tiers", false, byFolder);
        }
        const auto isFactory = [&factory](const std::string& name)
        {
            return std::find(factory.names.begin(), factory.names.end(), name) != factory.names.end();
        };
        groups_.push_back(factory);
        for (const auto& [folder, names] : byFolder)
        {
            Group group{folder, {}};
            for (const auto& name : names)
                if (!isFactory(name))
                    group.names.push_back(name);
            if (!group.names.empty())
                groups_.push_back(std::move(group));
        }
    }

    std::pair<int, int> TableCatalog::locate(std::string_view name) const
    {
        for (std::size_t g = 0; g < groups_.size(); ++g)
        {
            const auto& names = groups_[g].names;
            const auto at = std::find(names.begin(), names.end(), name);
            if (at != names.end())
                return {static_cast<int>(g), static_cast<int>(at - names.begin())};
        }
        return {0, -1};
    }

    std::string_view TableCatalog::groupOf(std::string_view name) const
    {
        const auto [group, rank] = locate(name);
        return rank < 0 ? std::string_view{} : std::string_view(groups_[static_cast<std::size_t>(group)].folder);
    }

    std::optional<std::string> TableCatalog::step(std::string_view current, int notches) const
    {
        const auto [group, rank] = locate(current);
        const auto& names = groups_[static_cast<std::size_t>(group)].names;
        if (rank < 0) // hors catalogue : la premiere table d'usine
            return names.front();
        const int direction = notches > 0 ? 1 : -1;
        int left = std::abs(notches), found = rank;
        for (int i = rank + direction; left > 0 && i >= 0 && i < static_cast<int>(names.size()); i += direction)
        {
            if (refused(names[static_cast<std::size_t>(i)]))
                continue;
            found = i;
            --left;
        }
        if (found == rank)
            return std::nullopt;
        return names[static_cast<std::size_t>(found)];
    }

    std::optional<std::string> TableCatalog::stepFolder(std::string_view current, int direction) const
    {
        const int from = locate(current).first;
        const int way = direction > 0 ? 1 : -1;
        for (int g = from + way; g >= 0 && g < groupCount(); g += way)
            for (const auto& name : groups_[static_cast<std::size_t>(g)].names)
                if (!refused(name))
                    return name;
        return std::nullopt;
    }
}

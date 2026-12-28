#include "host/Session.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <system_error>

namespace misstables::host
{
    namespace
    {
        std::string readText(const std::filesystem::path& file)
        {
            std::ifstream in(file, std::ios::binary);
            return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        }

        std::string trimmed(std::string text)
        {
            const auto space = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
            while (!text.empty() && space(static_cast<unsigned char>(text.back())))
                text.pop_back();
            std::size_t first = 0;
            while (first < text.size() && space(static_cast<unsigned char>(text[first])))
                ++first;
            return text.substr(first);
        }
    }

    Session parseSession(std::string_view json) noexcept
    {
        Session session;
        try
        {
            const auto root = nlohmann::json::parse(json, nullptr, false);
            if (!root.is_object())
                return session;
            if (root.contains("gain") && root["gain"].is_number())
                session.gainDb = std::clamp(root["gain"].get<float>(), 0.0f, maxGainDb);
            if (!root.contains("parts") || !root["parts"].is_array())
                return session;
            const auto& parts = root["parts"];
            for (std::size_t p = 0; p < session.parts.size() && p < parts.size(); ++p)
            {
                const auto& from = parts[p];
                if (!from.is_object())
                    continue;
                SessionPart& to = session.parts[p];
                if (from.contains("patch") && from["patch"].is_string())
                    to.patch = from["patch"].get<std::string>();
                if (from.contains("channel") && from["channel"].is_number_integer())
                    to.channel = validChannel(from["channel"].get<int>(), to.channel);
                if (from.contains("level") && from["level"].is_number())
                    to.level = std::clamp(from["level"].get<float>(), 0.0f, 1.0f);
                if (from.contains("pan") && from["pan"].is_number())
                    to.pan = std::clamp(from["pan"].get<float>(), -1.0f, 1.0f);
            }
        }
        catch (const nlohmann::json::exception&)
        {
            return Session{};
        }
        catch (const std::bad_alloc&)
        {
            return Session{};
        }
        return session;
    }

    std::string sessionJson(const Session& session)
    {
        auto parts = nlohmann::ordered_json::array();
        for (const SessionPart& part : session.parts)
        {
            nlohmann::ordered_json one;
            one["patch"] = part.patch;
            one["channel"] = part.channel;
            one["level"] = part.level;
            one["pan"] = part.pan;
            parts.push_back(std::move(one));
        }
        nlohmann::ordered_json root;
        root["parts"] = std::move(parts);
        root["gain"] = session.gainDb;
        return root.dump(2) + "\n";
    }

    Session loadSession(const std::filesystem::path& folder) noexcept
    {
        try
        {
            std::error_code ignored;
            if (std::filesystem::is_regular_file(folder / sessionFileName, ignored))
                return parseSession(readText(folder / sessionFileName));
            Session session;
            if (std::filesystem::is_regular_file(folder / legacyFileName, ignored))
                session.parts[0].patch = trimmed(readText(folder / legacyFileName));
            return session;
        }
        catch (const std::exception&)
        {
            return Session{};
        }
    }

    bool saveSession(const std::filesystem::path& folder, const Session& session) noexcept
    {
        try
        {
            std::error_code error;
            std::filesystem::create_directories(folder, error);
            const auto target = folder / sessionFileName;
            auto beside = target;
            beside += ".tmp";
            {
                std::ofstream out(beside, std::ios::binary | std::ios::trunc);
                out << sessionJson(session);
                if (!out.flush())
                    return false;
            }
            std::filesystem::rename(beside, target, error);
            return !error;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }
}

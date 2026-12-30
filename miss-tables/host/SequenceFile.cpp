#include "host/SequenceFile.h"

#include "engine/Params.h"

#include <nlohmann/json.hpp>

#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

namespace misstables::host::seq
{
    namespace
    {
        using json = nlohmann::json;
        using ordered = nlohmann::ordered_json;

        // Refus de lecture : le message dit ou.
        struct Refusal : std::runtime_error
        {
            using std::runtime_error::runtime_error;
        };

        std::string trackName(int track)
        {
            return track < dtTracks ? std::to_string(track + 1) : "part" + std::to_string(track - dtTracks + 1);
        }

        // Entier ecrit en chiffres seuls, de `low` a `high` ; -1 sinon.
        int number(std::string_view text, int low, int high) noexcept
        {
            int value = 0;
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            const bool plain = error == std::errc{} && end == text.data() + text.size() && !text.empty() && text.front() != '-' && text.front() != '+'
                               && (text.size() == 1 || text.front() != '0');
            return plain && value >= low && value <= high ? value : -1;
        }

        int trackOf(std::string_view name) noexcept
        {
            if (name.starts_with("part"))
            {
                const int part = number(name.substr(4), 1, numParts);
                return part < 0 ? -1 : dtTracks + part - 1;
            }
            const int track = number(name, 1, dtTracks);
            return track < 0 ? -1 : track - 1;
        }

        int integer(const json& value, int low, int high, const std::string& where)
        {
            if (!value.is_number_integer() || value.get<long long>() < low || value.get<long long>() > high)
                throw Refusal(where + ": integer from " + std::to_string(low) + " to " + std::to_string(high) + " expected");
            return value.get<int>();
        }

        // Verrou lu : rang du reglage et valeur, en unites du patch.
        using Lock = std::pair<int, float>;

        // `locks` d'un pas (33.D) : { "<nom du reglage>": valeur }. Nom
        // inconnu, reglage non verrouillable, valeur hors plage ou entre deux
        // crans : refus.
        // `part` faux (33.G) : track de la DT2, { "cc<numero>": valeur }, de 0 a 127.
        std::vector<Lock> readLocks(const json& node, const std::string& where, bool part)
        {
            if (!node.is_object())
                throw Refusal(where + ": object expected");
            std::vector<Lock> locks;
            for (const auto& [name, value] : node.items())
            {
                if (!part)
                {
                    const int cc = name.starts_with("cc") ? number(std::string_view(name).substr(2), 0, 127) : -1;
                    if (cc < 0)
                        throw Refusal(where + ": \"" + name + "\": \"cc0\" to \"cc127\" expected on a DT2 track");
                    locks.emplace_back(cc, static_cast<float>(integer(value, 0, 127, where + "." + name)));
                    continue;
                }
                const int id = findParam(name);
                if (id < 0 || !lockable(id))
                    throw Refusal(where + ": \"" + name + "\" cannot be locked");
                const ParamInfo& info = paramTable()[static_cast<std::size_t>(id)];
                if (!value.is_number() || value.get<double>() < static_cast<double>(info.min) || value.get<double>() > static_cast<double>(info.max))
                    throw Refusal(where + "." + name + ": number from " + std::to_string(info.min) + " to " + std::to_string(info.max) + " expected");
                if (!info.continuous && std::floor(value.get<double>()) != value.get<double>())
                    throw Refusal(where + "." + name + ": whole number expected");
                locks.emplace_back(id, value.get<float>());
            }
            return locks;
        }

        // Le flottant sous son ecriture la plus courte qui le relit a
        // l'identique : 0.42 et non 0.41999998688697815.
        double shortest(float value)
        {
            char text[32];
            for (int digits = 6; digits <= 9; ++digits)
            {
                std::snprintf(text, sizeof text, "%.*g", digits, static_cast<double>(value));
                if (std::strtof(text, nullptr) == value)
                    break;
            }
            return std::strtod(text, nullptr);
        }

        Step readStep(const json& node, const std::string& where, std::vector<Lock>& locks, bool part)
        {
            if (!node.is_object())
                throw Refusal(where + ": object expected");
            Step step;
            bool notes = false;
            for (const auto& [key, value] : node.items())
            {
                if (key == "notes")
                {
                    if (!value.is_array() || value.empty() || value.size() > static_cast<std::size_t>(maxNotes))
                        throw Refusal(where + ".notes: 1 to " + std::to_string(maxNotes) + " notes expected");
                    for (const auto& note : value)
                        step.notes[step.count++] = static_cast<std::uint8_t>(integer(note, 0, 127, where + ".notes"));
                    notes = true;
                }
                else if (key == "vel")
                    step.velocity = static_cast<std::uint8_t>(integer(value, 1, 127, where + ".vel"));
                else if (key == "at")
                    step.pressure = static_cast<std::uint8_t>(integer(value, 0, 127, where + ".at"));
                else if (key == "len")
                {
                    if (!value.is_number() || value.get<double>() < static_cast<double>(minLength) || value.get<double>() > static_cast<double>(maxLength))
                        throw Refusal(where + ".len: number from 0.0625 to 128 expected");
                    step.length = value.get<float>();
                }
                else if (key == "locks")
                    locks = readLocks(value, where + ".locks", part);
                else
                    throw Refusal(where + ": unknown key \"" + key + "\"");
            }
            if (!notes)
                throw Refusal(where + ": \"notes\" missing");
            return step;
        }

        // `part` : la sequence d'une partie du synthe, la seule a porter des verrous (33.D).
        Sequence readSequence(const json& node, const std::string& where, bool part)
        {
            if (!node.is_object())
                throw Refusal(where + ": object expected");
            Sequence sequence;
            if (node.contains("length"))
                sequence.length = integer(node["length"], 1, maxSteps, where + ".length");
            for (const auto& [key, value] : node.items())
            {
                if (key == "length")
                    continue;
                if (key != "steps")
                    throw Refusal(where + ": unknown key \"" + key + "\"");
                if (!value.is_object())
                    throw Refusal(where + ".steps: object expected");
                for (const auto& [rank, step] : value.items())
                {
                    const int index = number(rank, 1, sequence.length);
                    if (index < 0)
                        throw Refusal(where + ".steps: step \"" + rank + "\" out of 1 to " + std::to_string(sequence.length));
                    std::vector<Lock> locks;
                    sequence.steps[static_cast<std::size_t>(index - 1)] = readStep(step, where + ".steps." + rank, locks, part);
                    for (const auto& [id, locked] : locks)
                        if (!setLock(sequence, index - 1, id, locked))
                            throw Refusal(where + ".steps." + rank + ".locks: more than " + std::to_string(maxLocks) + " locked parameters in the sequence");
                }
            }
            return sequence;
        }

        ordered writeStep(const Sequence& sequence, const Step& step, bool part)
        {
            ordered node;
            auto notes = ordered::array();
            for (int n = 0; n < step.count && n < maxNotes; ++n)
                notes.push_back(static_cast<int>(step.notes[static_cast<std::size_t>(n)]));
            node["notes"] = notes;
            node["vel"] = static_cast<int>(step.velocity);
            node["len"] = std::round(static_cast<double>(step.length) * 10000.0) / 10000.0; // sans les decimales du flottant
            node["at"] = static_cast<int>(step.pressure);
            auto locks = ordered::object();
            for (int slot = 0; slot < maxLocks; ++slot)
            {
                const int id = sequence.lockParams[static_cast<std::size_t>(slot)];
                if ((step.locked >> slot & 1u) == 0 || id < 0)
                    continue;
                if (!part)
                    locks["cc" + std::to_string(id)] = static_cast<int>(step.locks[static_cast<std::size_t>(slot)] + 0.5f);
                else if (id < static_cast<int>(paramTable().size()))
                    locks[paramTable()[static_cast<std::size_t>(id)].name] = shortest(step.locks[static_cast<std::size_t>(slot)]);
            }
            if (!locks.empty())
                node["locks"] = locks; // un pas sans verrou s'ecrit comme avant la 33.D
            return node;
        }
    }

    bool validPattern(std::string_view name) noexcept
    {
        return name.size() == 3 && name[0] >= 'A' && name[0] <= 'H'
               && ((name[1] == '0' && name[2] >= '1' && name[2] <= '9') || (name[1] == '1' && name[2] >= '0' && name[2] <= '6'));
    }

    std::string parseBank(std::string_view text, Bank& out)
    {
        try
        {
            const auto root = json::parse(text);
            if (!root.is_object())
                throw Refusal("root: object expected");
            if (!root.contains("version") || !root["version"].is_number_integer() || root["version"].get<long long>() != fileVersion)
                throw Refusal("version: " + std::to_string(fileVersion) + " expected");
            Bank bank;
            for (const auto& [key, patterns] : root.items())
            {
                if (key == "version")
                    continue;
                if (key != "patterns")
                    throw Refusal("root: unknown key \"" + key + "\"");
                if (!patterns.is_object())
                    throw Refusal("patterns: object expected");
                for (const auto& [name, pattern] : patterns.items())
                {
                    if (!validPattern(name))
                        throw Refusal("patterns: \"" + name + "\" is not a pattern (A01 to H16)");
                    if (!pattern.is_object())
                        throw Refusal(name + ": object expected");
                    Set& set = bank[name];
                    for (const auto& [field, tracksNode] : pattern.items())
                    {
                        if (field != "tracks")
                            throw Refusal(name + ": unknown key \"" + field + "\"");
                        if (!tracksNode.is_object())
                            throw Refusal(name + ".tracks: object expected");
                        for (const auto& [track, sequence] : tracksNode.items())
                        {
                            const int index = trackOf(track);
                            if (index < 0)
                                throw Refusal(name + ".tracks: \"" + track + "\" is not a track (1 to 16, part1, part2)");
                            set[static_cast<std::size_t>(index)] = readSequence(sequence, name + "." + track, index >= dtTracks);
                        }
                    }
                }
            }
            out = std::move(bank);
            return {};
        }
        catch (const Refusal& refusal)
        {
            return refusal.what();
        }
        catch (const json::exception& error)
        {
            return std::string("JSON: ") + error.what();
        }
    }

    std::string bankJson(const Bank& bank)
    {
        const Sequence blank;
        auto patterns = ordered::object();
        for (const auto& [name, set] : bank)
        {
            auto tracksNode = ordered::object();
            for (int track = 0; track < tracks; ++track)
            {
                const Sequence& sequence = set[static_cast<std::size_t>(track)];
                if (sequence == blank)
                    continue;
                auto steps = ordered::object();
                for (int i = 0; i < sequence.length && i < maxSteps; ++i)
                    if (sequence.steps[static_cast<std::size_t>(i)].trig())
                        steps[std::to_string(i + 1)] = writeStep(sequence, sequence.steps[static_cast<std::size_t>(i)], track >= dtTracks);
                ordered node;
                node["length"] = sequence.length;
                node["steps"] = steps;
                tracksNode[trackName(track)] = node;
            }
            ordered pattern;
            pattern["tracks"] = tracksNode;
            patterns[name] = pattern;
        }
        ordered root;
        root["version"] = fileVersion;
        root["patterns"] = patterns;
        return root.dump(2) + "\n";
    }

    std::string loadBank(const std::filesystem::path& file, Bank& out)
    {
        std::error_code ignored;
        if (!std::filesystem::is_regular_file(file, ignored))
        {
            out.clear();
            return {};
        }
        std::ifstream in(file, std::ios::binary);
        if (!in)
            return file.filename().string() + ": cannot read";
        const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        return parseBank(text, out);
    }

    bool saveBank(const std::filesystem::path& file, const Bank& bank) noexcept
    {
        try
        {
            auto beside = file;
            beside += ".tmp";
            {
                std::ofstream out(beside, std::ios::binary | std::ios::trunc);
                out << bankJson(bank);
                if (!out.flush())
                    return false;
            }
            std::error_code error;
            std::filesystem::rename(beside, file, error);
            return !error;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }
}

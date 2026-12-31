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

        Step readStep(const json& node, const std::string& where, std::vector<Lock>& locks, std::vector<std::uint8_t>& curve, bool part)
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
                else if (key == "atc") // courbe de pression (34.A)
                {
                    if (!value.is_array() || value.empty() || value.size() > static_cast<std::size_t>(maxCurve))
                        throw Refusal(where + ".atc: 1 to " + std::to_string(maxCurve) + " points expected");
                    for (const auto& point : value)
                        curve.push_back(static_cast<std::uint8_t>(integer(point, 0, 127, where + ".atc")));
                }
                else if (key == "len")
                {
                    if (!value.is_number() || value.get<double>() < static_cast<double>(minLength) || value.get<double>() > static_cast<double>(maxLength))
                        throw Refusal(where + ".len: number from 0.0625 to 128 expected");
                    step.length = value.get<float>();
                }
                else if (key == "locks")
                    locks = readLocks(value, where + ".locks", part);
                else if (key == "prob")
                    step.prob = static_cast<std::uint8_t>(integer(value, 0, 100, where + ".prob"));
                else if (key == "micro")
                    step.micro = static_cast<std::int8_t>(integer(value, -microMax, microMax, where + ".micro"));
                else if (key == "cond")
                {
                    const int cond = value.is_string() ? condFromName(value.get<std::string>()) : -1;
                    if (cond <= condNone)
                        throw Refusal(where + ".cond: trig condition expected (PRE, /NEI, 1ST, 3:4...)");
                    step.cond = static_cast<std::uint8_t>(cond);
                }
                else if (key == "fill")
                {
                    if (value != "ON" && value != "OFF")
                        throw Refusal(where + ".fill: \"ON\" or \"OFF\" expected");
                    step.fill = static_cast<std::uint8_t>(value == "ON" ? fillOn : fillOff);
                }
                else if (key == "retrig")
                {
                    if (!value.is_object())
                        throw Refusal(where + ".retrig: object expected");
                    step.retrig = 1;
                    for (const auto& [name, field] : value.items())
                    {
                        if (name == "rate")
                        {
                            int rate = -1;
                            for (int i = 0; i < retrigRates && field.is_string(); ++i)
                                if (field.get<std::string>() == "1/" + std::to_string(retrigDens[static_cast<std::size_t>(i)]))
                                    rate = i;
                            if (rate < 0)
                                throw Refusal(where + ".retrig.rate: 1/1 to 1/80 expected");
                            step.retrigRate = static_cast<std::uint8_t>(rate);
                        }
                        else if (name == "vfad")
                            step.retrigFade = static_cast<std::int8_t>(integer(field, -64, 64, where + ".retrig.vfad"));
                        else if (name == "len")
                        {
                            if (!field.is_number() || field.get<double>() < static_cast<double>(minLength) || field.get<double>() > static_cast<double>(maxLength))
                                throw Refusal(where + ".retrig.len: number from 0.0625 to 128 expected");
                            step.retrigLength = field.get<float>();
                        }
                        else
                            throw Refusal(where + ".retrig: unknown key \"" + name + "\"");
                    }
                }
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
            if (node.contains("speed"))
            {
                int speed = -1;
                for (int i = 0; i < speeds && node["speed"].is_string(); ++i)
                    if (node["speed"].get<std::string>() == speedNames[static_cast<std::size_t>(i)])
                        speed = i;
                if (speed < 0)
                    throw Refusal(where + ".speed: one of 1/8X, 1/4X, 1/2X, 3/4X, 1X, 3/2X, 2X expected");
                sequence.speed = static_cast<std::uint8_t>(speed);
            }
            // Valeurs des prochains trigs (33.C.2) : seules les cles ecartees du depart sont ecrites.
            if (node.contains("next"))
            {
                const json& next = node["next"];
                if (!next.is_object())
                    throw Refusal(where + ".next: object expected");
                const auto length = [&](const json& value, const std::string& name)
                {
                    if (!value.is_number() || value.get<double>() < static_cast<double>(minLength) || value.get<double>() > static_cast<double>(maxLength))
                        throw Refusal(where + ".next." + name + ": number from 0.0625 to 128 expected");
                    return value.get<float>();
                };
                for (const auto& [key, value] : next.items())
                {
                    if (key == "len")
                        sequence.next.length = length(value, key);
                    else if (key == "prob")
                        sequence.next.prob = static_cast<std::uint8_t>(integer(value, 0, 100, where + ".next.prob"));
                    else if (key == "rtrg")
                        sequence.next.retrig = static_cast<std::uint8_t>(integer(value, 0, 1, where + ".next.rtrg"));
                    else if (key == "rate")
                    {
                        int rate = -1;
                        for (int i = 0; i < retrigRates && value.is_string(); ++i)
                            if (value.get<std::string>() == "1/" + std::to_string(retrigDens[static_cast<std::size_t>(i)]))
                                rate = i;
                        if (rate < 0)
                            throw Refusal(where + ".next.rate: 1/1 to 1/80 expected");
                        sequence.next.retrigRate = static_cast<std::uint8_t>(rate);
                    }
                    else if (key == "rlen")
                        sequence.next.retrigLength = length(value, key);
                    else if (key == "vfad")
                        sequence.next.retrigFade = static_cast<std::int8_t>(integer(value, -64, 64, where + ".next.vfad"));
                    else
                        throw Refusal(where + ".next: unknown key \"" + key + "\"");
                }
            }
            for (const auto& [key, value] : node.items())
            {
                if (key == "length" || key == "speed" || key == "next")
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
                    std::vector<std::uint8_t> curve;
                    Step& target = sequence.steps[static_cast<std::size_t>(index - 1)];
                    target = readStep(step, where + ".steps." + rank, locks, curve, part);
                    if (!curve.empty() && !putCurve(sequence, target, curve.data(), static_cast<int>(curve.size())))
                        throw Refusal(where + ".steps." + rank + ".atc: more than " + std::to_string(curveRoom) + " pressure points in the sequence");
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
            if (const std::uint8_t* points = curveOf(sequence, step))
            {
                auto curve = ordered::array();
                for (int i = 0; i < step.curveCount; ++i)
                    curve.push_back(static_cast<int>(points[i]));
                node["atc"] = curve;
            }
            if (step.prob < 100)
                node["prob"] = static_cast<int>(step.prob);
            if (!condName(step.cond).empty())
                node["cond"] = condName(step.cond);
            if (step.fill == fillOn || step.fill == fillOff)
                node["fill"] = step.fill == fillOn ? "ON" : "OFF";
            if (step.micro != 0)
                node["micro"] = static_cast<int>(step.micro);
            if (step.retrig != 0)
            {
                ordered retrig;
                retrig["rate"] = "1/" + std::to_string(retrigDens[step.retrigRate < retrigRates ? step.retrigRate : retrigRateDefault]);
                retrig["len"] = std::round(static_cast<double>(step.retrigLength) * 10000.0) / 10000.0;
                retrig["vfad"] = static_cast<int>(step.retrigFade);
                node["retrig"] = retrig;
            }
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
                if (sequence.speed != speedDefault && sequence.speed < speeds)
                    node["speed"] = speedNames[sequence.speed];
                if (!(sequence.next == Next{}))
                {
                    const Next start;
                    const auto rounded = [](float value) { return std::round(static_cast<double>(value) * 10000.0) / 10000.0; };
                    ordered next;
                    if (sequence.next.length != start.length)
                        next["len"] = rounded(sequence.next.length);
                    if (sequence.next.prob != start.prob)
                        next["prob"] = static_cast<int>(sequence.next.prob);
                    if (sequence.next.retrig != start.retrig)
                        next["rtrg"] = static_cast<int>(sequence.next.retrig);
                    if (sequence.next.retrigRate != start.retrigRate && sequence.next.retrigRate < retrigRates)
                        next["rate"] = "1/" + std::to_string(retrigDens[sequence.next.retrigRate]);
                    if (sequence.next.retrigLength != start.retrigLength)
                        next["rlen"] = rounded(sequence.next.retrigLength);
                    if (sequence.next.retrigFade != start.retrigFade)
                        next["vfad"] = static_cast<int>(sequence.next.retrigFade);
                    node["next"] = next;
                }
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

    std::string condName(int cond)
    {
        static constexpr const char* fixed[] = {"", "PRE", "/PRE", "NEI", "/NEI", "1ST", "/1ST", "LST", "/LST"};
        if (cond > condNone && cond < condRatio)
            return fixed[cond];
        int a = 0, b = 0;
        bool negated = false;
        if (!ratioOf(cond, a, b, negated))
            return {};
        return (negated ? "/" : "") + std::to_string(a) + ":" + std::to_string(b);
    }

    int condFromName(std::string_view name) noexcept
    {
        for (int cond = condNone + 1; cond < conds; ++cond)
            if (condName(cond) == name)
                return cond;
        return -1;
    }

    std::string patternName(int program)
    {
        if (program < 0 || program > 127)
            return {};
        const int rank = program % 16 + 1;
        return {static_cast<char>('A' + program / 16), static_cast<char>('0' + rank / 10), static_cast<char>('0' + rank % 10)};
    }

    const Set* Store::opened(std::filesystem::path file, Bank bank, std::string error, const Set& inPlace, std::uint32_t edits)
    {
        file_ = std::move(file);
        error_ = std::move(error);
        loaded_ = error_.empty();
        bank_ = loaded_ ? std::move(bank) : Bank{};
        kept_.clear();
        mark_ = edits;
        const auto entry = bank_.find(patternName(program_));
        clean_ = entry != bank_.end() || blank(inPlace);
        return entry != bank_.end() ? &entry->second : nullptr;
    }

    const Set* Store::arrive(int program, const Set& inPlace, std::uint32_t edits)
    {
        if (program < 0 || program > 127 || (program == program_ && loaded_))
            return nullptr;
        // Le pattern quitte, retouche et non enregistre : garde en memoire.
        if (loaded_ && program_ >= 0 && edits != mark_)
        {
            bank_[patternName(program_)] = inPlace;
            kept_[patternName(program_)] = true;
        }
        program_ = program;
        mark_ = edits;
        const auto entry = bank_.find(patternName(program));
        if (!loaded_ || entry == bank_.end())
        {
            clean_ = blank(inPlace);
            return nullptr;
        }
        clean_ = kept_.find(entry->first) == kept_.end();
        return &entry->second;
    }

    bool Store::store(const Set& inPlace, std::uint32_t edits)
    {
        if (!loaded_ || program_ < 0)
            return false;
        bank_[patternName(program_)] = inPlace;
        kept_.clear(); // le fichier ecrit porte toute la banque
        clean_ = true;
        mark_ = edits;
        return true;
    }

    bool Store::erase(const Set& inPlace, std::uint32_t edits)
    {
        if (!loaded_ || program_ < 0)
            return false;
        bank_.erase(patternName(program_));
        kept_.clear();
        clean_ = blank(inPlace);
        mark_ = edits;
        return true;
    }

    Store::State Store::state(std::uint32_t edits) const noexcept
    {
        if (!error_.empty())
            return State::error;
        if (!loaded_)
            return State::noFile;
        return clean_ && edits == mark_ ? State::saved : State::unsaved;
    }
}

#include "engine/TableBank.h"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace misstables
{
    namespace
    {
        using Bytes = std::vector<unsigned char>;

        std::uint32_t le(const Bytes& b, std::size_t at, int bytes)
        {
            std::uint32_t v = 0;
            for (int i = 0; i < bytes; ++i)
                v |= static_cast<std::uint32_t>(b[at + static_cast<std::size_t>(i)]) << (8 * i);
            return v;
        }

        bool tagIs(const Bytes& b, std::size_t at, const char* tag) { return std::memcmp(b.data() + at, tag, 4) == 0; }

        constexpr std::uint32_t formatPcm = 1;
        constexpr std::uint32_t formatFloat = 3;
        constexpr std::uint32_t formatExtensible = 0xfffe;

        float sampleAt(const Bytes& b, std::size_t at, std::uint32_t format, int bits)
        {
            if (format == formatFloat)
            {
                const std::uint32_t raw = le(b, at, 4);
                float f = 0.0f;
                std::memcpy(&f, &raw, 4);
                return f;
            }
            if (bits == 16)
                return static_cast<float>(static_cast<std::int16_t>(le(b, at, 2))) / 32768.0f;
            if (bits == 24)
                return static_cast<float>(static_cast<std::int32_t>(le(b, at, 3) << 8)) / 2147483648.0f;
            return static_cast<float>(static_cast<std::int32_t>(le(b, at, 4))) / 2147483648.0f;
        }
    }

    Wavetable readWavetableFile(const std::filesystem::path& path)
    {
        const auto refuse = [&path](const std::string& why) { return TableError("table " + path.string() + " : " + why); };
        std::ifstream file(path, std::ios::binary);
        if (!file)
            throw refuse("fichier introuvable");
        const Bytes b((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (b.size() < 12 || !tagIs(b, 0, "RIFF") || !tagIs(b, 8, "WAVE"))
            throw refuse("pas un fichier WAV");

        std::uint32_t format = 0;
        int channels = 0;
        int bits = 0;
        std::size_t data = 0;
        std::size_t dataBytes = 0;
        for (std::size_t at = 12; at + 8 <= b.size();)
        {
            const std::size_t length = le(b, at + 4, 4);
            const std::size_t body = at + 8;
            if (tagIs(b, at, "fmt ") && length >= 16 && body + length <= b.size())
            {
                format = le(b, body, 2);
                channels = static_cast<int>(le(b, body + 2, 2));
                bits = static_cast<int>(le(b, body + 14, 2));
                if (format == formatExtensible && length >= 26)
                    format = le(b, body + 24, 2); // debut du sous-format
            }
            else if (tagIs(b, at, "data"))
            {
                data = body;
                dataBytes = std::min(length, b.size() - body);
            }
            at = body + length + (length & 1u);
        }
        const bool pcm = format == formatPcm && (bits == 16 || bits == 24 || bits == 32);
        if (!(pcm || (format == formatFloat && bits == 32)) || channels < 1)
            throw refuse("format non lu (PCM 16, 24 ou 32 bits, ou flottant 32 bits)");
        if (data == 0)
            throw refuse("pas de son");

        const std::size_t step = static_cast<std::size_t>(bits / 8) * static_cast<std::size_t>(channels);
        const std::size_t length = dataBytes / step;
        const auto cycle = static_cast<std::size_t>(Wavetable::size);
        if (length == 0 || length % cycle != 0)
            throw refuse(std::to_string(length) + " echantillons, pas un multiple de 2048");
        if (length / cycle > static_cast<std::size_t>(TableBank::maxFrames))
            throw refuse("plus de 256 cycles");

        std::vector<float> samples(length);
        for (std::size_t n = 0; n < length; ++n)
            samples[n] = sampleAt(b, data + n * step, format, bits);
        return Wavetable::fromCycles(samples, static_cast<int>(length / cycle));
    }

    TableBank::TableBank()
    {
        for (int i = 0; i < factoryTableCount(); ++i)
        {
            auto& e = entries_[static_cast<std::size_t>(i)];
            e.name = std::string(factoryTableName(i));
            e.table = &factoryTable(i);
        }
        count_.store(factoryTableCount(), std::memory_order_release);
    }

    int TableBank::find(std::string_view name) const
    {
        const int n = count();
        for (int i = 0; i < n; ++i)
            if (entries_[static_cast<std::size_t>(i)].name == name)
                return i;
        return -1;
    }

    int TableBank::add(std::string name, Wavetable table)
    {
        const std::lock_guard lock(mutex_);
        if (find(name) >= 0)
            throw TableError("table deja dans la banque : " + name);
        const int index = count();
        if (index >= capacity)
            throw TableError("banque de tables pleine (256)");
        auto& e = entries_[static_cast<std::size_t>(index)];
        e.owned = std::make_unique<const Wavetable>(std::move(table));
        e.table = e.owned.get();
        e.name = std::move(name);
        count_.store(index + 1, std::memory_order_release); // publiee une fois complete
        return index;
    }

    int TableBank::resolve(std::string_view name, const std::filesystem::path& folder)
    {
        if (const int known = find(name); known >= 0)
            return known;
        const std::string text(name);
        if (text.empty() || text.find_first_of("/\\") != std::string::npos || text.find("..") != std::string::npos)
            throw TableError("nom de table invalide : " + text);
        if (!folder.empty())
            for (const auto& file : {folder / (text + ".wav"), folder / "tiers" / (text + ".wav")})
                if (std::filesystem::exists(file))
                    return add(text, readWavetableFile(file));
        throw TableError("table inconnue : " + text);
    }

    TableBank& tableBank()
    {
        static TableBank bank;
        return bank;
    }
}

#include "engine/TableBank.h"

#include <algorithm>
#include <cmath>
#include <complex>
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

        // Taille de cycle ecrite dans un bloc du fichier, 0 si le bloc n'en
        // donne pas. clm (Serum) : le texte "<!>2048 ..." ; srge (Surge) : un
        // entier de version puis la taille ; smpl : la premiere boucle, qui
        // couvre un cycle (debut et fin inclus).
        std::size_t declaredCycle(const Bytes& b, std::size_t at, std::size_t body, std::size_t length)
        {
            if (tagIs(b, at, "clm ") && length >= 4 && std::memcmp(b.data() + body, "<!>", 3) == 0)
            {
                std::size_t size = 0;
                for (std::size_t i = body + 3; i < body + length && b[i] >= '0' && b[i] <= '9' && size < 100000; ++i)
                    size = size * 10 + static_cast<std::size_t>(b[i] - '0');
                return size;
            }
            if (tagIs(b, at, "srge") && length >= 8)
                return le(b, body + 4, 4);
            if (tagIs(b, at, "smpl") && length >= 60 && le(b, body + 28, 4) >= 1)
            {
                const std::size_t first = le(b, body + 44, 4);
                const std::size_t last = le(b, body + 48, 4);
                return last >= first ? last - first + 1 : 0;
            }
            return 0;
        }

        // Ramene des cycles de `cycle` echantillons a 2 048, par leur spectre :
        // les harmoniques du cycle sont gardes tels quels jusqu'au 1 023e, la
        // forme ne change pas. Un cycle plus long perd ce qui depasse.
        std::vector<float> resampleCycles(const std::vector<float>& samples, std::size_t cycle, std::size_t frames)
        {
            const auto size = static_cast<std::size_t>(Wavetable::size);
            const std::size_t harmonics = std::min((cycle - 1) / 2, size / 2 - 1);
            std::vector<std::complex<double>> turn(cycle);
            for (std::size_t m = 0; m < cycle; ++m)
            {
                const double angle = -2.0 * 3.14159265358979323846 * static_cast<double>(m) / static_cast<double>(cycle);
                turn[m] = {std::cos(angle), std::sin(angle)};
            }
            std::vector<float> out(frames * size);
            std::vector<std::complex<float>> work(size);
            const double scale = static_cast<double>(size) / static_cast<double>(cycle);
            for (std::size_t f = 0; f < frames; ++f)
            {
                const float* x = samples.data() + f * cycle;
                std::fill(work.begin(), work.end(), std::complex<float>{});
                for (std::size_t k = 0; k <= harmonics; ++k)
                {
                    std::complex<double> sum{};
                    for (std::size_t m = 0, at = 0; m < cycle; ++m, at = (at + k) % cycle)
                        sum += static_cast<double>(x[m]) * turn[at];
                    const std::complex<float> v(static_cast<float>(sum.real() * scale), static_cast<float>(sum.imag() * scale));
                    work[k] = v;
                    if (k > 0)
                        work[size - k] = std::conj(v);
                }
                fft(work, true);
                for (std::size_t n = 0; n < size; ++n)
                    out[f * size + n] = work[n].real();
            }
            return out;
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
        // Taille de cycle ecrite dans le fichier : clm l'emporte sur srge,
        // srge sur la boucle de smpl.
        std::size_t fromClm = 0;
        std::size_t fromSrge = 0;
        std::size_t fromSmpl = 0;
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
            else if (body + length <= b.size())
            {
                if (tagIs(b, at, "clm "))
                    fromClm = declaredCycle(b, at, body, length);
                else if (tagIs(b, at, "srge"))
                    fromSrge = declaredCycle(b, at, body, length);
                else if (tagIs(b, at, "smpl"))
                    fromSmpl = declaredCycle(b, at, body, length);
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
        const auto size = static_cast<std::size_t>(Wavetable::size);
        if (length == 0)
            throw refuse("pas de son");
        // Taille du cycle : celle que le fichier ecrit. Sans elle, 2 048 si la
        // longueur s'y prete ; sinon un fichier court est un cycle isole.
        const std::size_t declared = fromClm != 0 ? fromClm : (fromSrge != 0 ? fromSrge : fromSmpl);
        std::size_t cycle = declared;
        if (declared == 0)
        {
            if (length % size == 0)
                cycle = size;
            else if (length >= TableBank::minCycle && length <= TableBank::maxLoneCycle)
                cycle = length;
            else
                throw refuse(std::to_string(length) + " echantillons, pas un multiple de 2048, et aucune taille de cycle dans le fichier");
        }
        if (cycle < TableBank::minCycle || cycle > TableBank::maxCycle)
            throw refuse("cycles de " + std::to_string(cycle) + " echantillons (lus : de 16 a 8192)");
        // Avec une taille ecrite, un reste en fin de fichier est ignore.
        const std::size_t frames = length / cycle;
        if (frames == 0)
            throw refuse(std::to_string(length) + " echantillons, moins d'un cycle de " + std::to_string(cycle));
        if (frames > static_cast<std::size_t>(TableBank::maxFrames))
            throw refuse("plus de 256 cycles");

        std::vector<float> samples(frames * cycle);
        for (std::size_t n = 0; n < samples.size(); ++n)
            samples[n] = sampleAt(b, data + n * step, format, bits);
        if (cycle != size)
            samples = resampleCycles(samples, cycle, frames);
        return Wavetable::fromCycles(samples, static_cast<int>(frames));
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
        const int n = name.empty() ? 0 : count();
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
        // Un emplacement libere par release ressert d'abord.
        int index = count();
        for (int i = factoryTableCount(); i < count(); ++i)
            if (entries_[static_cast<std::size_t>(i)].owned == nullptr)
            {
                index = i;
                break;
            }
        if (index >= capacity)
            throw TableError("banque de tables pleine (256)");
        auto& e = entries_[static_cast<std::size_t>(index)];
        e.owned = std::make_unique<const Wavetable>(std::move(table));
        e.table = e.owned.get();
        e.name = std::move(name);
        if (index == count())
            count_.store(index + 1, std::memory_order_release); // publiee une fois complete
        return index;
    }

    bool TableBank::full() const
    {
        if (count() < capacity)
            return false;
        for (int i = factoryTableCount(); i < capacity; ++i)
            if (entries_[static_cast<std::size_t>(i)].owned == nullptr)
                return false;
        return true;
    }

    std::unique_ptr<const Wavetable> TableBank::release(int index)
    {
        const std::lock_guard lock(mutex_);
        if (!owned(index))
            return nullptr;
        auto& e = entries_[static_cast<std::size_t>(index)];
        e.table = entries_[0].table; // l'emplacement se lit comme le sinus
        e.name.clear();
        return std::move(e.owned);
    }

    int TableBank::resolve(std::string_view name, const std::filesystem::path& folder)
    {
        if (const int known = find(name); known >= 0)
            return known;
        const std::string text(name);
        // Un nom peut porter des sous-dossiers (banque/nom), jamais sortir du
        // dossier : pas de segment vide, ".", ".." ni de barre inverse.
        bool valid = !text.empty() && text.find('\\') == std::string::npos;
        for (std::size_t from = 0; valid && from <= text.size();)
        {
            const std::size_t to = std::min(text.find('/', from), text.size());
            const std::string_view part = std::string_view(text).substr(from, to - from);
            valid = !part.empty() && part != "." && part.find("..") == std::string_view::npos;
            from = to + 1;
        }
        if (!valid)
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

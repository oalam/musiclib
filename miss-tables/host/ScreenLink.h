#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// Ecrans rendus a mr-brain pour la MK2 (ARBITRAGES.md, « Slice 21 », 21.D) :
// les deux ecrans de 256 x 64 que la fenetre dessine partent en SysEx sur le
// port MIDI de sortie de l'app, par tranches de 8 lignes. Meme format que les
// ecrans de miss-track vers `mr-brain trackz` (miss-track/SPEC.md, 4.D) :
//
//   7D 01 <ecran 0 ou 1> <tranche 0 a 7> <293 octets de 7 bits>
//
// sans F0 ni F7. Les 256 octets d'une tranche sont tasses par groupes de 7,
// chacun precede d'un octet qui porte leurs bits de poids fort (bit i : octet
// i du groupe). Sans JUCE.
namespace misstables::host::screenlink
{
    inline constexpr std::uint8_t manufacturer = 0x7d; // identifiant hors commerce
    inline constexpr std::uint8_t kindChunk = 0x01;
    inline constexpr int screens = 2;
    inline constexpr int chunks = 8;
    inline constexpr int chunkBytes = 256;                          // 8 lignes de 32 octets
    inline constexpr int frameBytes = chunks * chunkBytes;          // 2 048
    inline constexpr int packedBytes = chunkBytes + (chunkBytes + 6) / 7; // 256 + 37 = 293
    inline constexpr int header = 4;
    inline constexpr int messageBytes = header + packedBytes;       // 297

    using Message = std::array<std::uint8_t, messageBytes>;

    // La tranche `chunk` de l'ecran `screen`, lue dans `frame` (2 048 octets,
    // 8 pixels par octet, bit de poids fort a gauche).
    constexpr Message pack(const std::uint8_t* frame, int screen, int chunk) noexcept
    {
        Message out {};
        out[0] = manufacturer;
        out[1] = kindChunk;
        out[2] = static_cast<std::uint8_t>(screen);
        out[3] = static_cast<std::uint8_t>(chunk);
        const std::uint8_t* rows = frame + chunk * chunkBytes;
        std::size_t at = header;
        for (int group = 0; group < chunkBytes; group += 7)
        {
            const std::size_t high = at++;
            for (int i = 0; i < 7 && group + i < chunkBytes; ++i)
            {
                const std::uint8_t byte = rows[group + i];
                out[high] = static_cast<std::uint8_t>(out[high] | ((byte >> 7) << i));
                out[at++] = byte & 0x7f;
            }
        }
        return out;
    }

    // Bande partielle (v0.73.0) : les colonnes d'octets `col` a `col + count - 1`
    // des 8 lignes d'une tranche, ligne apres ligne, tassees comme une tranche :
    //
    //   7D 03 <ecran> <tranche> <col 0 a 31> <count 1 a 32> <octets de 7 bits>
    //
    // Une valeur qui bouge ne touche qu'un coin de sa bande : 8 colonnes font
    // 6 + 64 + 10 = 80 octets au lieu de 297.
    inline constexpr std::uint8_t kindPartial = 0x03;
    inline constexpr int rows = 8;                 // lignes d'une tranche
    inline constexpr int rowBytes = chunkBytes / rows; // 32 octets par ligne
    inline constexpr int partialHeader = 6;

    // Un message a envoyer : `size` octets de `data`, sans F0 ni F7.
    struct Packet
    {
        Message data {};
        int size = 0;
    };

    constexpr int packedSize(int bytes) noexcept { return bytes + (bytes + 6) / 7; }

    // Les colonnes `col` a `col + count - 1` de la tranche `chunk` de l'ecran `screen`.
    constexpr Packet packPartial(const std::uint8_t* frame, int screen, int chunk, int col, int count) noexcept
    {
        Packet out {};
        out.data[0] = manufacturer;
        out.data[1] = kindPartial;
        out.data[2] = static_cast<std::uint8_t>(screen);
        out.data[3] = static_cast<std::uint8_t>(chunk);
        out.data[4] = static_cast<std::uint8_t>(col);
        out.data[5] = static_cast<std::uint8_t>(count);
        const std::uint8_t* band = frame + chunk * chunkBytes;
        const int total = rows * count;
        std::size_t at = partialHeader;
        for (int group = 0; group < total; group += 7)
        {
            const std::size_t high = at++;
            for (int i = 0; i < 7 && group + i < total; ++i)
            {
                const int n = group + i;
                const std::uint8_t byte = band[(n / count) * rowBytes + col + n % count];
                out.data[high] = static_cast<std::uint8_t>(out.data[high] | ((byte >> 7) << i));
                out.data[at++] = byte & 0x7f;
            }
        }
        out.size = static_cast<int>(at);
        return out;
    }

    // Debit plafonne (correctif du 2026-12-28). Mesure sur le port de l'app : 16
    // tranches par seconde au repos sans perte ; un ecran qui bouge en envoyait
    // 26 a 91 par seconde, puis plus rien n'arrivait aux auditeurs pendant 12 a
    // 38 s et la MK2 reprenait l'ecran de mr-brain. 30 tranches par seconde en
    // continu (8 970 octets) : aucun silence en 120 s. Le plafond se compte en
    // octets, F0 et F7 compris.
    inline constexpr int maxBytesPerSecond = 9000;
    inline constexpr int restChunksPerSecond = 16; // redite au repos

    // Choisit quoi envoyer a chaque passage du minuteur. Les bandes changees
    // d'abord, a tour de role, reduites aux colonnes qui ont change ; sans rien
    // de change, une tranche entiere redite a tour de role (mr-brain lance apres
    // l'app, message perdu) : les deux ecrans en une seconde.
    class Pacer
    {
    public:
        // `frames` : les deux ecrans courants (2 048 octets chacun). `ticksPerSecond` :
        // cadence des appels. `send(const std::uint8_t*, int)` recoit chaque message.
        // Rend le nombre d'octets envoyes, F0 et F7 compris.
        template <typename Send>
        int step(const std::array<const std::uint8_t*, screens>& frames, int ticksPerSecond, Send&& send)
        {
            // Credit en octets x ticksPerSecond ; il ne s'accumule pas au-dela de
            // deux passages (ou d'une tranche entiere) : pas de rafale apres un repos.
            const int full = (messageBytes + 2) * ticksPerSecond;
            const int ceiling = 2 * maxBytesPerSecond > full ? 2 * maxBytesPerSecond : full;
            credit = credit + maxBytesPerSecond > ceiling ? ceiling : credit + maxBytesPerSecond;
            int bytes = 0;
            bool changed = false;
            const int start = changedCursor; // le curseur avance dans la boucle
            for (int i = 0; i < slots; ++i)
            {
                const int slot = (start + i) % slots;
                int first = 0, last = -1;
                if (! diff(frames, slot, first, last))
                    continue;
                changed = true;
                const int screen = slot / chunks;
                const int chunk = slot % chunks;
                const int count = last - first + 1;
                Packet packet;
                if (partialHeader + packedSize(rows * count) < messageBytes)
                    packet = packPartial(frames[static_cast<std::size_t>(screen)], screen, chunk, first, count);
                else
                    packet = { pack(frames[static_cast<std::size_t>(screen)], screen, chunk), messageBytes };
                const int cost = (packet.size + 2) * ticksPerSecond;
                if (cost > credit)
                {
                    changedCursor = slot; // elle passera la premiere au prochain passage
                    break;
                }
                keep(frames, slot);
                send(packet.data.data(), packet.size);
                credit -= cost;
                bytes += packet.size + 2;
                changedCursor = (slot + 1) % slots;
            }
            restTicks += restChunksPerSecond;
            if (! changed && restTicks >= ticksPerSecond && credit >= full)
            {
                restTicks -= ticksPerSecond;
                const int screen = refreshCursor / chunks;
                const auto message = pack(frames[static_cast<std::size_t>(screen)], screen, refreshCursor % chunks);
                keep(frames, refreshCursor);
                send(message.data(), messageBytes);
                credit -= full;
                bytes += messageBytes + 2;
                refreshCursor = (refreshCursor + 1) % slots;
            }
            if (restTicks > ticksPerSecond)
                restTicks = ticksPerSecond;
            return bytes;
        }

    private:
        static constexpr int slots = screens * chunks;

        // Colonnes d'octets changees de la bande `slot` depuis son dernier envoi.
        bool diff(const std::array<const std::uint8_t*, screens>& frames, int slot, int& first, int& last) const noexcept
        {
            const std::uint8_t* from = frames[static_cast<std::size_t>(slot / chunks)] + (slot % chunks) * chunkBytes;
            const std::uint8_t* kept = sent.data() + slot * chunkBytes;
            first = rowBytes;
            last = -1;
            for (int i = 0; i < chunkBytes; ++i)
                if (from[i] != kept[i])
                {
                    const int col = i % rowBytes;
                    first = col < first ? col : first;
                    last = col > last ? col : last;
                }
            return last >= 0;
        }

        void keep(const std::array<const std::uint8_t*, screens>& frames, int slot) noexcept
        {
            const std::uint8_t* from = frames[static_cast<std::size_t>(slot / chunks)] + (slot % chunks) * chunkBytes;
            for (int i = 0; i < chunkBytes; ++i)
                sent[static_cast<std::size_t>(slot * chunkBytes + i)] = from[i];
        }

        std::array<std::uint8_t, screens * frameBytes> sent {}; // ce que mr-brain a recu
        int credit = 0;        // octets x ticksPerSecond
        int restTicks = 0;     // cadence de la redite au repos
        int changedCursor = 0; // ou reprendre la recherche des bandes changees
        int refreshCursor = 0; // prochaine tranche a redire
    };
}

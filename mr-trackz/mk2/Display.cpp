#include "mk2/Display.h"

#include <algorithm>
#include <string>

namespace mk2
{

ChunkReport chunkReport (int display, int chunk, std::span<const std::uint8_t> rows)
{
    if (display < 0 || display >= displayCount)
        throw DisplayError ("ecran " + std::to_string (display) + " inexistant");
    if (chunk < 0 || chunk >= chunkCount)
        throw DisplayError ("tranche " + std::to_string (chunk) + " inexistante");
    if ((int) rows.size() != chunkBytes)
        throw DisplayError ("tranche de " + std::to_string (rows.size()) + " octets, attendu "
                            + std::to_string (chunkBytes));

    ChunkReport out {};
    out[0] = (std::uint8_t) (reportDisplay | display);
    out[3] = (std::uint8_t) (chunk * chunkRows);
    out[5] = (std::uint8_t) rowBytes;
    out[7] = (std::uint8_t) chunkRows;
    std::copy (rows.begin(), rows.end(), out.begin() + chunkHeaderBytes);
    return out;
}

std::array<ChunkReport, chunkCount> frameReports (int display, std::span<const std::uint8_t> frame)
{
    if ((int) frame.size() != frameBytes)
        throw DisplayError ("trame de " + std::to_string (frame.size()) + " octets, attendu "
                            + std::to_string (frameBytes));

    std::array<ChunkReport, chunkCount> out {};
    for (int chunk = 0; chunk < chunkCount; ++chunk)
        out[(std::size_t) chunk] = chunkReport (display, chunk,
                                                frame.subspan ((std::size_t) (chunk * chunkBytes), (std::size_t) chunkBytes));
    return out;
}

} // namespace mk2

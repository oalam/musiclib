#pragma once

#include "mk2/Input.h"

#include <array>
#include <cstdint>
#include <span>

namespace mk2
{

/** Ecrans de la MK2 : image 1 bit -> rapports HID.

    Format (cabl, verifie par `mr-brain/src/mr_brain/display.py`) : 256 x 64,
    un octet = 8 pixels horizontaux, bit de poids fort a gauche, 32 octets par
    ligne, 2048 octets par ecran. Envoi en 8 tranches de 8 lignes, chacune
    precedee de l'en-tete `E0|ecran, 0, 0, y, 0, 0x20, 0, 0x08, 0`. */
inline constexpr int displayWidth = 256;
inline constexpr int displayHeight = 64;
inline constexpr int displayCount = 2;
inline constexpr int rowBytes = displayWidth / 8;          // 32
inline constexpr int frameBytes = rowBytes * displayHeight; // 2048
inline constexpr int chunkRows = 8;
inline constexpr int chunkBytes = rowBytes * chunkRows;     // 256
inline constexpr int chunkCount = displayHeight / chunkRows; // 8
inline constexpr int chunkHeaderBytes = 9;
inline constexpr int chunkReportBytes = chunkHeaderBytes + chunkBytes; // 265

inline constexpr std::uint8_t reportDisplay = 0xE0; // | index de l'ecran

/** Ecran, tranche ou taille d'image invalide. */
class DisplayError : public Error
{
public:
    using Error::Error;
};

using ChunkReport = std::array<std::uint8_t, chunkReportBytes>;

/** Rapport HID d'une tranche de 8 lignes : `display` 0 (gauche) ou 1,
    `chunk` de 0 (haut) a 7, `rows` de 256 octets. Leve DisplayError sinon. */
ChunkReport chunkReport (int display, int chunk, std::span<const std::uint8_t> rows);

/** Les 8 rapports d'une image entiere de 2048 octets, de haut en bas. */
std::array<ChunkReport, chunkCount> frameReports (int display, std::span<const std::uint8_t> frame);

} // namespace mk2

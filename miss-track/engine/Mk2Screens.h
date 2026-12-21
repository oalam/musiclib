#pragma once

#include "engine/Screen.h"

#include <cstdint>

namespace misstrack
{

/** Ecrans de la MK2, facade du prototype Mac (SPEC.md, « Slice 4 », 4.D).

    Deux ecrans de 256 x 64, poses au-dessus des encodeurs 1 a 4 et 5 a 8 :
    chaque parametre a sa case au-dessus de son encodeur. L'app dessine et
    envoie les images par tranches de 8 lignes, en SysEx, sur le port de
    retour de `mr-brain trackz`, qui les pousse telles quelles a la MK2. Rien
    de tout cela ne va sur la boite. */
namespace mk2
{
    inline constexpr int width = 256;
    inline constexpr int screens = 2;
    inline constexpr int chunkRows = 8;                         // une tranche = un rapport HID de la MK2
    inline constexpr int chunks = Screen::height / chunkRows;   // 8 tranches par ecran
    inline constexpr int chunkBytes = width / 8 * chunkRows;    // 256 octets
    inline constexpr int packedBytes = chunkBytes + (chunkBytes + 6) / 7; // 256 + 37 = 293 octets de 7 bits

    inline constexpr std::uint8_t sysexStart = 0xF0;
    inline constexpr std::uint8_t sysexEnd = 0xF7;
    inline constexpr std::uint8_t manufacturer = 0x7D; // identifiant hors commerce
    inline constexpr std::uint8_t chunkCommand = 0x01;
    inline constexpr int headerBytes = 5;              // F0, 7D, 01, ecran, tranche
    inline constexpr int messageBytes = headerBytes + packedBytes + 1; // 299

    /** SysEx d'une tranche : `F0 7D 01 <ecran> <tranche> <293 octets> F7`.
        Les 256 octets partent par groupes de 7 ; chaque groupe est precede d'un
        octet qui porte leurs bits de poids fort (bit i : octet i du groupe).
        `out` doit tenir `messageBytes` octets ; rend la longueur ecrite. */
    int chunkMessage (const Screen& screen, int screenIndex, int chunk, std::uint8_t* out) noexcept;

    inline constexpr std::uint8_t sceneCommand = 0x02;
    inline constexpr int sceneMessageBytes = 10;

    /** SysEx de l'etat des scenes, pour les LED des pads et de GROUP A / B
        (SPEC.md, « Slice 4 », 4.E) : `F0 7D 02 <A> <B> <tenu> <m0> <m1> <m2> F7`.
        A et B : numero de la scene en place, de 1 a 16, 0 pour un emplacement
        vide. Tenu : 0 aucun, 1 A, 2 B. m0, m1, m2 : scenes qui portent un
        verrou, bits 0 a 6, 7 a 13, 14 et 15. mr-brain choisit les couleurs.
        `out` doit tenir `sceneMessageBytes` octets ; rend la longueur ecrite. */
    int sceneMessage (const Status& status, std::uint8_t* out) noexcept;
}

/** Ecran gauche : tempo, etat de la boucle, longueur, puis les cases des
    encodeurs 1 a 4 (ou les lignes du menu quand il est ouvert). Ecran droit :
    fondu puis repere de la scene en B (`RISER C`), puis les cases des encodeurs 5 a 8. Une case :
    la vignette de l'effet (engine/Mk2Icons), les reperes des verrous, le nom
    dessous. A ou B tenu : les cases montrent la scene tenue. Les deux ecrans
    font 256 de large. */
void drawMk2 (Screen& left, Screen& right, const Status& status) noexcept;

} // namespace misstrack

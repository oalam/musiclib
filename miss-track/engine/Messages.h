#pragma once

namespace misstrack
{

/** Messages MIDI de la MK2, recus de `mr-brain trackz` sur le canal 1.

    La table est tenue dans SPEC.md (« Slice 1 », table des messages MIDI) et
    fait foi ; ce fichier la recopie pour le moteur. */
namespace cc
{
    inline constexpr int encoderFirst = 16; // encodeurs 1 a 8 : CC 16 a 23, relatif
    inline constexpr int encoderLast = 23;
    inline constexpr int master = 24;       // encodeur maitre, relatif, en crans
    inline constexpr int masterPush = 25;
    inline constexpr int shift = 26;
    inline constexpr int buttonA = 27;
    inline constexpr int buttonB = 28;
    inline constexpr int capture = 29;
    inline constexpr int clear = 30;
    inline constexpr int padFirst = 32;     // pads 1 a 16 : CC 32 a 47, comme des boutons
    inline constexpr int padLast = 47;
    inline constexpr int pageFirst = 48;    // pages 1 a 4 des pads : CC 48 a 51, a l'appui ; la page reste
    inline constexpr int pageLast = 51;

    inline constexpr int relativeCenter = 64; // 64 + n vers la droite, 64 - n vers la gauche
    inline constexpr int pressed = 64;        // bouton : 127 a l'appui, 0 au relachement
}

inline constexpr char mk2PortName[] = "mr-brain trackz";

} // namespace misstrack

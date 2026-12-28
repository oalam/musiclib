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
    inline constexpr int buttonA = 27;      // compris par le moteur, plus emis par la facade (slice 13)
    inline constexpr int buttonB = 28;      // idem ; le clavier du Mac l'emet (`X`)
    inline constexpr int capture = 29;
    inline constexpr int clear = 30;
    inline constexpr int home = 31;         // retour en A : le fondu revient en butee A d'un coup (`mr-brain play`, sa slice 35)
    inline constexpr int padFirst = 32;     // pads 1 a 16 : CC 32 a 47, sans role depuis la slice 13 : ni lus par le
    inline constexpr int padLast = 47;      // moteur, ni emis par la facade ; `mr-brain trackz` les emet jusqu'a la 13.E
    inline constexpr int bankFirst = 48;    // banques A a H (GROUP A a H) : CC 48 a 55, a l'appui ; la banque reste, la scene en place suit
    inline constexpr int bankLast = 55;
    inline constexpr int sceneFirst = 56;   // boutons de scene 1 a 8 (au-dessus des ecrans) : CC 56 a 63,
    inline constexpr int sceneLast = 63;    // a l'appui et au relachement

    inline constexpr int relativeCenter = 64; // 64 + n vers la droite, 64 - n vers la gauche
    inline constexpr int pressed = 64;        // bouton : 127 a l'appui, 0 au relachement
}

inline constexpr char mk2PortName[] = "mr-brain trackz";

} // namespace misstrack

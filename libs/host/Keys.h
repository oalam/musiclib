#pragma once

// Clavier du Mac a la place des 8 encodeurs de la MK2, pour essayer une app
// sans elle : la table des touches, commune a miss-track et a miss-tables.
//
// Disposition pour un clavier AZERTY. Une touche d'encodeur tenue tourne
// l'encodeur tant qu'elle est enfoncee.
namespace host::keys
{
    inline constexpr int encoders = 8;
    inline constexpr char turnRight[] = "AZERTYUI"; // encodeurs 1 a 8, vers la droite
    inline constexpr char turnLeft[] = "QSDFGHJK";  // encodeurs 1 a 8, vers la gauche

    // Les memes touches par leur place sur le clavier : codes de touche de
    // macOS (kVK_...), qui ne dependent pas de la disposition. Une app lit
    // l'etat physique des touches par ces codes : JUCE oublie les touches
    // tenues des qu'une touche de modification change.
    namespace mac
    {
        inline constexpr int turnRight[encoders] { 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x10, 0x20, 0x22 }; // rangee du haut
        inline constexpr int turnLeft[encoders] { 0x00, 0x01, 0x02, 0x03, 0x05, 0x04, 0x26, 0x28 };  // rangee du milieu
        inline constexpr int space = 0x31, enter = 0x24, backspace = 0x33;
        inline constexpr int shiftLeft = 0x38, shiftRight = 0x3C;
    }

    // Pas bruts envoyes par touche d'encodeur tenue, a chaque passage de
    // l'horloge de la fenetre (30 par seconde) : 240 pas par seconde, la
    // course de 1024 pas en 4,3 s, un cran de choix (64 pas) en 0,27 s.
    inline constexpr int stepsPerPoll = 8;

    // Rang de l'encodeur (de 0 a 7) et sens (+1 ou -1) d'une touche lettre, en
    // majuscule ou en minuscule. Faux pour toute autre touche.
    constexpr bool encoderOf(int key, int& encoder, int& direction) noexcept
    {
        const int upper = key >= 'a' && key <= 'z' ? key - 'a' + 'A' : key;
        for (int i = 0; i < encoders; ++i)
        {
            if (upper == turnRight[i] || upper == turnLeft[i])
            {
                encoder = i;
                direction = upper == turnRight[i] ? 1 : -1;
                return true;
            }
        }
        return false;
    }
}

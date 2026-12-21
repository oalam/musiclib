#pragma once

#include "engine/Messages.h"

#include <cstdint>

namespace misstrack::host::keyboard
{

/** Clavier du Mac a la place de la MK2, pour essayer l'app sans elle
    (SPEC.md, « Clavier du Mac »). Les touches envoient les messages de la
    table de la MK2 (Messages.h) : le moteur ne voit pas la difference.

    Disposition pour un clavier AZERTY. Une touche d'encodeur tenue tourne
    l'encodeur tant qu'elle est enfoncee ; une touche de bouton tenue vaut le
    bouton tenu. */
inline constexpr char turnRight[] = "AZERTYUI"; // encodeurs 1 a 8, vers la droite
inline constexpr char turnLeft[] = "QSDFGHJK";  // encodeurs 1 a 8, vers la gauche
inline constexpr char holdB = 'X'; // bouton B (CC 28) : avec les fleches, le parcours des 64 scenes. `W` (bouton A) retire en 13.D
inline constexpr int encoders = 8;

/** Les memes touches par leur place sur le clavier : codes de touche de macOS (kVK_...),
    qui ne dependent pas de la disposition. L'app lit l'etat physique des touches par ces
    codes : JUCE oublie les touches tenues des qu'une touche de modification change, donc
    `X` tenu serait perdu a l'appui de Maj. */
namespace mac
{
    inline constexpr int turnRight[encoders] { 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x10, 0x20, 0x22 }; // rangee du haut
    inline constexpr int turnLeft[encoders] { 0x00, 0x01, 0x02, 0x03, 0x05, 0x04, 0x26, 0x28 };  // rangee du milieu
    inline constexpr int holdB = 0x07;                     // la deuxieme touche de la rangee du bas
    inline constexpr int space = 0x31, enter = 0x24, backspace = 0x33;
    inline constexpr int shiftLeft = 0x38, shiftRight = 0x3C;
}

/** Pas bruts envoyes par touche d'encodeur tenue, a chaque passage de l'horloge de la
    fenetre (30 par seconde) : 240 pas par seconde, la course de 1024 pas en 4,3 s, un
    cran du choix d'une case (64 pas) en 0,27 s. */
inline constexpr int stepsPerPoll = 8;

/** Rang de l'encodeur (de 0 a 7) et sens (+1 ou -1) d'une touche lettre, en
    majuscule ou en minuscule. Faux pour toute autre touche. */
constexpr bool encoderOf (int key, int& encoder, int& direction) noexcept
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

/** Double appui sur une fleche : le fader part en butee de ce cote, comme un
    crossfader pousse d'un coup. Deux appuis du meme sens, touche relachee entre
    les deux, a moins de `doubleTapMs` l'un de l'autre. La repetition du systeme
    (touche tenue) ne compte pas, et l'appui qui la suit non plus. */
inline constexpr int doubleTapMs = 300;

class DoubleTap
{
public:
    /** Appui d'une fleche (`direction` : +1 ou -1) a l'instant `nowMs`. Vrai au second appui d'un double. */
    constexpr bool press (int direction, std::int64_t nowMs) noexcept
    {
        if (down) // repetition du systeme : la touche n'a pas ete relachee
        {
            clean = false;
            return false;
        }
        down = true;
        const bool twice = clean && direction == last && nowMs - since <= doubleTapMs;
        last = direction;
        since = nowMs;
        clean = ! twice; // un troisieme appui rapide recommence un double
        return twice;
    }
    constexpr void release() noexcept { down = false; }

private:
    bool down = false;  // une fleche est tenue
    bool clean = false; // le dernier appui etait bref et seul : il peut ouvrir un double
    int last = 0;
    std::int64_t since = 0;
};

/** Valeur d'un message relatif pour `steps` pas (de -63 a 63). */
constexpr int relative (int steps) noexcept { return cc::relativeCenter + steps; }

} // namespace misstrack::host::keyboard

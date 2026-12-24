#pragma once

#include "engine/Messages.h"
#include "host/Keys.h" // libs/host/ : la table des touches des encodeurs, commune a miss-tables

#include <cstdint>

namespace misstrack::host::keyboard
{

/** Clavier du Mac a la place de la MK2, pour essayer l'app sans elle
    (SPEC.md, « Clavier du Mac »). Les touches envoient les messages de la
    table de la MK2 (Messages.h) : le moteur ne voit pas la difference.

    Les touches des encodeurs viennent de libs/host/Keys.h ; une touche de
    bouton tenue vaut le bouton tenu. */
using ::host::keys::encoders;
using ::host::keys::turnLeft;
using ::host::keys::turnRight;
using ::host::keys::stepsPerPoll;
using ::host::keys::encoderOf;
inline constexpr char holdB = 'X'; // bouton B (CC 28) : avec les fleches, le parcours des 64 scenes. `W` (bouton A) retire en 13.D

/** Codes de touche de macOS (kVK_...) : ceux de la table commune, plus le bouton B. */
namespace mac
{
    using namespace ::host::keys::mac;
    inline constexpr int holdB = 0x07; // la deuxieme touche de la rangee du bas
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

#pragma once

#include "engine/Params.h"

#include <array>

namespace mrtrackz
{

/** Banque de 16 scenes et les deux emplacements A et B (SPEC.md, « Scenes et
    projets » et « Slice 4 »).

    Un emplacement peut etre vide (`none`, `A:--` a l'ecran) : son cote vaut
    alors la valeur courante et aucune scene de la banque n'est touchee. Vider
    un emplacement (`release`) n'est pas vider une scene (`clearAll`).

    Retouche passagere : chaque emplacement porte, par parametre, un decalage
    ajoute au verrou de la scene posee (`nudge`). Il ne s'ecrit jamais dans la
    banque et s'oublie des que l'emplacement change de scene ou se vide : la
    scene revient alors telle qu'elle a ete preparee.

    Une scene ne porte que des verrous : pour chacun des 8 parametres, une
    valeur en pas bruts, ou rien. Le crossfader interpole chaque parametre
    entre son cote A et son cote B ; un cote sans verrou vaut la valeur
    courante (regle de l'Octatrack), donc sans aucun verrou le fader ne
    touche pas le parametre. */
class Scenes final
{
public:
    static constexpr int count = 16;
    static constexpr int none = -1; // emplacement vide
    enum Side { a = 0, b = 1 };

    struct Scene
    {
        std::array<int, param::count> raw {};
        std::array<bool, param::count> locked {};
    };
    using Bank = std::array<Scene, count>;

    /** La banque telle qu'elle est rangee, sans les retouches passageres. */
    const Bank& stored() const noexcept { return bank; }
    /** Remplace la banque et les scenes en place (projet charge) ; valeurs et
        rangs sont bornes, les retouches oubliees. */
    void restore (const Bank& newBank, const std::array<int, 2>& newSlots) noexcept;

    /** Rang (de 0 a 15) de la scene en place dans l'emplacement, ou `none`. */
    int slot (int side) const noexcept { return slots[(std::size_t) side]; }
    bool empty (int side) const noexcept { return slot (side) == none; }
    /** Change la scene de l'emplacement, en crans, avec butees : vide, 01 ... 16. */
    void select (int side, int steps) noexcept;
    /** Pose la scene de rang `index` (de 0 a 15) dans l'emplacement. */
    void place (int side, int index) noexcept;
    /** La scene de rang `index` porte au moins un verrou. */
    bool used (int index) const noexcept;
    /** Vide l'emplacement ; la scene qui y etait garde ses verrous. */
    void release (int side) noexcept
    {
        slots[(std::size_t) side] = none;
        forget (side);
    }

    bool locked (int side, int index) const noexcept { return ! empty (side) && scene (side).locked[(std::size_t) index]; }
    /** Verrou tel qu'il est range dans la banque. */
    int storedValue (int side, int index) const noexcept { return empty (side) ? 0 : scene (side).raw[(std::size_t) index]; }
    /** Verrou tel qu'il se joue : celui de la banque plus la retouche de l'emplacement. */
    int lockValue (int side, int index) const noexcept { return storedValue (side, index) + offsets[(std::size_t) side][(std::size_t) index]; }
    /** Pose ou deplace un verrou, qui absorbe la retouche ; sans effet sur un emplacement vide. */
    void lock (int side, int index, int raw) noexcept;
    void clear (int side, int index) noexcept
    {
        forget (side, index);
        if (! empty (side))
            scene (side).locked[(std::size_t) index] = false;
    }
    /** Vide la scene de l'emplacement : tous ses verrous sont retires. */
    void clearAll (int side) noexcept
    {
        forget (side);
        if (! empty (side))
            scene (side).locked.fill (false);
    }

    /** Retouche passagere : decale de `steps` le verrou joue, borne a la course.
        Sans effet si le parametre n'est pas verrouille de ce cote. */
    void nudge (int side, int index, int steps) noexcept;
    /** Oublie la retouche : le verrou rejoue sa valeur de la banque. */
    void forget (int side, int index) noexcept { offsets[(std::size_t) side][(std::size_t) index] = 0; }
    void forget (int side) noexcept { offsets[(std::size_t) side].fill (0); }

    /** Valeur jouee, en pas bruts, pour la valeur courante `current` et la
        position `x` du fader (0 = butee A, 1 = butee B). */
    float blend (int index, int current, float x) const noexcept;

private:
    Scene& scene (int side) noexcept { return bank[(std::size_t) slots[(std::size_t) side]]; }
    const Scene& scene (int side) const noexcept { return bank[(std::size_t) slots[(std::size_t) side]]; }

    Bank bank {};
    std::array<std::array<int, param::count>, 2> offsets {}; // retouches passageres, par emplacement
    std::array<int, 2> slots { none, none }; // au lancement : les deux emplacements vides
};

} // namespace mrtrackz

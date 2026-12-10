#pragma once

#include "engine/Params.h"

#include <array>

namespace misstrack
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

    Une scene porte des verrous : pour chaque parametre, une valeur en pas
    bruts, ou rien. Le crossfader interpole chaque parametre entre son cote A
    et son cote B ; un cote sans verrou vaut la valeur courante (regle de
    l'Octatrack), donc sans aucun verrou le fader ne touche pas le parametre.

    Gabarit (SPEC.md, « Slice 10 ») : une scene porte aussi ses 8 cases, le
    parametre tenu par chaque encodeur. Un parametre sorti du gabarit garde
    son verrou dans la banque, mais ce verrou ne joue plus : de ce cote le
    parametre vaut son neutre. Un emplacement vide prend le gabarit de l'autre
    cote ; les deux vides, le gabarit courant : un gabarit hors scene, celui
    par defaut au lancement, qui se regle comme celui d'une scene tant que les
    deux emplacements sont vides (demande du 2026-12-10). */
class Scenes final
{
public:
    static constexpr int pageSize = 16; // une page : les 16 pads
    static constexpr int pages = 4;
    static constexpr int count = pageSize * pages; // 64 scenes par projet (4.F)
    static constexpr int none = -1; // emplacement vide
    enum Side { a = 0, b = 1 };

    struct Scene
    {
        std::array<int, param::count> raw {};
        std::array<bool, param::count> locked {};
        param::Cases cases = param::defaultCases;
    };
    using Bank = std::array<Scene, count>;

    /** Banque du lancement : la scene 01 porte les 8 parametres d'origine, les 15 autres le gabarit par defaut. */
    Scenes() noexcept { bank[0].cases = factoryCases (0); }
    /** Gabarit d'une scene vierge : celui qu'elle a au lancement et qu'elle retrouve quand on la vide. */
    static constexpr const param::Cases& factoryCases (int index) noexcept { return index == 0 ? param::legacyCases : param::defaultCases; }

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
    /** La scene de rang `index` porte au moins un verrou, ou un gabarit autre que le gabarit par defaut. */
    bool used (int index) const noexcept;
    /** Vide l'emplacement ; la scene qui y etait garde ses verrous. */
    void release (int side) noexcept
    {
        slots[(std::size_t) side] = none;
        forget (side);
    }

    /** Gabarit de l'emplacement : celui de sa scene ; vide, celui de l'autre cote, ou le gabarit courant. */
    const param::Cases& cases (int side) const noexcept;
    /** Gabarit montre par les 8 encodeurs hors A ou B tenu : celui du cote B. */
    const param::Cases& shown() const noexcept { return cases (b); }
    /** Le parametre est dans le gabarit de l'emplacement. */
    bool active (int side, int index) const noexcept;
    /** Range le parametre `index` (ou `param::none`) dans la case `position` de la
        scene en place. Un parametre n'est qu'une fois dans un gabarit : s'il tenait
        deja une autre case, les deux cases s'echangent. Emplacement vide : les deux
        vides, c'est le gabarit courant qui change ; sinon sans effet (le gabarit montre
        est celui de la scene d'en face). */
    void assign (int side, int position, int index) noexcept;
    /** Vide les cases qui tiennent un second dont le principal n'est pas dans le gabarit, puis
        tasse les cases remplies vers la gauche, dans leur ordre (pas de trou). Les verrous restent
        dans la banque. */
    void prune (int side) noexcept;
    /** Le gabarit de l'emplacement peut se regler : il a une scene, ou les deux sont vides. */
    bool editable (int side) const noexcept { return ! empty (side) || empty (1 - side); }
    /** Gabarit courant remis au gabarit par defaut (reset general, projet charge). */
    void resetLoose() noexcept { loose = param::defaultCases; }
    /** Inserts dans l'ordre de la chaine : ceux du gabarit montre dans l'ordre de ses
        cases, puis ceux du seul cote A, puis les inserts hors gabarit (au neutre, donc
        hors circuit) dans l'ordre d'avant la slice 10. */
    param::Order order() const noexcept;

    /** Un verrou joue : pose dans la scene en place, sur un parametre de son gabarit. */
    bool locked (int side, int index) const noexcept { return ! empty (side) && scene (side).locked[(std::size_t) index] && active (side, index); }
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
    /** Vide la scene de l'emplacement : tous ses verrous sont retires, son gabarit revient au gabarit par defaut. */
    void clearAll (int side) noexcept
    {
        forget (side);
        if (! empty (side))
        {
            scene (side).locked.fill (false);
            scene (side).cases = factoryCases (slot (side));
        }
    }

    /** Retouche passagere : decale de `steps` le verrou joue, borne a la course.
        Sans effet si le parametre n'est pas verrouille de ce cote. */
    void nudge (int side, int index, int steps) noexcept;
    /** Oublie la retouche : le verrou rejoue sa valeur de la banque. */
    void forget (int side, int index) noexcept { offsets[(std::size_t) side][(std::size_t) index] = 0; }
    void forget (int side) noexcept { offsets[(std::size_t) side].fill (0); }

    /** Valeur d'un cote, en pas bruts, avant le fader : le neutre si le gabarit de
        l'emplacement n'a pas le parametre, sinon son verrou, ou la valeur courante. */
    float sideValue (int side, int index, int current) const noexcept;
    /** Cible du LFO de l'emplacement (SPEC.md, « Slice 10 », 10.H) : le parametre de la
        case placee juste avant celle de `LFO`. `param::none` si le gabarit n'a pas de
        `LFO`, s'il est en case 1, ou si la case d'avant est vide ou tient `LFO2`. */
    int lfoTarget (int side) const noexcept;

    /** Valeur jouee, en pas bruts, pour la valeur courante `current` et la
        position `x` du fader (0 = butee A, 1 = butee B). `shift` : ce que le LFO de
        chaque cote ajoute a la valeur de ce cote, bornee a la course, avant le fader. */
    float blend (int index, int current, float x, const std::array<float, 2>& shift = {}) const noexcept;

private:
    Scene& scene (int side) noexcept { return bank[(std::size_t) slots[(std::size_t) side]]; }
    const Scene& scene (int side) const noexcept { return bank[(std::size_t) slots[(std::size_t) side]]; }

    Bank bank {};
    param::Cases loose = param::defaultCases; // gabarit courant, hors scene
    std::array<std::array<int, param::count>, 2> offsets {}; // retouches passageres, par emplacement
    std::array<int, 2> slots { none, none }; // au lancement : les deux emplacements vides
};

} // namespace misstrack

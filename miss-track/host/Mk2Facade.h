#pragma once

#include "engine/Engine.h"
#include "mk2/Input.h"
#include "mk2/Leds.h"

#include <array>

namespace misstrack
{

/** Facade MK2 des hotes, lue en direct (SPEC.md, « Slice 7 », 7.C) : ce que
    faisait `mr-brain/src/mr_brain/trackz.py`, sans port MIDI entre les deux.

    Sans JUCE ni acces au peripherique : evenements de la bibliotheque `mk2`
    -> commandes de la table des messages (Messages.h), et etat du moteur ->
    LED. Le fil qui tient la MK2 est dans `host/Mk2Thread`. */
namespace facade
{
    /** Une commande de la table : numero de CC et valeur, comme sur le port
        `mr-brain trackz`. */
    struct Control
    {
        int controller = 0;
        int value = 0;

        bool operator== (const Control&) const = default;
    };

    /** Commandes d'un evenement, sans allocation. Un encodeur qui saute d'un
        demi-tour donne 512 / 63 = 9 messages ; tout relacher en donne au plus
        6 boutons + 16 pads = 22. */
    class Controls
    {
    public:
        static constexpr int capacity = 32;

        int size() const noexcept { return count; }
        bool empty() const noexcept { return count == 0; }
        const Control& operator[] (int i) const noexcept { return items[(std::size_t) i]; }
        const Control* begin() const noexcept { return items.data(); }
        const Control* end() const noexcept { return items.data() + count; }

        void push (const Control& c) noexcept
        {
            if (count < capacity)
                items[(std::size_t) count++] = c;
        }

    private:
        std::array<Control, capacity> items {};
        int count = 0;
    };

    inline constexpr int relativeMax = 63; // deplacement porte par un message ; au-dela, plusieurs
    inline constexpr int pressedValue = 127;
    inline constexpr int releasedValue = 0;

    /** Deplacement relatif : 64 + n vers la droite, 64 - n vers la gauche, en
        autant de messages qu'il faut pour que leur somme le rende. */
    void relative (int controller, int delta, Controls& out) noexcept;

    /** Boutons de la facade tenus, pour les LED. */
    struct Held
    {
        bool a = false, b = false, rec = false;
    };

    /** Evenements de la MK2 -> commandes. Retient les boutons de la table et
        les pads enfonces : un pad ne donne qu'un message a la frappe et un au
        relachement, la MK2 repetant l'evenement tant que la pression bouge. */
    class Translator
    {
    public:
        /** Rien pour un bouton hors table. */
        Controls translate (const ::mk2::Event& event) noexcept;

        /** Relachement de tout ce qui est tenu : a la perte de la MK2, pour
            que le moteur ne garde pas SHIFT ou A enfonce. */
        Controls releaseAll() noexcept;

        Held held() const noexcept;

    private:
        static constexpr int buttonControls = 6; // CC 25 a 30

        std::array<bool, buttonControls> buttons {};
        std::array<bool, ::mk2::padCount> pads {};
    };

    inline constexpr std::uint8_t ledRest = 0x18;

    /** Teinte de l'emplacement : blanc en A, magenta en B. Pleine lumiere
        pour la scene en place et le bouton tenu, faible au repos. */
    inline constexpr std::array<::mk2::Rgb, 2> sideFull { { { ::mk2::ledMax, ::mk2::ledMax, ::mk2::ledMax },
                                                            { ::mk2::ledMax, 0, ::mk2::ledMax } } };
    inline constexpr std::array<::mk2::Rgb, 2> sideRest { { { ledRest, ledRest, ledRest },
                                                            { ledRest, 0, ledRest } } };

    /** Couleur faible d'une scene qui porte un verrou, par groupe de quatre
        (rangee du bas d'abord) : BEAT REPEATS rouge, STUTTER EFFECTS jaune,
        STRETCH EFFECTS vert, FILTERS bleu. */
    inline constexpr std::array<::mk2::Rgb, 4> sceneGroupDim { { { ledRest, 0, 0 },
                                                                 { ledRest, ledRest, 0 },
                                                                 { 0, ledRest, 0 },
                                                                 { 0, 0, ledRest } } };

    /** LED de la facade (4.E). REC faible au repos, plein tant qu'il est tenu.
        GROUP A et GROUP B a la teinte de leur emplacement, eteints s'il est
        vide, pleins tant qu'ils sont tenus. Un pad est eteint pour une scene
        vide, a la couleur faible de son groupe pour une scene qui porte un
        verrou, a la teinte pleine de l'emplacement pour la scene en place ;
        A ou B tenu (`status.heldSide`) : seule la scene de cet emplacement
        est en pleine lumiere. A l'emporte sur B sur un meme pad. */
    ::mk2::LedState leds (const Status& status, const Held& held) noexcept;
}

} // namespace misstrack

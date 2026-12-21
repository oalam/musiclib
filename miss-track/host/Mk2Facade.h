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
        4 boutons + 8 boutons de scene = 12. */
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
        bool rec = false;
    };

    /** Evenements de la MK2 -> commandes (SPEC.md, « Slice 13 », 13.B). Retient
        les boutons de la table et les boutons de scene enfonces. GROUP A a H :
        banques, a l'appui seulement. Les 8 boutons au-dessus des ecrans : boutons
        de scene, a l'appui et au relachement. Les pads ne donnent rien. */
    class Translator
    {
    public:
        /** Rien pour un bouton hors table. */
        Controls translate (const ::mk2::Event& event) noexcept;

        /** Relachement de tout ce qui est tenu : a la perte de la MK2, pour
            que le moteur ne garde pas SHIFT ou un bouton de scene enfonce. */
        Controls releaseAll() noexcept;

        Held held() const noexcept;

    private:
        static constexpr int buttonControls = 6; // CC 25 a 30

        std::array<bool, buttonControls> buttons {};
        std::array<bool, 8> scenes {};
    };

    inline constexpr std::uint8_t ledRest = 0x18;

    /** Bouton GROUP de la banque courante : blanc (choix de l'utilisateur, 2026-12-19). */
    inline constexpr ::mk2::Rgb bankFull { ::mk2::ledMax, ::mk2::ledMax, ::mk2::ledMax };

    /** LED de la facade (13.B). REC faible au repos, plein tant qu'il est tenu.
        GROUP A a H : celui de la banque courante en blanc, les autres eteints.
        Boutons au-dessus des ecrans, pour les 8 scenes de la banque courante :
        pleine lumiere pour la scene en place en B, faible pour une scene
        utilisee, eteint pour une vierge. Une scene en place d'une autre banque
        ne s'y voit pas. Pads eteints. */
    ::mk2::LedState leds (const Status& status, const Held& held) noexcept;
}

} // namespace misstrack

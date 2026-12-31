#pragma once

#include "host/Sequence.h"
#include "screen/Screen.h"

#include <array>
#include <string>
#include <string_view>

// Pages `TRIG1`, `TRIG2` et `SETUP` du sequenceur `SEQ` (ARBITRAGES.md,
// « Slice 33 », tranche 33.C.2), a la maniere du Digitone II (DIGITONE.md,
// « Pages TRIG, retrig, micro timing, PAGE SETUP : releve des figures ») :
// une case a la place de son encodeur, A a D sur l'ecran gauche, E a H sur le
// droit. Hors des pages d'un patch : elles lisent la sequence de la track que
// mr-brain affiche (seq::TrigView), pas le patch. Sans JUCE.
namespace misstables::host::trig
{
    enum class Page { none, trig1, trig2, setup };

    // Case de l'encodeur `encoder` (0 a 7) : un rang de seq::field, -1 pour
    // une place vide. Places laissees vides (arbitre le 2026-12-31) :
    // `LFO.T` et `FLT.T` (TRIG1, encodeurs E et F), `PTIM` et `PORT` (TRIG2,
    // G et H), que le moteur ne sait pas jouer. Le micro-decalage prend la
    // premiere case libre de la TRIG PAGE 2 du Digitone (encodeur E).
    int fieldAt(Page page, int encoder) noexcept;
    // Nom ecrit sous le dessin.
    std::string_view nameOf(int field) noexcept;
    // Pas bruts d'encodeur pour un cran de la case (host::Facade::notch = 64
    // pour une case a crans courte ; moins pour une plage longue).
    int stepsPer(int field) noexcept;

    // Vrai si la case se regle dans l'etat que `view` montre : toujours pad
    // de pas tenu ; sans pad tenu, seulement les valeurs des prochains trigs
    // (seq::Next) et la page `SETUP`.
    bool settable(int field, const seq::TrigView& view) noexcept;

    // Valeurs en clair, dans les signes de l'ecran.
    std::string noteName(int note);      // « C5 » pour 60, comme sur les machines Elektron
    std::string lengthText(float length, bool retrig); // « 0.125 », « 1 », « 24 » ; retrig : « INF » pour seq::maxLength
    std::string trackName(int track);    // « T05 », « SYN1 », « SYN2 »
    std::string valueText(int field, const seq::TrigView& view);

    // Les pas bruts des encodeurs rendus en crans de case : le reste de chaque
    // encodeur est garde d'un passage au suivant.
    class Turner
    {
    public:
        // Crans, signes, que `steps` pas bruts de l'encodeur font sur `field`.
        int notches(int encoder, int field, int steps) noexcept;
        void reset() noexcept { rest_.fill(0); }

    private:
        std::array<int, 8> rest_{};
    };

    // La page sur les deux ecrans de 256 x 64. Page none ou track -1 : rien.
    void draw(screen::Screen& left, screen::Screen& right, Page page, const seq::TrigView& view);
}

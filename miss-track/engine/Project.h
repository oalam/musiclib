#pragma once

#include "engine/Menu.h"
#include "engine/Params.h"
#include "engine/Scenes.h"

#include <array>

namespace misstrack
{

/** Contenu d'un projet (SPEC.md, « Scenes et projets » et « Slice 4 », 4.C) :
    les 16 scenes (verrous et gabarit), les scenes en place en A et en B, les reglages `FX` et les
    valeurs courantes des 8 parametres. Sans pointeur ni allocation : il passe
    tel quel du thread audio a l'hote, qui le lit et l'ecrit dans un fichier. */
struct ProjectData
{
    Scenes::Bank bank {};
    std::array<int, 2> slots { Scenes::none, Scenes::none };
    menu::Values settings = menu::initialValues();
    std::array<int, param::count> current {}; // en pas bruts
};

/** Demande du menu `PROJECT`, que l'hote execute hors du thread audio. */
struct ProjectRequest
{
    enum class Kind { none, load, save };
    Kind kind = Kind::none;
    int number = 0; // rang du projet, de 0 a 7
};

} // namespace misstrack

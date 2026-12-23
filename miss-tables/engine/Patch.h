#pragma once

#include "engine/Matrix.h"
#include "engine/Mod.h"
#include "engine/Params.h"

#include <array>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

// Patch : le son d'une partie, lu d'un fichier JSON ou les parametres sont
// ecrits par leur nom (SPEC.md, « Patchs »).
namespace misstables
{
    class PatchError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    struct Patch
    {
        std::string name;
        std::array<float, param::count> params{};
        MatrixList matrices;
        std::array<Route, numRoutes> routes{}; // profondeurs dans params (routeN.depth)
    };

    // Valeurs par defaut de la table, emplacement 1 = PARA.
    Patch defaultPatch();

    // Leve PatchError : JSON invalide, parametre inconnu, valeur hors plage,
    // table ou prereglage inconnu, plus de 8 matrices, route mal formee.
    // tableFolder : le dossier ou lire les tables de fichier que le patch cite
    // (vide : tables deja dans la banque seulement).
    Patch parsePatch(std::string_view json, const std::filesystem::path& tableFolder = {});
    // Les tables de fichier sont lues dans « tables », a cote du dossier du patch.
    Patch loadPatchFile(const std::filesystem::path& path);
}

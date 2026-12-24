#pragma once

#include "engine/Bus.h"
#include "engine/Matrix.h"
#include "engine/Mod.h"
#include "engine/Params.h"
#include "engine/Wavetable.h"

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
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
        // Liste de formes d'un operateur (SPEC.md, slice 5.C) : une table
        // faite de 1 a 8 cycles pioches dans la banque, que opN.position
        // parcourt. Nul : l'operateur lit sa table opN.table.
        std::array<std::shared_ptr<const Wavetable>, numOps> wavelists{};
        // Reglages du bus delay / reverbe (SPEC.md, slice 7.C), objet "bus"
        // facultatif. Absent : le moteur garde les siens.
        std::optional<BusParams> bus;
    };

    // Valeurs par defaut de la table, emplacement 1 = PARA.
    Patch defaultPatch();

    // Leve PatchError : JSON invalide, parametre inconnu, valeur hors plage,
    // table ou prereglage inconnu, plus de 8 matrices, route mal formee,
    // liste de formes mal formee, reglage du bus inconnu ou hors plage.
    // tableFolder : le dossier ou lire les tables de fichier que le patch cite
    // (vide : tables deja dans la banque seulement).
    Patch parsePatch(std::string_view json, const std::filesystem::path& tableFolder = {});
    // Les tables de fichier sont lues dans « tables », a cote du dossier du patch.
    Patch loadPatchFile(const std::filesystem::path& path);
}

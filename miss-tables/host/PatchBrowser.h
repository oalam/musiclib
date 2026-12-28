#pragma once

#include "screen/Screen.h"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Parcours de la bibliotheque de patchs sans JUCE (SPEC.md, « Changer de patch
// au clavier ») : le fichier voisin du patch charge, dans son dossier ou dans
// le dossier d'a cote. Ne lit que les noms : le chargement reste a l'hote.
namespace misstables::host
{
    // Patch suivant (+1) ou precedent (-1) du dossier de `current`, fichiers
    // `.json` dans l'ordre alphabetique, en boucle. Rien si `current` n'est
    // pas un fichier de patch ou s'il est seul dans son dossier.
    std::optional<std::filesystem::path> siblingPatch(const std::filesystem::path& current, int direction);

    // Premier patch du dossier suivant (+1) ou precedent (-1) : les dossiers
    // freres de celui de `current` qui tiennent au moins un `.json`, dans
    // l'ordre alphabetique, en boucle. Rien s'il n'y a pas d'autre dossier.
    // `skip` : nom d'un dossier laisse de cote (les essais, depuis la MK2), sauf
    // si c'est celui de `current`.
    std::optional<std::filesystem::path> siblingFolder(const std::filesystem::path& current, int direction,
                                                       std::string_view skip = {});

    // Liste des patchs d'une famille, pour le choix depuis la MK2 (ARBITRAGES.md,
    // « Slice 21 », 21.E) : la famille est le dossier de `current`.
    struct PatchList
    {
        std::string family;             // nom du dossier
        std::vector<std::string> names; // noms des patchs sans extension, ordre alphabetique
        int current = -1;               // rang de `current` dans `names`, -1 s'il n'y est pas
    };
    PatchList listPatches(const std::filesystem::path& current);

    // La liste sur un ecran : bandeau « P1 BASS 2/11 », puis les patchs autour
    // du patch courant, celui-ci en video inverse. `part` : 0 ou 1.
    void drawPatchList(screen::Screen& screen, const PatchList& list, int part);
}

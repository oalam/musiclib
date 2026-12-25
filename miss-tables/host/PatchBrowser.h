#pragma once

#include <filesystem>
#include <optional>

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
    std::optional<std::filesystem::path> siblingFolder(const std::filesystem::path& current, int direction);
}

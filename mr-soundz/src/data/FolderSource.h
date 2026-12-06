#pragma once

#include "data/ApiClient.h"

namespace mrsoundz
{

/** Parcours direct d'un dossier de samples, sans API ni manifeste.

    Reutilise `Cell` et `Entry` : une case est un sous-dossier qui contient
    de l'audio (`folder` relatif a la racine, vide pour la racine elle-meme),
    un candidat est un fichier (`source` = chemin absolu). */
namespace FolderSource
{
    bool isAudioFile (const juce::File&);

    /** Sous-dossiers contenant au moins un fichier audio, recursif, tries. */
    std::vector<Cell> scanFolders (const juce::File& root);

    /** Fichiers audio directement dans `directory`, en ordre naturel. */
    std::vector<Entry> listFiles (const juce::File& directory);
}

} // namespace mrsoundz

#pragma once

#include "engine/Project.h"

#include <juce_core/juce_core.h>

namespace misstrack
{

/** Projets sur le Mac : un fichier JSON par projet, `project-1.json` a
    `project-8.json`, dans `~/Library/Application Support/mr-trackz/`, et le
    numero du dernier projet charge ou sauve dans `last-project.txt`
    (SPEC.md, « Slice 4 », 4.C). Appele hors du thread audio. */
namespace projectStore
{
    /** Dossier des fichiers de l'app : projets, dernier projet, reglage audio. */
    juce::File folder();
    juce::File file (int number);
    bool save (int number, const ProjectData& data);
    /** Faux si le fichier manque ou ne se lit pas ; `data` n'est alors pas touche. */
    bool load (int number, ProjectData& data);

    /** Rang du dernier projet charge ou sauve, ou -1. */
    int last();
    void setLast (int number);
}

} // namespace misstrack

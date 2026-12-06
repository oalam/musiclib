#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace mrsoundz
{

/** Liste des dossiers de samples ajoutes par l'utilisateur, et source
    courante. Enregistree dans les reglages de l'app, hors du vault :
    `~/Library/Application Support/mr-soundz/folders.settings` sur macOS. */
class FolderList final
{
public:
    FolderList();
    explicit FolderList (const juce::File& settingsFile);

    static juce::File defaultSettingsFile();

    const juce::Array<juce::File>& folders() const noexcept { return list; }

    /** Faux si le dossier est deja dans la liste. */
    bool add (const juce::File&);
    void remove (const juce::File&);

    /** Dossier courant ; `juce::File()` : la bibliotheque du manifeste. */
    juce::File current() const noexcept { return currentFolder; }
    void setCurrent (const juce::File&);

private:
    void save();

    juce::PropertiesFile properties;
    juce::Array<juce::File> list;
    juce::File currentFolder;
};

} // namespace mrsoundz

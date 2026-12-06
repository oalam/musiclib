#pragma once

#include <juce_core/juce_core.h>

namespace mrsoundz
{

/** Resolution des chemins du disque media. Miroir de `scripts/paths.py`,
    qui fait foi : racine `MUSIC_MEDIA_ROOT` (defaut `/Volumes/xtreme`),
    marqueur `.music-media`, samples sous `Samples/`. */
class MediaPaths final
{
public:
    MediaPaths();
    explicit MediaPaths (const juce::File& mediaRoot);

    const juce::File& root() const noexcept { return mediaRoot; }

    /** Disque monte : le marqueur `.music-media` est present. */
    bool available() const;

    /** Fichier d'un sample designe par son champ `source` de l'API. Fichier
        invalide (`juce::File()`) si `source` sort du dossier des samples. */
    juce::File sampleFile (const juce::String& source) const;

private:
    juce::File mediaRoot;
};

} // namespace mrsoundz

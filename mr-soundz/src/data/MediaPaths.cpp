#include "data/MediaPaths.h"

namespace mrsoundz
{

namespace
{
    juce::File rootFromEnvironment()
    {
        const auto fromEnv = juce::SystemStats::getEnvironmentVariable ("MUSIC_MEDIA_ROOT", {});
        return juce::File (fromEnv.isNotEmpty() ? fromEnv : juce::String ("/Volumes/xtreme"));
    }
}

MediaPaths::MediaPaths() : mediaRoot (rootFromEnvironment()) {}

MediaPaths::MediaPaths (const juce::File& root) : mediaRoot (root) {}

bool MediaPaths::available() const
{
    return mediaRoot.getChildFile (".music-media").exists();
}

juce::File MediaPaths::sampleFile (const juce::String& source) const
{
    if (source.isEmpty() || juce::File::isAbsolutePath (source))
        return {};

    const auto samples = mediaRoot.getChildFile ("Samples");
    const auto file = samples.getChildFile (source);
    return file.isAChildOf (samples) ? file : juce::File();
}

} // namespace mrsoundz

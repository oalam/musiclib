#include "data/MediaPaths.h"

#include <catch2/catch_test_macros.hpp>

using mrsoundz::MediaPaths;

TEST_CASE ("un sample se resout sous Samples/", "[data][paths]")
{
    const MediaPaths paths (juce::File ("/Volumes/xtreme"));
    REQUIRE (paths.sampleFile ("packs/Kit A/BD 01.wav").getFullPathName()
             == "/Volumes/xtreme/Samples/packs/Kit A/BD 01.wav");
}

TEST_CASE ("une source qui sort du dossier des samples est refusee", "[data][paths]")
{
    const MediaPaths paths (juce::File ("/Volumes/xtreme"));
    REQUIRE (paths.sampleFile ("../Mix/audio/x.flac") == juce::File());
    REQUIRE (paths.sampleFile ("packs/../../x.wav") == juce::File());
    REQUIRE (paths.sampleFile ("/etc/hosts") == juce::File());
    REQUIRE (paths.sampleFile ("") == juce::File());
}

TEST_CASE ("le disque est present quand le marqueur existe", "[data][paths]")
{
    const auto dir = juce::File::createTempFile ("mr-soundz-media");
    dir.createDirectory();
    const MediaPaths paths (dir);

    REQUIRE_FALSE (paths.available());
    dir.getChildFile (".music-media").create();
    REQUIRE (paths.available());

    dir.deleteRecursively();
}

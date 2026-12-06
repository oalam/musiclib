cmake_minimum_required(VERSION 3.25)

# La version suit CHANGELOG.md : mineure par slice, patch pour un correctif.
project(MrSoundz VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "macOS minimal")

option(MRSOUNDZ_BUILD_AU "Construire la cible Audio Unit (macOS)" ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.6
    GIT_SHALLOW TRUE)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE Catch2)

set(MRSOUNDZ_FORMATS Standalone VST3)
if(APPLE AND MRSOUNDZ_BUILD_AU)
    list(APPEND MRSOUNDZ_FORMATS AU)
endif()

# Sources communes au plugin et aux tests (tout sauf le point d'entree du plugin).
set(MRSOUNDZ_SOURCES
    src/engine/SamplePlayer.cpp
    src/engine/SampleCache.cpp
    src/data/MediaPaths.cpp
    src/data/ApiClient.cpp
    src/data/FolderSource.cpp
    src/data/FolderList.cpp
    src/ui/WaveformView.cpp
    src/ui/BrowserView.cpp
    src/plugin/PluginProcessor.cpp
    src/plugin/PluginEditor.cpp)

juce_add_plugin(MrSoundz
    PRODUCT_NAME "mr-soundz"
    COMPANY_NAME "oalam"
    BUNDLE_ID org.oalam.mrsoundz
    PLUGIN_MANUFACTURER_CODE Oalm
    PLUGIN_CODE MrSz
    FORMATS ${MRSOUNDZ_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(MrSoundz PRIVATE ${MRSOUNDZ_SOURCES} src/plugin/PluginEntry.cpp)
target_include_directories(MrSoundz PRIVATE src)
target_compile_definitions(MrSoundz PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(MrSoundz
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Tests : memes sources, sans l'enveloppe plugin. Arborescence en miroir de src/.
enable_testing()
add_executable(mr-soundz-tests
    ${MRSOUNDZ_SOURCES}
    tests/engine/SamplePlayerTest.cpp
    tests/engine/SampleCacheTest.cpp
    tests/data/MediaPathsTest.cpp
    tests/data/ApiClientTest.cpp
    tests/data/FolderSourceTest.cpp
    tests/data/FolderListTest.cpp
    tests/ui/WaveformViewTest.cpp
    tests/plugin/PluginProcessorTest.cpp)
target_include_directories(mr-soundz-tests PRIVATE src)
target_compile_definitions(mr-soundz-tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_MODAL_LOOPS_PERMITTED=1  # runDispatchLoopUntil dans les tests
    JUCE_USE_CURL=0)
target_link_libraries(mr-soundz-tests PRIVATE
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(mr-soundz-tests)

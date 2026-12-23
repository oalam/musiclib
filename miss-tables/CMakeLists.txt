cmake_minimum_required(VERSION 3.25)

# La version suit CHANGELOG.md : mineure par slice, patch pour un correctif.
project(MissTables VERSION 0.6.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "macOS minimal")

option(MISSTABLES_BUILD_APP "Construire l'app JUCE du Mac (sinon : moteur, outils et tests seuls)" ON)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2 nlohmann_json)

set(MISSTABLES_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Moteur : C++ sans JUCE ni acces au materiel, le meme code pour le Mac et le Pi 5.
add_library(miss-tables-engine STATIC
    engine/Decimator.cpp
    engine/Matrix.cpp
    engine/Mod.cpp
    engine/Params.cpp
    engine/Patch.cpp
    engine/Synth.cpp
    engine/Voice.cpp
    engine/Wavetable.cpp)
target_include_directories(miss-tables-engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(miss-tables-engine PRIVATE nlohmann_json::nlohmann_json)
target_compile_options(miss-tables-engine PRIVATE ${MISSTABLES_WARNINGS})

# Banc de charge hors ligne (x1, x2, x4).
add_executable(miss-tables-bench bench/Bench.cpp)
target_link_libraries(miss-tables-bench PRIVATE miss-tables-engine)
target_compile_options(miss-tables-bench PRIVATE ${MISSTABLES_WARNINGS})

# Rendu d'un patch dans un fichier WAV.
add_executable(miss-tables-render tools/Render.cpp)
target_link_libraries(miss-tables-render PRIVATE miss-tables-engine)
target_compile_options(miss-tables-render PRIVATE ${MISSTABLES_WARNINGS})

# Bibliotheques partagees avec miss-track (../libs) : seule la file sans verrou
# sert ici ; la MK2 est tenue par mr-brain.
set(OALAM_LIBS_BUILD_MK2_HID OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../libs ${CMAKE_CURRENT_BINARY_DIR}/libs)

# Entre un hote et le moteur, sans JUCE : evenements de jeu, file, rendu par
# tranches. Commun a l'app Mac et, plus tard, a l'hote du Pi 5.
add_library(miss-tables-host STATIC host/Player.cpp)
target_link_libraries(miss-tables-host PUBLIC miss-tables-engine oalam-host)
target_compile_options(miss-tables-host PRIVATE ${MISSTABLES_WARNINGS})

# App Mac : sortie audio, entrees MIDI, fenetre.
if(MISSTABLES_BUILD_APP)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    juce_add_gui_app(MissTables
        PRODUCT_NAME "miss-tables"
        COMPANY_NAME "oalam"
        BUNDLE_ID org.oalam.misstables)
    target_sources(MissTables PRIVATE
        app/Main.cpp
        app/MainComponent.cpp
        app/SynthHost.cpp)
    target_include_directories(MissTables PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(MissTables PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:MissTables,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:MissTables,JUCE_VERSION>")
    target_link_libraries(MissTables
        PRIVATE
            miss-tables-host
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

enable_testing()
add_executable(miss-tables-tests
    tests/engine/DecimatorTest.cpp
    tests/engine/EnvelopeTest.cpp
    tests/engine/MatrixTest.cpp
    tests/engine/ModTest.cpp
    tests/engine/ParamsTest.cpp
    tests/engine/PatchTest.cpp
    tests/engine/SynthTest.cpp
    tests/engine/VoiceTest.cpp
    tests/engine/WavetableTest.cpp
    tests/host/PlayerTest.cpp)
target_link_libraries(miss-tables-tests PRIVATE miss-tables-host Catch2::Catch2WithMain)
target_compile_definitions(miss-tables-tests PRIVATE MISSTABLES_PATCHES="${CMAKE_CURRENT_SOURCE_DIR}/patches")
target_compile_options(miss-tables-tests PRIVATE ${MISSTABLES_WARNINGS})
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(miss-tables-tests)

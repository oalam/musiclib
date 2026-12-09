cmake_minimum_required(VERSION 3.25)

# La version suit CHANGELOG.md : mineure par slice, patch pour un correctif.
project(MrTrackz VERSION 0.17.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "macOS minimal")

option(MRTRACKZ_BUILD_MK2_HID "Construire l'acces HID a la MK2 (hidapi) et l'outil mk2-probe" ON)
option(MRTRACKZ_BUILD_APP "Construire l'app JUCE du prototype Mac (sinon : moteur et tests seuls)" ON)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

# Moteur : C++ sans JUCE ni libDaisy, le meme code ira sur la Seed3.
add_library(mr-trackz-engine STATIC
    engine/ClockFollower.cpp
    engine/Engine.cpp
    engine/LoopFx.cpp
    engine/Menu.cpp
    engine/Mk2Screens.cpp
    engine/Scenes.cpp
    engine/Screen.cpp
    engine/SlicePlayer.cpp)
target_include_directories(mr-trackz-engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(mr-trackz-engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Banc du moteur : temps de calcul par bloc, sans materiel audio. Se compile
# aussi sans CMake (cf. README, « Banc du moteur »).
add_executable(mr-trackz-bench engine/bench/Bench.cpp)
target_link_libraries(mr-trackz-bench PRIVATE mr-trackz-engine)
target_compile_options(mr-trackz-bench PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Maschine MK2 en HID, etage pur (rapports d'entree, LED, ecrans, peripherique
# derriere une poignee abstraite) : C++ sans JUCE ni moteur, teste sans materiel.
add_library(mr-trackz-mk2 STATIC
    mk2/Device.cpp
    mk2/Display.cpp
    mk2/Input.cpp
    mk2/Leds.cpp)
target_include_directories(mr-trackz-mk2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(mr-trackz-mk2 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Peripherique : la poignee par hidapi (IOKit sur Mac, hidraw sur Linux, hid.dll
# sur Windows), et mk2-probe pour verifier sur la machine.
if(MRTRACKZ_BUILD_MK2_HID)
    set(BUILD_SHARED_LIBS OFF)
    FetchContent_Declare(hidapi
        GIT_REPOSITORY https://github.com/libusb/hidapi.git
        GIT_TAG hidapi-0.15.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(hidapi)

    add_library(mr-trackz-mk2-hid STATIC mk2/Hidapi.cpp)
    target_link_libraries(mr-trackz-mk2-hid PUBLIC mr-trackz-mk2 PRIVATE hidapi::hidapi)
    target_compile_options(mr-trackz-mk2-hid PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

    add_executable(mk2-probe mk2/probe/Probe.cpp)
    target_link_libraries(mk2-probe PRIVATE mr-trackz-mk2-hid)
    target_compile_options(mk2-probe PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Facade MK2 de l'app, etage pur (evenements -> commandes de la table, etat du
# moteur -> LED) : sans JUCE ni peripherique, teste sans materiel.
add_library(mr-trackz-facade STATIC app/Mk2Facade.cpp)
target_link_libraries(mr-trackz-facade PUBLIC mr-trackz-engine mr-trackz-mk2)
target_compile_options(mr-trackz-facade PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Hote : app JUCE autonome (audio, MIDI, fenetre, MK2 en HID).
if(MRTRACKZ_BUILD_APP AND NOT MRTRACKZ_BUILD_MK2_HID)
    message(FATAL_ERROR "L'app lit la MK2 en HID : MRTRACKZ_BUILD_APP demande MRTRACKZ_BUILD_MK2_HID.")
endif()
if(MRTRACKZ_BUILD_APP)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    juce_add_gui_app(MrTrackz
        PRODUCT_NAME "mr-trackz"
        COMPANY_NAME "oalam"
        BUNDLE_ID org.oalam.mrtrackz
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "mr-trackz ecoute la sortie de la Digitakt II pour la mettre en boucle.")
    target_sources(MrTrackz PRIVATE
        app/Main.cpp
        app/AudioHost.cpp
        app/MainComponent.cpp
        app/Mk2Direct.cpp
        app/Mk2Display.cpp
        app/ProjectStore.cpp)
    target_include_directories(MrTrackz PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(MrTrackz PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:MrTrackz,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:MrTrackz,JUCE_VERSION>")
    target_link_libraries(MrTrackz
        PRIVATE
            mr-trackz-facade
            mr-trackz-mk2-hid
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

# Tests du moteur, sur signaux et clock simules, et de la bibliotheque mk2, sur
# rapports d'exemple, et de la facade de l'app. Arborescence en miroir de
# engine/, de mk2/ et de app/.
enable_testing()
add_executable(mr-trackz-tests
    tests/app/Mk2FacadeTest.cpp
    tests/engine/ClockFollowerTest.cpp
    tests/engine/EngineTest.cpp
    tests/engine/LoopFxTest.cpp
    tests/engine/MenuTest.cpp
    tests/engine/Mk2ScreensTest.cpp
    tests/engine/ScenesTest.cpp
    tests/engine/ScreenTest.cpp
    tests/engine/SlicePlayerTest.cpp
    tests/mk2/DeviceTest.cpp
    tests/mk2/DisplayTest.cpp
    tests/mk2/InputTest.cpp
    tests/mk2/LedsTest.cpp)
target_link_libraries(mr-trackz-tests PRIVATE mr-trackz-facade Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(mr-trackz-tests)

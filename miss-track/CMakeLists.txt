cmake_minimum_required(VERSION 3.25)

# La version suit CHANGELOG.md : mineure par slice, patch pour un correctif.
project(MissTrack VERSION 0.41.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "macOS minimal")

option(MISSTRACK_BUILD_MK2_HID "Construire l'acces HID a la MK2 (hidapi) et l'outil mk2-probe" ON)
option(MISSTRACK_BUILD_APP "Construire l'app JUCE du prototype Mac (sinon : moteur et tests seuls)" ON)

option(MISSTRACK_BUILD_PI "Construire miss-track-pi, l'hote du Pi sans fenetre (Linux : JACK, ALSA, hidapi)" OFF)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

# Moteur : C++ sans JUCE ni libDaisy, le meme code ira sur la Seed3.
add_library(miss-track-engine STATIC
    engine/AudioClock.cpp
    engine/ClockFollower.cpp
    engine/Engine.cpp
    engine/GrainCloud.cpp
    engine/LoopFx.cpp
    engine/Menu.cpp
    engine/Mk2Icons.cpp
    engine/Mk2Screens.cpp
    engine/Scenes.cpp
    engine/Screen.cpp
    engine/SlicePlayer.cpp)
target_include_directories(miss-track-engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(miss-track-engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Banc du moteur : temps de calcul par bloc, sans materiel audio. Se compile
# aussi sans CMake (cf. README, « Banc du moteur »).
add_executable(miss-track-bench engine/bench/Bench.cpp)
target_link_libraries(miss-track-bench PRIVATE miss-track-engine)
target_compile_options(miss-track-bench PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Maschine MK2 en HID, etage pur (rapports d'entree, LED, ecrans, peripherique
# derriere une poignee abstraite) : C++ sans JUCE ni moteur, teste sans materiel.
add_library(miss-track-mk2 STATIC
    mk2/Device.cpp
    mk2/Display.cpp
    mk2/Input.cpp
    mk2/Leds.cpp)
target_include_directories(miss-track-mk2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(miss-track-mk2 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Peripherique : la poignee par hidapi (IOKit sur Mac, hidraw sur Linux, hid.dll
# sur Windows), et mk2-probe pour verifier sur la machine.
if(MISSTRACK_BUILD_MK2_HID)
    set(BUILD_SHARED_LIBS OFF)
    FetchContent_Declare(hidapi
        GIT_REPOSITORY https://github.com/libusb/hidapi.git
        GIT_TAG hidapi-0.15.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(hidapi)

    add_library(miss-track-mk2-hid STATIC mk2/Hidapi.cpp)
    target_link_libraries(miss-track-mk2-hid PUBLIC miss-track-mk2 PRIVATE hidapi::hidapi)
    target_compile_options(miss-track-mk2-hid PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

    add_executable(mk2-probe mk2/probe/Probe.cpp)
    target_link_libraries(mk2-probe PRIVATE miss-track-mk2-hid)
    target_compile_options(mk2-probe PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Code commun aux hotes (app Mac, hote du Pi), sans JUCE ni peripherique : file
# sans verrou, case d'etat, facade MK2 (evenements -> commandes de la table,
# etat du moteur -> LED) et fil de la MK2 derriere une poignee abstraite.
find_package(Threads REQUIRED)
add_library(miss-track-host STATIC
    host/Events.cpp
    host/Mk2Facade.cpp
    host/Mk2Thread.cpp
    host/StatusCell.cpp)
target_link_libraries(miss-track-host PUBLIC miss-track-engine miss-track-mk2 Threads::Threads)
target_compile_options(miss-track-host PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Hote : app JUCE autonome (audio, MIDI, fenetre, MK2 en HID).
if(MISSTRACK_BUILD_APP AND NOT MISSTRACK_BUILD_MK2_HID)
    message(FATAL_ERROR "L'app lit la MK2 en HID : MISSTRACK_BUILD_APP demande MISSTRACK_BUILD_MK2_HID.")
endif()
if(MISSTRACK_BUILD_APP)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    juce_add_gui_app(MissTrack
        PRODUCT_NAME "miss-track"
        COMPANY_NAME "oalam"
        BUNDLE_ID org.oalam.misstrack
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "miss-track ecoute la sortie de la Digitakt II pour la mettre en boucle.")
    target_sources(MissTrack PRIVATE
        app/Main.cpp
        app/AudioHost.cpp
        app/MainComponent.cpp
        app/Mk2Display.cpp
        app/ProjectStore.cpp)
    target_include_directories(MissTrack PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(MissTrack PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:MissTrack,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:MissTrack,JUCE_VERSION>")
    target_link_libraries(MissTrack
        PRIVATE
            miss-track-host
            miss-track-mk2-hid
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

# Hote du Pi, sans fenetre : client JACK, clock de la DT2 par le sequenceur
# ALSA, MK2 en HID (SPEC.md, « Slice 8 »). Prereglage `pi`.
if(MISSTRACK_BUILD_PI)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "MISSTRACK_BUILD_PI : Linux seulement (JACK et sequenceur ALSA).")
    endif()
    if(NOT MISSTRACK_BUILD_MK2_HID)
        message(FATAL_ERROR "miss-track-pi lit la MK2 en HID : MISSTRACK_BUILD_PI demande MISSTRACK_BUILD_MK2_HID.")
    endif()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(JACK REQUIRED IMPORTED_TARGET jack)
    find_package(ALSA REQUIRED)

    add_executable(miss-track-pi
        pi/AlsaClock.cpp
        pi/JackHost.cpp
        pi/Main.cpp)
    target_link_libraries(miss-track-pi PRIVATE miss-track-host miss-track-mk2-hid PkgConfig::JACK ALSA::ALSA)
    target_compile_options(miss-track-pi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Tests du moteur, sur signaux et clock simules, et de la bibliotheque mk2, sur
# rapports d'exemple, et du code commun aux hotes. Arborescence en miroir de
# engine/, de mk2/ et de host/.
enable_testing()
add_executable(miss-track-tests
    tests/engine/AudioClockTest.cpp
    tests/engine/ClockFollowerTest.cpp
    tests/engine/EngineTest.cpp
    tests/engine/GrainCloudTest.cpp
    tests/engine/LoopFxTest.cpp
    tests/engine/MenuTest.cpp
    tests/engine/Mk2ScreensTest.cpp
    tests/engine/ScenesTest.cpp
    tests/engine/ScreenTest.cpp
    tests/engine/SlicePlayerTest.cpp
    tests/host/EventsTest.cpp
    tests/host/KeyboardTest.cpp
    tests/host/Mk2FacadeTest.cpp
    tests/host/Mk2ThreadTest.cpp
    tests/host/QueueTest.cpp
    tests/host/StatusCellTest.cpp
    tests/mk2/DeviceTest.cpp
    tests/mk2/DisplayTest.cpp
    tests/mk2/InputTest.cpp
    tests/mk2/LedsTest.cpp)
target_link_libraries(miss-track-tests PRIVATE miss-track-host Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(miss-track-tests)

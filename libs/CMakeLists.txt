cmake_minimum_required(VERSION 3.25)

# Bibliotheques partagees par miss-track et miss-tables (SPEC.md de miss-tables,
# « Bibliotheque partagee »). Se construit seule (tests) ou par add_subdirectory
# depuis un projet. La version suit CHANGELOG.md.
project(OalamLibs VERSION 0.12.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OALAM_LIBS_BUILD_MK2_HID "Construire l'acces HID a la MK2 (hidapi) et l'outil mk2-probe" ON)
option(OALAM_LIBS_BUILD_TESTS "Construire oalam-libs-tests" ${PROJECT_IS_TOP_LEVEL})

set(OALAM_LIBS_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

include(FetchContent)

# mk2 : Maschine MK2 en HID, etage pur (rapports d'entree, LED, ecrans,
# peripherique derriere une poignee abstraite), teste sans materiel.
add_library(oalam-mk2 STATIC
    mk2/Device.cpp
    mk2/Display.cpp
    mk2/Input.cpp
    mk2/Leds.cpp)
target_include_directories(oalam-mk2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(oalam-mk2 PRIVATE ${OALAM_LIBS_WARNINGS})

# Peripherique : la poignee par hidapi (IOKit sur Mac, hidraw sur Linux, hid.dll
# sur Windows), et mk2-probe pour verifier sur la machine.
if(OALAM_LIBS_BUILD_MK2_HID)
    set(BUILD_SHARED_LIBS OFF)
    FetchContent_Declare(hidapi
        GIT_REPOSITORY https://github.com/libusb/hidapi.git
        GIT_TAG hidapi-0.15.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(hidapi)

    add_library(oalam-mk2-hid STATIC mk2/Hidapi.cpp)
    target_link_libraries(oalam-mk2-hid PUBLIC oalam-mk2 PRIVATE hidapi::hidapi)
    target_compile_options(oalam-mk2-hid PRIVATE ${OALAM_LIBS_WARNINGS})

    add_executable(mk2-probe mk2/probe/Probe.cpp)
    target_link_libraries(mk2-probe PRIVATE oalam-mk2-hid)
    target_compile_options(mk2-probe PRIVATE ${OALAM_LIBS_WARNINGS})
endif()

# host : file sans verrou entre un fil et le fil audio, case d'etat dans
# l'autre sens, touches des encodeurs. En-tetes seuls.
add_library(oalam-host INTERFACE)
target_include_directories(oalam-host INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# screen : un ecran monochrome en memoire et sa police 5 x 7.
add_library(oalam-screen STATIC screen/Screen.cpp)
target_include_directories(oalam-screen PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(oalam-screen PRIVATE ${OALAM_LIBS_WARNINGS})

# fx : les effets de miss-track, une classe par effet, repris par miss-tables
# (SPEC.md de miss-tables, « Slice 7 : effets »).
add_library(oalam-fx STATIC
    fx/Ceiling.cpp
    fx/Chorus.cpp
    fx/Clip.cpp
    fx/Comb.cpp
    fx/Delay.cpp
    fx/Dist.cpp
    fx/DjFilter.cpp
    fx/Duck.cpp
    fx/Eq.cpp
    fx/Flanger.cpp
    fx/Gate.cpp
    fx/Lofi.cpp
    fx/Noise.cpp
    fx/Reverb.cpp
    fx/Svf.cpp)
target_include_directories(oalam-fx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(oalam-fx PRIVATE ${OALAM_LIBS_WARNINGS})

# Tests, en miroir de fx/, mk2/, host/ et screen/.
if(OALAM_LIBS_BUILD_TESTS)
    if(NOT TARGET Catch2::Catch2WithMain)
        FetchContent_Declare(Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.16.1
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(Catch2)
    endif()
    find_package(Threads REQUIRED)

    enable_testing()
    add_executable(oalam-libs-tests
        tests/fx/CeilingTest.cpp
        tests/fx/ClipTest.cpp
        tests/fx/DistTest.cpp
        tests/fx/EqTest.cpp
        tests/fx/FxTest.cpp
        tests/fx/LfoTest.cpp
        tests/host/ClockFollowerTest.cpp
        tests/host/QueueTest.cpp
        tests/host/StatusCellTest.cpp
        tests/mk2/DeviceTest.cpp
        tests/mk2/DisplayTest.cpp
        tests/mk2/InputTest.cpp
        tests/mk2/LedsTest.cpp
        tests/screen/FxIconsTest.cpp
        tests/screen/PenTest.cpp
        tests/screen/ScreenTest.cpp)
    target_link_libraries(oalam-libs-tests PRIVATE oalam-fx oalam-mk2 oalam-host oalam-screen Threads::Threads Catch2::Catch2WithMain)

    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(oalam-libs-tests)
endif()

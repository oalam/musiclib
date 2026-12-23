cmake_minimum_required(VERSION 3.25)

# La version suit CHANGELOG.md : mineure par slice, patch pour un correctif.
project(MissTables VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "macOS minimal")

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

enable_testing()
add_executable(miss-tables-tests
    tests/engine/DecimatorTest.cpp
    tests/engine/EnvelopeTest.cpp
    tests/engine/MatrixTest.cpp
    tests/engine/ParamsTest.cpp
    tests/engine/PatchTest.cpp
    tests/engine/SynthTest.cpp
    tests/engine/VoiceTest.cpp
    tests/engine/WavetableTest.cpp)
target_link_libraries(miss-tables-tests PRIVATE miss-tables-engine Catch2::Catch2WithMain)
target_compile_definitions(miss-tables-tests PRIVATE MISSTABLES_PATCHES="${CMAKE_CURRENT_SOURCE_DIR}/patches")
target_compile_options(miss-tables-tests PRIVATE ${MISSTABLES_WARNINGS})
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(miss-tables-tests)

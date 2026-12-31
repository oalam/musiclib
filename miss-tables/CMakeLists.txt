cmake_minimum_required(VERSION 3.25)

# La version suit CHANGELOG.md : mineure par slice, patch pour un correctif.
project(MissTables VERSION 0.102.1 LANGUAGES C CXX)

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

# Filtres : sst-filters (Surge, GPL-3.0), en-tetes seuls, avec ses deux
# dependances. Les trois sont epinglees par commit (SPEC.md, slice 4.A).
# SOURCE_SUBDIR inexistant : leurs CMakeLists ne sont pas lus, seuls les
# en-tetes servent. simde traduit le SSE de sst-filters pour ARM (Mac, Pi 5).
FetchContent_Declare(sst_filters
    GIT_REPOSITORY https://github.com/surge-synthesizer/sst-filters.git
    GIT_TAG 83ca02c12b21e66032d8e83a072a2f3258279ee8 # 2026-12-20
    SOURCE_SUBDIR _sans_cmake)
FetchContent_Declare(sst_basic_blocks
    GIT_REPOSITORY https://github.com/surge-synthesizer/sst-basic-blocks.git
    GIT_TAG 492c27f4ec46b6dadd5eaea7a4922e7f03ef3d16 # 2026-12-22
    SOURCE_SUBDIR _sans_cmake)
FetchContent_Declare(simde
    URL https://github.com/simd-everywhere/simde/archive/587e10c1bffef68b7d8691f8d35f1dbb7bb2568c.tar.gz # 2026-12-21
    URL_HASH SHA256=d5c3c6a0e58700dc2599ff12683c060108ba33404509d7735c85f53965df1640
    SOURCE_SUBDIR _sans_cmake)
FetchContent_MakeAvailable(sst_filters sst_basic_blocks simde)
add_library(miss-tables-sst INTERFACE)
target_include_directories(miss-tables-sst SYSTEM INTERFACE
    ${sst_filters_SOURCE_DIR}/include
    ${sst_basic_blocks_SOURCE_DIR}/include
    ${simde_SOURCE_DIR})

# Transformee de Fourier vectorisee (pffft, licence FFTPACK de type BSD), copiee
# dans third_party/pffft : transformee inverse du calcul de cycle (slice 27.B).
add_library(miss-tables-pffft STATIC third_party/pffft/pffft.c)
target_include_directories(miss-tables-pffft SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/pffft)

# Resonateur, corde, voix FM et reverbe de Rings et 17 moteurs de Plaits (Mutable Instruments, MIT), copies dans third_party/mutable.
add_library(miss-tables-mutable STATIC
    third_party/mutable/rings/dsp/fm_voice.cc
    third_party/mutable/rings/dsp/resonator.cc
    third_party/mutable/rings/dsp/string.cc
    third_party/mutable/rings/resources.cc
    third_party/mutable/plaits/dsp/chords/chord_bank.cc
    third_party/mutable/plaits/dsp/engine/additive_engine.cc
    third_party/mutable/plaits/dsp/engine/bass_drum_engine.cc
    third_party/mutable/plaits/dsp/engine/chord_engine.cc
    third_party/mutable/plaits/dsp/engine/grain_engine.cc
    third_party/mutable/plaits/dsp/engine/hi_hat_engine.cc
    third_party/mutable/plaits/dsp/engine/modal_engine.cc
    third_party/mutable/plaits/dsp/engine/noise_engine.cc
    third_party/mutable/plaits/dsp/engine/particle_engine.cc
    third_party/mutable/plaits/dsp/engine/snare_drum_engine.cc
    third_party/mutable/plaits/dsp/engine/speech_engine.cc
    third_party/mutable/plaits/dsp/engine/string_engine.cc
    third_party/mutable/plaits/dsp/engine/swarm_engine.cc
    third_party/mutable/plaits/dsp/engine2/chiptune_engine.cc
    third_party/mutable/plaits/dsp/engine2/six_op_engine.cc
    third_party/mutable/plaits/dsp/engine2/string_machine_engine.cc
    third_party/mutable/plaits/dsp/fm/algorithms.cc
    third_party/mutable/plaits/dsp/fm/dx_units.cc
    third_party/mutable/plaits/dsp/physical_modelling/modal_voice.cc
    third_party/mutable/plaits/dsp/physical_modelling/resonator.cc
    third_party/mutable/plaits/dsp/physical_modelling/string.cc
    third_party/mutable/plaits/dsp/physical_modelling/string_voice.cc
    third_party/mutable/plaits/dsp/speech/lpc_speech_synth.cc
    third_party/mutable/plaits/dsp/speech/lpc_speech_synth_controller.cc
    third_party/mutable/plaits/dsp/speech/lpc_speech_synth_phonemes.cc
    third_party/mutable/plaits/dsp/speech/lpc_speech_synth_words.cc
    third_party/mutable/plaits/dsp/speech/naive_speech_synth.cc
    third_party/mutable/plaits/dsp/speech/sam_speech_synth.cc
    third_party/mutable/plaits/resources.cc
    third_party/mutable/stmlib/dsp/units.cc
    third_party/mutable/stmlib/utils/random.cc)
target_include_directories(miss-tables-mutable SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mutable)
target_compile_definitions(miss-tables-mutable PUBLIC TEST)

set(MISSTABLES_WARNINGS -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

# Moteur : C++ sans JUCE ni acces au materiel, le meme code pour le Mac et le Pi 5.
add_library(miss-tables-engine STATIC
    engine/Block.cpp
    engine/blocks/Effects.cpp
    engine/blocks/Filters.cpp
    engine/blocks/FmDrum.cpp
    engine/blocks/Processors.cpp
    engine/blocks/Resonators.cpp
    engine/blocks/Sources.cpp
    engine/blocks/Swarmer.cpp
    engine/Bus.cpp
    engine/Decimator.cpp
    engine/Effects.cpp
    engine/Filters.cpp
    engine/Matrix.cpp
    engine/Mod.cpp
    engine/Params.cpp
    engine/Patch.cpp
    engine/Resonator.cpp
    engine/Scope.cpp
    engine/Source.cpp
    engine/Synth.cpp
    engine/TableBank.cpp
    engine/Voice.cpp
    engine/Wavetable.cpp)
target_include_directories(miss-tables-engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(miss-tables-engine PUBLIC oalam-fx PRIVATE nlohmann_json::nlohmann_json miss-tables-sst miss-tables-mutable miss-tables-pffft)
target_compile_options(miss-tables-engine PRIVATE ${MISSTABLES_WARNINGS})
# Calcul de cycle (slice 27.C) : sans errno pour les fonctions mathematiques,
# sinon GCC ne vectorise pas la racine du fondu. Les valeurs calculees ne
# changent pas ; limite aux deux fichiers du calcul de cycle.
if(NOT MSVC)
    set_source_files_properties(engine/Wavetable.cpp engine/blocks/Processors.cpp PROPERTIES COMPILE_OPTIONS -fno-math-errno)
endif()

# Banc de charge hors ligne (x1, x2, x4).
add_executable(miss-tables-bench bench/Bench.cpp)
target_link_libraries(miss-tables-bench PRIVATE miss-tables-engine oalam-host)
target_compile_options(miss-tables-bench PRIVATE ${MISSTABLES_WARNINGS})

# Rendu d'un patch dans un fichier WAV.
add_executable(miss-tables-render tools/Render.cpp)
target_link_libraries(miss-tables-render PRIVATE miss-tables-engine)
target_compile_options(miss-tables-render PRIVATE ${MISSTABLES_WARNINGS})

# Bibliotheques partagees avec miss-track (../libs) : seule la file sans verrou
# sert ici ; la MK2 est tenue par mr-brain.
set(OALAM_LIBS_BUILD_MK2_HID OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../libs ${CMAKE_CURRENT_BINARY_DIR}/libs)

# Vignettes des reglages (SPEC.md, « Slice 8 ») : le dessin, a part du moteur
# pour que le calcul du son ne depende pas de l'ecran, et l'outil qui sort les
# images du manuel.
add_library(miss-tables-icons-draw STATIC engine/Icons.cpp)
target_link_libraries(miss-tables-icons-draw PUBLIC miss-tables-engine oalam-screen)
target_compile_options(miss-tables-icons-draw PRIVATE ${MISSTABLES_WARNINGS})

add_executable(miss-tables-icons tools/Icons.cpp)
target_link_libraries(miss-tables-icons PRIVATE miss-tables-facade)
target_compile_options(miss-tables-icons PRIVATE ${MISSTABLES_WARNINGS})

# Entre un hote et le moteur, sans JUCE : evenements de jeu, file, rendu par
# tranches. Commun a l'app Mac et, plus tard, a l'hote du Pi 5.
add_library(miss-tables-host STATIC host/Player.cpp)
target_link_libraries(miss-tables-host PUBLIC miss-tables-engine oalam-host)
target_compile_options(miss-tables-host PRIVATE ${MISSTABLES_WARNINGS})

# Facade d'edition sans JUCE (SPEC.md, slice 8.C) : page affichee, course des
# encodeurs. A part de l'hote de jeu : elle depend du dessin des pages.
add_library(miss-tables-facade STATIC host/Facade.cpp host/PatchBrowser.cpp host/Schema.cpp host/SequenceFile.cpp host/Session.cpp host/TrigPages.cpp host/TableCatalog.cpp)
target_link_libraries(miss-tables-facade PUBLIC miss-tables-icons-draw PRIVATE nlohmann_json::nlohmann_json)
target_compile_options(miss-tables-facade PRIVATE ${MISSTABLES_WARNINGS})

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
        app/StayAwake.mm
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
            miss-tables-facade
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

enable_testing()
add_executable(miss-tables-tests
    tests/engine/BusTest.cpp
    tests/engine/DecimatorTest.cpp
    tests/engine/EffectsTest.cpp
    tests/engine/EnvelopeTest.cpp
    tests/engine/FiltersTest.cpp
    tests/engine/IconsTest.cpp
    tests/engine/MatrixTest.cpp
    tests/engine/ModTest.cpp
    tests/engine/ParamsTest.cpp
    tests/engine/PatchTest.cpp
    tests/engine/ProcessorTest.cpp
    tests/engine/ResonatorTest.cpp
    tests/engine/ScopeTest.cpp
    tests/engine/SourceTest.cpp
    tests/engine/SynthTest.cpp
    tests/engine/TableBankTest.cpp
    tests/engine/VoiceTest.cpp
    tests/engine/WavetableTest.cpp
    tests/host/FacadeTest.cpp
    tests/host/PatchBrowserTest.cpp
    tests/host/PlayerTest.cpp
    tests/host/RemoteTest.cpp
    tests/host/ScreenLinkTest.cpp
    tests/host/SequenceFileTest.cpp
    tests/host/SequenceTest.cpp
    tests/host/SchemaTest.cpp
    tests/host/SessionTest.cpp
    tests/host/TableCatalogTest.cpp
    tests/host/TrigPagesTest.cpp)
target_link_libraries(miss-tables-tests PRIVATE miss-tables-host miss-tables-facade miss-tables-icons-draw Catch2::Catch2WithMain)
# SourceTest fixe la graine du tirage au hasard de Plaits (stmlib), pour ses rendus de reference.
target_include_directories(miss-tables-tests SYSTEM PRIVATE $<TARGET_PROPERTY:miss-tables-mutable,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(miss-tables-tests PRIVATE $<TARGET_PROPERTY:miss-tables-mutable,INTERFACE_COMPILE_DEFINITIONS>)
target_compile_definitions(miss-tables-tests PRIVATE MISSTABLES_PATCHES="${CMAKE_CURRENT_SOURCE_DIR}/patches")
target_compile_options(miss-tables-tests PRIVATE ${MISSTABLES_WARNINGS})
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(miss-tables-tests)

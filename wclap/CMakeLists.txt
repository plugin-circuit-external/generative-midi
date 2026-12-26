# Generative MIDI as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs no submodules.
cmake_minimum_required(VERSION 3.25)
project(generative-midi-wclap VERSION 1.0.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="Generative MIDI" JucePlugin_Desc="Generative MIDI" JucePlugin_Manufacturer="OpenSource"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=1 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/Source")
set(BUNDLE "${CMAKE_BINARY_DIR}/generative-midi.wclap")

add_library(generative_midi_processor OBJECT "${SRC}/PluginProcessor.cpp"
    "${SRC}/Core/AlgorithmicEngine.cpp" "${SRC}/Core/EuclideanEngine.cpp" "${SRC}/Core/MIDIGenerator.cpp"
    "${SRC}/Core/PolyrhythmEngine.cpp" "${SRC}/Core/PresetManager.cpp" "${SRC}/Core/StochasticEngine.cpp"
    "${SRC}/DSP/ClockManager.cpp" "${SRC}/DSP/EventScheduler.cpp")
target_include_directories(generative_midi_processor PUBLIC "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}")
target_compile_definitions(generative_midi_processor PUBLIC
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:GENERATIVE_MIDI_HEADLESS=1>)
target_compile_options(generative_midi_processor PRIVATE -w)
target_link_libraries(generative_midi_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    add_executable(generative_midi_editor editor.cpp "${SRC}/PluginEditor.cpp" "${SRC}/UI/PresetBrowser.cpp" ${WEB_FONTS})
    target_compile_options(generative_midi_editor PRIVATE -w)
    target_link_libraries(generative_midi_editor PRIVATE generative_midi_processor)
    circuit_forge_editor(generative_midi_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(generative_midi_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(generative_midi_module PRIVATE generative_midi_processor)
    circuit_forge_module(generative_midi_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET generative_midi_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()

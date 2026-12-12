cmake_minimum_required(VERSION 3.22)
project(DeepBassCore VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "" FORCE)
endif()

include(FetchContent)

# Pin JUCE 8.0.6
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE
)

# Pin Catch2 v3.7.1
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE Catch2)

# Safe optimization flags (omitting -ffast-math so IEEE-754 NaN/Inf & ADAA differences remain exact)
add_library(deepbass_compiler_flags INTERFACE)
target_compile_options(deepbass_compiler_flags INTERFACE
    $<$<CONFIG:Release>:-O3 -fno-math-errno -fno-trapping-math>
    -Wall -Wextra -Wpedantic
)

# Target 1: Headless DSP static library (zero GUI dependency)
add_library(deepbass_dsp STATIC
    dsp/src/WavetableBank.cpp
    dsp/src/Oscillators.cpp
    dsp/src/Filters.cpp
    dsp/src/ErosionAndSaturator.cpp
    dsp/src/Modulation.cpp
    dsp/src/DeepBassEngine.cpp
)

target_include_directories(deepbass_dsp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/include
)

target_compile_definitions(deepbass_dsp PUBLIC
    JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
)

target_link_libraries(deepbass_dsp
    PUBLIC
        juce::juce_audio_basics
        juce::juce_dsp
        deepbass_compiler_flags
)

# Target 2: Catch2 unit tests
enable_testing()
add_executable(deepbass_tests
    tests/DspUnitTests.cpp
)

target_link_libraries(deepbass_tests
    PRIVATE
        deepbass_dsp
        Catch2::Catch2WithMain
)

include(CTest)
include(Catch)
catch_discover_tests(deepbass_tests)

# Target 3: Headless WAV benchmark runner (48 kHz / 24-bit WAV)
add_executable(deepbass_bench
    bench/BenchmarkRunner.cpp
)

target_link_libraries(deepbass_bench
    PRIVATE
        deepbass_dsp
        juce::juce_audio_formats
)

# Target 4: JUCE 8 VST3 & Standalone synthesizer plugin
juce_add_plugin(DeepBassCore
    COMPANY_NAME "EdgeAudio"
    BUNDLE_ID "com.edgeaudio.deepbasscore"
    PLUGIN_MANUFACTURER_CODE Edge
    PLUGIN_CODE Dbcr
    FORMATS VST3 Standalone
    PRODUCT_NAME "DeepBassCore"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
)

target_sources(DeepBassCore PRIVATE
    plugin/PluginProcessor.cpp
    plugin/PluginEditor.cpp
)

target_compile_definitions(DeepBassCore PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(DeepBassCore
    PRIVATE
        deepbass_dsp
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

if(APPLE)
    add_custom_command(TARGET DeepBassCore_VST3 POST_BUILD
        COMMAND codesign --force --deep --sign - "$ENV{HOME}/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3"
        COMMENT "Ad-hoc codesigning ~/Library/Audio/Plug-Ins/VST3/DeepBassCore.vst3 for macOS Ableton Live"
    )
endif()

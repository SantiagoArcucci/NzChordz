cmake_minimum_required(VERSION 3.22)

# Must come before project(): sets the minimum macOS version of the binary.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

project(NzChordz VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is downloaded at configure time, pinned to an exact tag (like a lockfile).
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

option(NZCHORDZ_COPY_AFTER_BUILD "Install the plugin into the system folder after building" ON)

# An "instrument" that makes no sound and sends MIDI out. Studio Pro doesn't
# load third-party MIDI effects, so this is how other tracks can take its
# MIDI output as their input.
juce_add_plugin(NzChordz
    COMPANY_NAME "Santiago Arcucci"
    BUNDLE_ID com.santiagoarcucci.nzchordz
    PLUGIN_MANUFACTURER_CODE Sarc   # same manufacturer as NzDrum
    PLUGIN_CODE Nzcz                # 4 characters, exactly one uppercase
    FORMATS VST3 Standalone
    PRODUCT_NAME "NzChordz"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Generator
    COPY_PLUGIN_AFTER_BUILD ${NZCHORDZ_COPY_AFTER_BUILD}
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

set(NZCHORDZ_SOURCES
    Source/Chord.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(NzChordz PRIVATE ${NZCHORDZ_SOURCES})

target_compile_definitions(NzChordz
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(NzChordz
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- Engine tests (no DAW needed) ----
option(NZCHORDZ_BUILD_TESTS "Build the engine tests" ON)

if(NZCHORDZ_BUILD_TESTS)
    juce_add_console_app(NzChordzTests PRODUCT_NAME "NzChordzTests")

    target_sources(NzChordzTests PRIVATE Tests/Tests.cpp ${NZCHORDZ_SOURCES})

    target_compile_definitions(NzChordzTests
        PRIVATE
            JucePlugin_Name="NzChordz"
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0)

    target_link_libraries(NzChordzTests
        PRIVATE
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

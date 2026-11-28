# How Harmo is built (decision 13 in docs/decisions.md).
#
# Three parts:
# - harmo_theory: the music theory, in plain C++ without JUCE, so it can be tested in seconds and used on its own;
# - Harmo: the app and the VST3 plugin, made with JUCE from the same code (decision 12);
# - harmo_tests: the tests of the music theory, with Catch2.
#
# JUCE and Catch2 are downloaded by CMake at a fixed version the first time Harmo is built, like npm install does.

cmake_minimum_required(VERSION 3.22)

# JUCE asks for C as well as C++ in the languages.
project(Harmo VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Building only the theory and its tests skips downloading JUCE, which is much faster.
option(HARMO_BUILD_APP "Build the app and the plugin (downloads JUCE)" ON)
option(HARMO_BUILD_TESTS "Build the tests of the music theory (downloads Catch2)" ON)

include(FetchContent)

# The music theory. It never includes JUCE (AGENTS.md).
add_library(harmo_theory STATIC
    source/theory/Interval.cpp
    source/theory/Note.cpp
    source/theory/Chord.cpp
    source/theory/Circle.cpp
    source/theory/Voicing.cpp
    source/theory/Scale.cpp
    source/theory/Describe.cpp
    source/theory/Suggest.cpp
    source/model/Song.cpp)
target_include_directories(harmo_theory PUBLIC source)

if(MSVC)
    # Lets the compiler read the source files as UTF-8, for the degree sign in "vii°".
    target_compile_options(harmo_theory PUBLIC /utf-8)
endif()

if(HARMO_BUILD_APP)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    juce_add_plugin(Harmo
        PRODUCT_NAME "Harmo"
        COMPANY_NAME "NiercoElectron"
        # DAWs recognize the plugin by these two codes: they must not change once Harmo is released.
        PLUGIN_MANUFACTURER_CODE Nrco
        PLUGIN_CODE Hrmo
        FORMATS Standalone VST3
        # An instrument: it plays the chords, takes a MIDI keyboard in and sends the chords out to the DAW.
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        VST3_CATEGORIES Instrument
        NEEDS_WEB_BROWSER FALSE
        NEEDS_CURL FALSE)

    # What JUCE runs, the same for the app and the plugin. The sound tests build it too.
    set(HARMO_PLUGIN_SOURCES
        source/plugin/PluginProcessor.cpp
        source/plugin/PluginEditor.cpp
        source/plugin/CircleComponent.cpp
        source/plugin/Preferences.cpp
        source/plugin/ShapesPanel.cpp
        source/plugin/ProgressionStrip.cpp
        source/plugin/SuggestionsPanel.cpp)
    target_sources(Harmo PRIVATE ${HARMO_PLUGIN_SOURCES})

    target_compile_definitions(Harmo PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(Harmo
        PRIVATE
            harmo_theory
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

if(HARMO_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.16.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Catch2)

    add_executable(harmo_tests
        tests/theory/IntervalTests.cpp
        tests/theory/NoteTests.cpp
        tests/theory/ChordTests.cpp
        tests/theory/CircleTests.cpp
        tests/theory/VoicingTests.cpp
        tests/theory/ScaleTests.cpp
        tests/theory/SuggestTests.cpp
        tests/model/SongTests.cpp
        tests/model/TapTempoTests.cpp
        tests/audio/ChordSchedulerTests.cpp
        tests/audio/MetronomeTests.cpp)
    target_link_libraries(harmo_tests PRIVATE harmo_theory Catch2::Catch2WithMain)

    # Each TEST_CASE becomes its own test in CTest and in VS Code's Testing panel.
    enable_testing()
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(harmo_tests)

    # The sound tests run Harmo's processor without a window or a DAW: a chord asked for must sound and go out as
    # MIDI. They build the plugin's code into a console program of their own, with JUCE.
    if(HARMO_BUILD_APP)
        juce_add_console_app(harmo_sound_tests PRODUCT_NAME "Harmo sound tests")
        target_sources(harmo_sound_tests PRIVATE tests/plugin/SoundTests.cpp tests/plugin/WindowTests.cpp ${HARMO_PLUGIN_SOURCES})
        target_compile_definitions(harmo_sound_tests PRIVATE
            JucePlugin_Name="Harmo"
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0)
        target_link_libraries(harmo_sound_tests PRIVATE
            harmo_theory
            juce::juce_audio_utils
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
            Catch2::Catch2WithMain)
        catch_discover_tests(harmo_sound_tests)
    endif()
endif()

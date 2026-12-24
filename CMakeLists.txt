cmake_minimum_required(VERSION 3.22)

project(GraintableSynth VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS Universal Binary architectures")
endif()

option(GRAINTABLE_BUILD_TESTS "Build automated DSP and audio tests" ON)
option(GRAINTABLE_BUILD_PLUGIN "Build JUCE VST3/AU/Standalone plugin targets" ON)

# ==============================================================================
# Fetch JUCE 8.0.9 (includes VST3 SDK)
# ==============================================================================
if(GRAINTABLE_BUILD_PLUGIN)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ==============================================================================
# Pure C++ DSP Core Library (no GUI dependency, fast unit testing)
# ==============================================================================
add_library(GraintableDSPCore STATIC
    Source/DSP/GraintableEngine/Graintable.cpp
    Source/DSP/GraintableEngine/GraintableLibrary.cpp
    Source/DSP/Oscillators/GraintableOscillator.cpp
    Source/DSP/Envelopes/ADSREnvelope.cpp
    Source/DSP/Modulators/Modulator.cpp
    Source/DSP/Filters/MultiModeFilter.cpp
    Source/DSP/Shaper/WaveShaper.cpp
    Source/DSP/Routing/VoiceRouter.cpp
    Source/DSP/VoiceManager/SynthVoice.cpp
    Source/DSP/VoiceManager/VoiceManager.cpp
)

target_include_directories(GraintableDSPCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

set_target_properties(GraintableDSPCore PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

if(MSVC)
    target_compile_options(GraintableDSPCore PRIVATE /W4 /O2)
else()
    target_compile_options(GraintableDSPCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ==============================================================================
# JUCE Audio Plugin Targets (VST3, AU on macOS, Standalone)
# ==============================================================================
if(GRAINTABLE_BUILD_PLUGIN)
    set(GRAINTABLE_PLUGIN_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND GRAINTABLE_PLUGIN_FORMATS AU)
    endif()

    juce_add_plugin(GraintableSynth
        COMPANY_NAME                "GraintableAudio"
        BUNDLE_ID                   "com.graintableaudio.graintablesynth"
        IS_SYNTH                    TRUE
        NEEDS_MIDI_INPUT            TRUE
        NEEDS_MIDI_OUTPUT           FALSE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD     FALSE
        PLUGIN_MANUFACTURER_CODE    Grnt
        PLUGIN_CODE                 GrMs
        FORMATS                     ${GRAINTABLE_PLUGIN_FORMATS}
        PRODUCT_NAME                "Graintable Synthesizer"
        VST3_CATEGORIES             "Instrument|Synth"
        AU_MAIN_TYPE                "kAudioUnitType_MusicDevice"
    )

    target_sources(GraintableSynth PRIVATE
        Source/Parameters/ParameterLayout.cpp
        Source/Presets/PresetManager.cpp
        Source/UI/MalstromLookAndFeel.cpp
        Source/UI/MalstromWidgets.cpp
        Source/UI/CustomComponents/CustomPanel.cpp
        Source/UI/CustomComponents/CustomKnob.cpp
        Source/UI/CustomComponents/CustomSlider.cpp
        Source/UI/CustomComponents/CustomDisplay.cpp
        Source/UI/CustomComponents/CustomButton.cpp
        Source/UI/CustomComponents/CustomLED.cpp
        Source/UI/CustomComponents/CustomEnvelope.cpp
        Source/UI/CustomComponents/CustomSelector.cpp
        Source/PluginEditor/GraintableSynthEditor.cpp
        Source/PluginProcessor/GraintableSynthProcessor.cpp
    )

    target_include_directories(GraintableSynth PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
    )

    target_compile_definitions(GraintableSynth PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_JACK=0
        JUCE_REPORT_APP_USAGE=0
    )

    target_link_libraries(GraintableSynth PRIVATE
        GraintableDSPCore
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
    )
endif()

# ==============================================================================
# Automated Tests
# ==============================================================================
if(GRAINTABLE_BUILD_TESTS)
    enable_testing()

    add_executable(GraintableDSPTests
        Tests/DSP/GraintableEngineTests.cpp
    )
    target_link_libraries(GraintableDSPTests PRIVATE GraintableDSPCore)
    add_test(NAME GraintableDSPTests COMMAND GraintableDSPTests)

    if(GRAINTABLE_BUILD_PLUGIN)
        add_executable(GraintablePluginTests
            Tests/Audio/AudioRenderTests.cpp
        )
        target_sources(GraintablePluginTests PRIVATE
            Source/Parameters/ParameterLayout.cpp
            Source/Presets/PresetManager.cpp
            Source/UI/MalstromLookAndFeel.cpp
            Source/UI/MalstromWidgets.cpp
            Source/UI/CustomComponents/CustomPanel.cpp
            Source/UI/CustomComponents/CustomKnob.cpp
            Source/UI/CustomComponents/CustomSlider.cpp
            Source/UI/CustomComponents/CustomDisplay.cpp
            Source/UI/CustomComponents/CustomButton.cpp
            Source/UI/CustomComponents/CustomLED.cpp
            Source/UI/CustomComponents/CustomEnvelope.cpp
            Source/UI/CustomComponents/CustomSelector.cpp
            Source/PluginEditor/GraintableSynthEditor.cpp
            Source/PluginProcessor/GraintableSynthProcessor.cpp
        )
        target_include_directories(GraintablePluginTests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Source
        )
        target_compile_definitions(GraintablePluginTests PRIVATE
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_PLUGINHOST_VST3=1
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_JACK=0
            JUCE_STANDALONE_APPLICATION=0
        )
        target_link_libraries(GraintablePluginTests PRIVATE
            GraintableDSPCore
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_dsp
        )
        add_test(NAME GraintablePluginTests COMMAND GraintablePluginTests)

        # ======================================================================
        # Independent Reference Audio Laboratory (Offline Analysis & Reporting)
        # ======================================================================
        add_library(GraintableAudioLabLib STATIC
            Analysis/ReferenceAudioLab.cpp
        )
        target_include_directories(GraintableAudioLabLib PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/Source
        )
        target_compile_definitions(GraintableAudioLabLib PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_STANDALONE_APPLICATION=0
        )
        target_link_libraries(GraintableAudioLabLib PUBLIC
            juce::juce_audio_formats
            juce::juce_audio_basics
            juce::juce_dsp
            juce::juce_graphics
        )

        add_executable(ReferenceAudioLab
            Analysis/main.cpp
        )
        target_link_libraries(ReferenceAudioLab PRIVATE
            GraintableAudioLabLib
        )

        add_executable(GraintableAudioLabTests
            Tests/Analysis/AudioLabTests.cpp
        )
        target_link_libraries(GraintableAudioLabTests PRIVATE
            GraintableAudioLabLib
        )
        add_test(NAME GraintableAudioLabTests COMMAND GraintableAudioLabTests)
    endif()
endif()

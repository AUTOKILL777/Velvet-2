cmake_minimum_required(VERSION 3.22)

project(Velvet2 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(VELVET2_BUILD_TESTS "Build the standalone DSP test suite" ON)
option(VELVET2_COPY_PLUGINS "Copy built plugins into the system plug-in folders" ON)
option(VELVET2_ENABLE_LTO "Use link-time optimisation for release builds" ON)
option(VELVET2_BUILD_PLUGIN_TESTS "Build the headless AudioProcessor test app" OFF)

# ---------------------------------------------------------------------------
# JUCE
# ---------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------------------
# Plug-in target
# ---------------------------------------------------------------------------
set(VELVET2_FORMATS VST3 Standalone)

if(APPLE)
    list(APPEND VELVET2_FORMATS AU)
endif()

juce_add_plugin(Velvet2
    COMPANY_NAME              "Velvet Audio Labs"
    BUNDLE_ID                 "com.velvetaudiolabs.velvet2"
    PLUGIN_MANUFACTURER_CODE  Vlvt
    PLUGIN_CODE               Vlv2
    PRODUCT_NAME              "Velvet-2"
    DESCRIPTION               "Optical leveling amplifier — vintage optical compression"
    FORMATS                   ${VELVET2_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    VST3_CATEGORIES           "Dynamics;Compressor"
    AU_MAIN_TYPE              kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD   ${VELVET2_COPY_PLUGINS}
    MICROPHONE_PERMISSION_ENABLED FALSE)

target_sources(Velvet2 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters.cpp
    Source/DSP/Velvet2Engine.cpp
    Source/Presets/FactoryPresets.cpp
    Source/Presets/PresetManager.cpp
    Source/UI/VelvetLookAndFeel.cpp
    Source/UI/KnobComponent.cpp
    Source/UI/SegmentedSwitch.cpp
    Source/UI/VintageMeter.cpp
    Source/UI/PresetBar.cpp
    Source/UI/AdvancedPanel.cpp
    Source/UI/MainPanel.cpp)

target_include_directories(Velvet2 PRIVATE Source)

target_compile_definitions(Velvet2 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    # VELVET-2 is a VST3/AU-only release: there is no legacy VST2 parameter
    # mapping to stay compatible with.
    JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Velvet2,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Velvet2,JUCE_VERSION>")

target_link_libraries(Velvet2
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

if(VELVET2_ENABLE_LTO)
    target_link_libraries(Velvet2 PUBLIC juce::juce_recommended_lto_flags)
endif()

# ---------------------------------------------------------------------------
# DSP tests (plain C++17, no JUCE)
# ---------------------------------------------------------------------------
if(VELVET2_BUILD_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif()

if(VELVET2_BUILD_PLUGIN_TESTS)
    enable_testing()
    include(Tests/add_plugin_tests.cmake)
endif()

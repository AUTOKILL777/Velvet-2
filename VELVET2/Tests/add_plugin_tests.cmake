# Headless AudioProcessor test app.
#
# Built only when -DVELVET2_BUILD_PLUGIN_TESTS=ON.  It compiles the plug-in
# sources directly (rather than linking the plug-in target) so that JUCE module
# objects are not duplicated, and it never creates the editor, so no display is
# required.

if(TARGET Velvet2 AND NOT TARGET Velvet2PluginTests)
    juce_add_console_app(Velvet2PluginTests
        PRODUCT_NAME "Velvet2PluginTests"
        NEEDS_CURL FALSE)

    target_sources(Velvet2PluginTests PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/PluginTests.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/PluginProcessor.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/PluginEditor.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/Parameters.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/DSP/Velvet2Engine.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/Presets/FactoryPresets.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/Presets/PresetManager.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/VelvetLookAndFeel.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/KnobComponent.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/SegmentedSwitch.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/VintageMeter.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/PresetBar.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/AdvancedPanel.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Source/UI/MainPanel.cpp")

    target_include_directories(Velvet2PluginTests PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../Source")

    target_compile_definitions(Velvet2PluginTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1)

    target_link_libraries(Velvet2PluginTests
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_basics
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    add_test(NAME velvet2_plugin COMMAND Velvet2PluginTests)
endif()

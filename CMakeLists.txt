cmake_minimum_required(VERSION 3.22)

project(OrionPro VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
    add_compile_options(/utf-8 /MP)
endif()

add_subdirectory(JUCE)

juce_add_binary_data(OrionProAssets
    SOURCES
        assets/UnifrakturMaguntia-Regular.ttf
)

juce_add_plugin(OrionPro
    COMPANY_NAME "Orion Audio"
    COMPANY_WEBSITE "https://orionaudio.local"
    COMPANY_EMAIL "support@orionaudio.local"
    BUNDLE_ID "com.orionaudio.orionsynthpro"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE OrAu
    PLUGIN_CODE OrPr
    FORMATS VST3 Standalone
    PRODUCT_NAME "Orion Synth Pro"
    VST3_CATEGORIES Instrument Synth
)

juce_generate_juce_header(OrionPro)

target_sources(OrionPro
    PRIVATE
        Source/Parameters.h
        Source/SynthVoice.h
        Source/Effects.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/OrionLookAndFeel.h
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_compile_definitions(OrionPro
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(OrionPro
    PRIVATE
        OrionProAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_add_console_app(OrionProVerify
    PRODUCT_NAME "OrionProVerify"
)

juce_generate_juce_header(OrionProVerify)

target_sources(OrionProVerify
    PRIVATE
        tests/VerifyMain.cpp
        Source/Parameters.h
        Source/SynthVoice.h
        Source/Effects.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/OrionLookAndFeel.h
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_compile_definitions(OrionProVerify
    PRIVATE
        JucePlugin_Name="Orion Synth Pro"
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(OrionProVerify
    PRIVATE
        OrionProAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

cmake_minimum_required(VERSION 3.22)
project(EPMOVocalChain VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

juce_add_plugin(EPMOVocalChain
    COMPANY_NAME "EPMO ENTERTAINMENT USA"
    BUNDLE_ID com.epmo.vocalchain
    PLUGIN_MANUFACTURER_CODE Epmo
    PLUGIN_CODE EpVc
    FORMATS VST3 Standalone
    PRODUCT_NAME "EPMO VOCAL CHAIN"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_add_binary_data(EPMOVocalChainData SOURCES Source/assets/epmo-logo.jpg)
target_sources(EPMOVocalChain PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(EPMOVocalChain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(EPMOVocalChain PRIVATE
    EPMOVocalChainData
    juce::juce_audio_formats
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Offline DSP test (no audio device / no GUI needed)
juce_add_console_app(EPMOVocalChainTest PRODUCT_NAME "EPMOVocalChainTest")
target_sources(EPMOVocalChainTest PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Tests/DspTest.cpp
)
target_compile_definitions(EPMOVocalChainTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JucePlugin_Name="EPMO VOCAL CHAIN"
    JucePlugin_Desc="EPMO VOCAL CHAIN"
    JucePlugin_Manufacturer="EPMO ENTERTAINMENT USA"
    JucePlugin_ManufacturerCode=0x45706d6f
    JucePlugin_PluginCode=0x45705663
    JucePlugin_IsSynth=0
    JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_EditorRequiresKeyboardFocus=0
    JucePlugin_Version=1.0.0
    JucePlugin_VersionCode=0x10000
    JucePlugin_VersionString="1.0.0"
    JucePlugin_VSTUniqueID=0x45705663
    JucePlugin_VSTCategory=kPlugCategEffect
)
target_link_libraries(EPMOVocalChainTest PRIVATE
    EPMOVocalChainData
    juce::juce_audio_formats
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

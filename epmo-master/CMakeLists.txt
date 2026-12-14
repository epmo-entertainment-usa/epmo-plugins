cmake_minimum_required(VERSION 3.22)
project(EPMOMaster VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# JUCE compartido del paquete EPMO (monorepo: ../epmo-vocal-chain/JUCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../epmo-vocal-chain/JUCE
                 ${CMAKE_CURRENT_BINARY_DIR}/JUCE)

juce_add_plugin(EPMOMaster
    COMPANY_NAME "EPMO ENTERTAINMENT USA"
    BUNDLE_ID com.epmo.master
    PLUGIN_MANUFACTURER_CODE Epmo
    PLUGIN_CODE EpMs
    FORMATS VST3 Standalone
    PRODUCT_NAME "EPMO MASTER"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)
juce_add_binary_data(EPMOMasterData SOURCES Source/assets/epmo-logo.jpg)
target_sources(EPMOMaster PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(EPMOMaster PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(EPMOMaster PRIVATE
    EPMOMasterData
    juce::juce_audio_formats juce::juce_audio_utils juce::juce_dsp
    juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

juce_add_console_app(EPMOMasterTest PRODUCT_NAME "EPMOMasterTest")
target_sources(EPMOMasterTest PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Tests/DspTest.cpp)
target_compile_definitions(EPMOMasterTest PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JucePlugin_Name="EPMO MASTER" JucePlugin_Desc="EPMO MASTER"
    JucePlugin_Manufacturer="EPMO ENTERTAINMENT USA"
    JucePlugin_ManufacturerCode=0x45706d6f JucePlugin_PluginCode=0x45704d73
    JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=0 JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JucePlugin_Version=1.0.0 JucePlugin_VersionCode=0x10000 JucePlugin_VersionString="1.0.0"
    JucePlugin_VSTUniqueID=0x45704d73 JucePlugin_VSTCategory=kPlugCategEffect)
target_link_libraries(EPMOMasterTest PRIVATE
    EPMOMasterData
    juce::juce_audio_formats juce::juce_audio_utils juce::juce_dsp
    juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

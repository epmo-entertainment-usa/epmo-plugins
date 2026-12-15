cmake_minimum_required(VERSION 3.22)
project(EPMOTunePro VERSION 2.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7)
    FetchContent_MakeAvailable(JUCE)
endif()

# Formatos: Windows = VST3 + Standalone (v1). Linux añade LV2 (sin licencia).
# CLAP: JUCE 9.0.7 no lo trae nativo (requeriría clap-juce-extensions, v2).
# AU: solo macOS con firma/notarización. AAX: licencia Avid. VST2: SDK
# discontinuado, sin vía legal para nuevos productos.
set(EPMO_FORMATS VST3 Standalone)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND EPMO_FORMATS LV2)
endif()
juce_add_plugin(EPMOTunePro
    COMPANY_NAME "EPMO ENTERTAINMENT USA"
    BUNDLE_ID com.epmo.tunepro
    PLUGIN_MANUFACTURER_CODE Epmo
    PLUGIN_CODE EpTn
    FORMATS ${EPMO_FORMATS}
    LV2URI "https://epmoentertainmentusa.example/plugins/tune-pro"
    PRODUCT_NAME "EPMO TUNE PRO"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)
juce_add_binary_data(EPMOTuneProData SOURCES Source/assets/epmo-ojo.png)
target_sources(EPMOTunePro PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(EPMOTunePro PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(EPMOTunePro PRIVATE EPMOTuneProData
    juce::juce_audio_formats juce::juce_audio_utils juce::juce_dsp
    juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

juce_add_console_app(EPMOTuneProTest PRODUCT_NAME "EPMOTuneProTest")
target_sources(EPMOTuneProTest PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Tests/DspTest.cpp)
target_compile_definitions(EPMOTuneProTest PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JucePlugin_Name="EPMO TUNE PRO" JucePlugin_Desc="EPMO TUNE PRO"
    JucePlugin_Manufacturer="EPMO ENTERTAINMENT USA"
    JucePlugin_ManufacturerCode=0x45706d6f JucePlugin_PluginCode=0x4570546e
    JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JucePlugin_Version=1.0.0 JucePlugin_VersionCode=0x10000
    JucePlugin_VersionString="1.0.0" JucePlugin_VSTUniqueID=0x4570546e
    JucePlugin_VSTCategory=kPlugCategEffect)
target_link_libraries(EPMOTuneProTest PRIVATE EPMOTuneProData
    juce::juce_audio_formats juce::juce_audio_utils juce::juce_dsp
    juce::juce_gui_basics juce::juce_gui_extra
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Capturas de interfaz para verificar solapes (solo Linux, no va al paquete)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    juce_add_console_app(EPMOTuneProUiSnapshot PRODUCT_NAME "EPMOTuneProUiSnapshot")
    target_sources(EPMOTuneProUiSnapshot PRIVATE
        Source/PluginProcessor.cpp Source/PluginEditor.cpp Tests/UiSnapshot.cpp)
    target_compile_definitions(EPMOTuneProUiSnapshot PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="EPMO TUNE PRO" JucePlugin_Desc="EPMO TUNE PRO"
        JucePlugin_Manufacturer="EPMO ENTERTAINMENT USA"
        JucePlugin_ManufacturerCode=0x45706d6f JucePlugin_PluginCode=0x4570546e
        JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
        JucePlugin_Version=2.0.0 JucePlugin_VersionCode=0x20000
        JucePlugin_VersionString="2.0.0" JucePlugin_VSTUniqueID=0x4570546e
        JucePlugin_VSTCategory=kPlugCategEffect)
    target_link_libraries(EPMOTuneProUiSnapshot PRIVATE EPMOTuneProData
        juce::juce_audio_formats juce::juce_audio_utils juce::juce_dsp
        juce::juce_gui_basics juce::juce_gui_extra
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

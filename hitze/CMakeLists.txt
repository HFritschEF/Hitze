cmake_minimum_required(VERSION 3.22)
project(Hitze VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

# JUCE wird beim ersten Konfigurieren automatisch geladen
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

option(HITZE_HEADLESS_TEST "Nur VST3 ohne X11-Erweiterungen bauen (Testumgebung ohne Desktop)" OFF)

if(HITZE_HEADLESS_TEST)
    set(HITZE_FORMATS VST3)
elseif(APPLE)
    set(HITZE_FORMATS VST3 AU Standalone)
else()
    set(HITZE_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Hitze
    COMPANY_NAME "Kontakte"
    BUNDLE_ID "de.kontakte.hitze"
    PLUGIN_MANUFACTURER_CODE Kntk
    PLUGIN_CODE Htze
    FORMATS ${HITZE_FORMATS}
    PRODUCT_NAME "Hitze"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Hitze PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Hitze PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(HITZE_HEADLESS_TEST)
    target_compile_definitions(Hitze PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_ALSA=0 JUCE_JACK=0)
endif()

target_link_libraries(Hitze
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Testhost (lädt die gebaute VST3 und prüft sie); nur bei Bedarf
option(HITZE_BUILD_TESTS "Testhost bauen" OFF)
if(HITZE_BUILD_TESTS)
    juce_add_console_app(HitzeHostTest PRODUCT_NAME "HitzeHostTest")
    target_sources(HitzeHostTest PRIVATE tests/HostTest.cpp)
    target_compile_definitions(HitzeHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(HitzeHostTest PRIVATE juce::juce_audio_processors juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags)
endif()
if(HITZE_BUILD_TESTS)
    juce_add_console_app(HitzeGuiShot PRODUCT_NAME "HitzeGuiShot")
    target_sources(HitzeGuiShot PRIVATE tests/GuiShot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(HitzeGuiShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Hitze")
    target_link_libraries(HitzeGuiShot PRIVATE juce::juce_audio_processors juce::juce_gui_basics juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()

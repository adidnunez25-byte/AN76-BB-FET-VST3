cmake_minimum_required(VERSION 3.22)
project(AN76BBFET VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Descarga JUCE automaticamente al configurar CMake
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AN76BBFET
    COMPANY_NAME "Adid Nunez Custom DSP"
    COMPANY_WEBSITE "https://github.com"
    BUNDLE_ID "com.adidnunez.an76bbfet"
    PLUGIN_MANUFACTURER_CODE AdNz
    PLUGIN_CODE An76
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3 Standalone
    PRODUCT_NAME "AN-76 BB FET"
    VST3_CATEGORIES "Fx" "Dynamics" "Compressor"
)

juce_add_binary_data(AN76Assets
    SOURCES
        Resources/adid-logo.png
        Resources/adid-badge.png
        Resources/knob-3d.png
        Resources/faceplate-wrinkle.jpg
        Resources/faceplate-steel.jpg
        Resources/faceplate-silver.jpg
        Resources/vu-meter.png
        Resources/toggle-base.png
        Resources/ratio-btn-off.png
        Resources/ratio-btn-on.png
)

juce_generate_juce_header(AN76BBFET)

target_sources(AN76BBFET
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
)

target_compile_definitions(AN76BBFET
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(AN76BBFET
    PRIVATE
        AN76Assets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

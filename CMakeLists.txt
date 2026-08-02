cmake_minimum_required(VERSION 3.22)

project(AllPassPhase VERSION 2.0.1)

add_subdirectory(juce)

if (APPLE)
    set(ALLPASS_PHASE_FORMATS AU VST3)
else()
    set(ALLPASS_PHASE_FORMATS VST3)
endif()

juce_add_plugin(AllPassPhase
    COMPANY_NAME "enummusic"
    COMPANY_WEBSITE "https://github.com/komakizhu/allpassphase-pro"
    COMPANY_EMAIL ""
    PLUGIN_MANUFACTURER_CODE Enmu
    PLUGIN_CODE Aphs
    FORMATS ${ALLPASS_PHASE_FORMATS}
    PRODUCT_NAME "allpassphase"
    DESCRIPTION "Phase dispersion effect based on repeated all-pass filters"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(AllPassPhase)

juce_add_binary_data(AllPassPhaseAssets
    SOURCES
        Assets/allpassphase_logo.png)

target_sources(AllPassPhase
    PRIVATE
        PluginProcessor.cpp
        PluginProcessor.h
        PluginEditor.cpp
        PluginEditor.h
        AllPassFilter.cpp
        AllPassFilter.h)

target_compile_definitions(AllPassPhase
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(AllPassPhase
    PRIVATE
        AllPassPhaseAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

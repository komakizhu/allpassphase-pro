cmake_minimum_required(VERSION 3.22)

project(AllPassPhase VERSION 2.1.0)

add_subdirectory(juce)

if (APPLE)
    if (NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/clap-juce-extensions/CMakeLists.txt")
        message(FATAL_ERROR
            "macOS builds require clap-juce-extensions. "
            "Clone https://github.com/free-audio/clap-juce-extensions.git "
            "with its submodules into clap-juce-extensions/.")
    endif()

    add_subdirectory(clap-juce-extensions EXCLUDE_FROM_ALL)
endif()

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

if (APPLE)
    clap_juce_extensions_plugin(TARGET AllPassPhase
        CLAP_ID "com.enummusic.allpassphase"
        CLAP_FEATURES audio-effect phaser
        CLAP_MANUAL_URL "https://github.com/komakizhu/allpassphase-pro"
        CLAP_SUPPORT_URL "https://github.com/komakizhu/allpassphase-pro/issues"
        CLAP_USE_JUCE_PARAMETER_RANGES ALL)
endif()

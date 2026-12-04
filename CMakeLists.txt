cmake_minimum_required(VERSION 3.22)

# Universal binary on macOS (Apple Silicon + Intel). Must be set before project().
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures")
    endif()
endif()

project(POP2 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(POP2_COPY_AFTER_BUILD "Copy the plug-ins into the system plug-in folders after building" OFF)
set(POP2_JUCE_DIR "" CACHE PATH "Optional path to a local JUCE checkout. If empty, JUCE 8.0.4 is downloaded.")

#-------------------------------------------------------------------------------
# JUCE
#-------------------------------------------------------------------------------
if(POP2_JUCE_DIR)
    add_subdirectory(${POP2_JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

#-------------------------------------------------------------------------------
# Plug-in
#-------------------------------------------------------------------------------
set(POP2_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND POP2_FORMATS AU)
endif()

juce_add_plugin(POP2
    COMPANY_NAME                "BUYORBEALOSER"
    BUNDLE_ID                   com.buyorbealoser.pop2
    PLUGIN_MANUFACTURER_CODE    Bobl
    PLUGIN_CODE                 Pop2
    PRODUCT_NAME                "POP2"
    DESCRIPTION                 "Rhythm game for DAW"
    FORMATS                     ${POP2_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    NEEDS_WEB_BROWSER           TRUE
    NEEDS_WEBVIEW2              TRUE
    VST3_CATEGORIES             Fx Tools
    AU_MAIN_TYPE                kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD     ${POP2_COPY_AFTER_BUILD})

# The game itself: one self-contained HTML page served to the plug-in's web view.
juce_add_binary_data(POP2_web
    HEADER_NAME PopWeb.h
    NAMESPACE   PopWeb
    SOURCES     Web/index.html)

target_sources(POP2 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(POP2 PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(POP2
    PRIVATE
        POP2_web
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

cmake_minimum_required(VERSION 3.22)

# Static MSVC runtime so the .vst3 runs on any Windows PC without extra installs
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

project(SLAB9 VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SLAB9
    COMPANY_NAME                NONGNINE
    PRODUCT_NAME                "SLAB-9"
    PLUGIN_MANUFACTURER_CODE    Nong
    PLUGIN_CODE                 Slb9
    FORMATS                     VST3 Standalone
    VST3_CATEGORIES             Fx Dynamics
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

juce_add_binary_data(SLAB9Data SOURCES
    Resources/Fonts/BebasNeue-Regular.ttf
    Resources/Fonts/BarlowCondensed-Medium.ttf)

target_sources(SLAB9 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(SLAB9 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SLAB9
    PRIVATE
        SLAB9Data
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

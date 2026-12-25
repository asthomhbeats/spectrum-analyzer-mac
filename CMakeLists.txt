cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")
project(SpectrumAnalyzer VERSION 1.0.9)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED JUCE_DIR_LOCAL)
    add_subdirectory(${JUCE_DIR_LOCAL} juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                         GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3)
if(APPLE)
    list(APPEND FORMATS AU)
endif()

juce_add_plugin(SpectrumAnalyzer
    PRODUCT_NAME "Spectrum Analyzer"
    COMPANY_NAME "Seven Phases"
    PLUGIN_MANUFACTURER_CODE Svph
    PLUGIN_CODE SPhA
    FORMATS ${FORMATS}
    VST3_CATEGORIES Fx Analyzer
    AU_MAIN_TYPE kAudioUnitType_Effect
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE)

target_sources(SpectrumAnalyzer PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(SpectrumAnalyzer PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(SpectrumAnalyzer
    PRIVATE juce::juce_audio_utils juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

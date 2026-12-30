cmake_minimum_required(VERSION 3.22)

# Universal binary (Apple Silicon + Intel). Must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

project(COPYCOW_FILTERFARM VERSION 1.14.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# JUCE: pass -DJUCE_PATH=/path/to/JUCE for a local copy, otherwise it is downloaded.
set(JUCE_PATH "" CACHE PATH "Optional path to a local JUCE checkout")
if(JUCE_PATH)
    add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(FS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FS_FORMATS AU)
endif()

option(FS_VST3_MANIFEST "Write moduleinfo.json after linking (off when building for another system)" ON)
juce_add_plugin(FilterFarm
    VST3_AUTO_MANIFEST ${FS_VST3_MANIFEST}
    COMPANY_NAME "COPYCOW"
    BUNDLE_ID com.copycow.filterfarm
    PLUGIN_MANUFACTURER_CODE Cpcw
    PLUGIN_CODE Flfm
    FORMATS ${FS_FORMATS}
    PRODUCT_NAME "CC FILTER-FARM"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Filter Modulation
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)

file(GLOB FS_PRESETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Presets/*.filterfarm")
juce_add_binary_data(FilterFarmPresets HEADER_NAME PresetData.h NAMESPACE PresetData SOURCES ${FS_PRESETS})
set_target_properties(FilterFarmPresets PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Housing picture, fonts and logo of the interface
file(GLOB FS_DESIGN CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Design/assets/*")
juce_add_binary_data(FilterFarmDesign HEADER_NAME DesignData.h NAMESPACE DesignData SOURCES ${FS_DESIGN})
set_target_properties(FilterFarmDesign PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(FS_SOURCES
    Source/PluginProcessor.cpp
    Source/PresetManager.cpp
    Source/Core/Engine.cpp
    Source/Core/Generators.cpp
    Source/UI/PluginEditor.cpp
    Source/UI/StepGrid.cpp
    Source/UI/Drawer.cpp)

set(FS_DEFINES
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)

target_sources(FilterFarm PRIVATE ${FS_SOURCES})
target_include_directories(FilterFarm PRIVATE Source)
target_compile_definitions(FilterFarm PUBLIC ${FS_DEFINES})
target_link_libraries(FilterFarm
    PRIVATE FilterFarmPresets FilterFarmDesign juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Automated tests: cmake -DFS_BUILD_TESTS=ON ... && ctest
option(FS_BUILD_TESTS "Build the test program" OFF)
if(FS_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(FilterFarmTests PRODUCT_NAME "FilterFarmTests")
    target_sources(FilterFarmTests PRIVATE ${FS_SOURCES} Tests/Tests.cpp)
    target_include_directories(FilterFarmTests PRIVATE Source)
    option(FS_TEST_UPDATE_LAMP "Test program reads updates-test.json, for pictures of the update lamp" OFF)
    target_compile_definitions(FilterFarmTests PRIVATE ${FS_DEFINES} JUCE_MODAL_LOOPS_PERMITTED=1 COPYCOW_UPDATES_OFF=$<IF:$<BOOL:${FS_TEST_UPDATE_LAMP}>,0,1>
        JucePlugin_Name="CC FILTER-FARM" JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(FilterFarmTests
        PRIVATE FilterFarmPresets FilterFarmDesign juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")   # lets the tests catch heap use on the audio thread
        target_link_options(FilterFarmTests PRIVATE -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc)
    endif()
    add_test(NAME FilterFarmTests COMMAND FilterFarmTests)
endif()

cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Apple Silicon und Intel")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Aelteste unterstuetzte macOS-Version")
endif()

project(SpaceDuck VERSION 0.9.0 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(DUCK_TESTS "Testprogramm mitbauen" ON)
set(DUCK_JUCE_DIR "" CACHE PATH "Vorhandenes JUCE verwenden statt herunterladen")

if(DUCK_JUCE_DIR)
    add_subdirectory("${DUCK_JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(formats VST3)
if(APPLE)
    list(APPEND formats AU)
endif()

juce_add_binary_data(DuckAssets SOURCES
    Resources/VT323-Regular.ttf
    Resources/BILLE-Tim-Regular-clean.ttf
    Resources/moove_metal_off.jpg
    Resources/moove_metal_on.png
    Resources/moove_wood_off.jpg
    Resources/moove_wood_on.png
    Resources/moove_fur_off.jpg
    Resources/moove_fur_on.png)

set(shared_sources
    Source/shared/DuckEditor.cpp
    Source/shared/LookAndFeel.cpp
    Source/shared/Presets.cpp)
set(space_sources
    Source/space/dsp/SpectralDucker.cpp
    Source/space/plugin/Parameters.cpp
    Source/space/plugin/PluginProcessor.cpp
    Source/space/plugin/SpacePresets.cpp
    Source/space/gui/SpectrumDisplay.cpp
    Source/space/gui/PluginEditor.cpp)

# Der Manifest-Schritt fuehrt das fertige Plugin aus, das geht beim Bauen fuer ein anderes System nicht
if(CMAKE_CROSSCOMPILING)
    set(duck_manifest FALSE)
else()
    set(duck_manifest TRUE)
endif()

function(add_duck target)
    cmake_parse_arguments(DUCK "" "NAME;VERSION;CODE;BUNDLE" "SOURCES;INCLUDES" ${ARGN})
    juce_add_plugin(${target}
        PRODUCT_NAME "${DUCK_NAME}"
        VERSION ${DUCK_VERSION}
        COMPANY_NAME "COPYCOW"
        BUNDLE_ID "${DUCK_BUNDLE}"
        PLUGIN_MANUFACTURER_CODE Tmbo
        PLUGIN_CODE ${DUCK_CODE}
        FORMATS ${formats}
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        VST3_CATEGORIES Fx Dynamics
        AU_MAIN_TYPE kAudioUnitType_Effect
        VST3_AUTO_MANIFEST ${duck_manifest}
        COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(${target} PRIVATE ${shared_sources} ${DUCK_SOURCES})
    target_include_directories(${target} PRIVATE Source ${DUCK_INCLUDES})
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE DuckAssets juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endfunction()

# Code und Bundle-ID nicht aendern, sonst finden alte Projekte das Plugin nicht
add_duck(SpaceDuck NAME "CC MOUHVE-OVER" VERSION ${PROJECT_VERSION} CODE Spdk BUNDLE com.timboletti.spaceduck
    SOURCES ${space_sources} Source/space/plugin/Entry.cpp INCLUDES Source/space)

if(DUCK_TESTS)
    enable_testing()
    # Uebersetzt dieselben Quellen noch einmal als eigenstaendiges Programm, ohne Plugin-Huelle
    juce_add_console_app(DuckTests PRODUCT_NAME "DuckTests")
    target_sources(DuckTests PRIVATE Tests/Main.cpp Tests/SpaceDuckTests.cpp
        ${shared_sources} ${space_sources})
    target_include_directories(DuckTests PRIVATE Source Source/space)
    target_compile_definitions(DuckTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 COPYCOW_UPDATES_OFF=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(DuckTests PRIVATE DuckAssets
        juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    add_test(NAME DuckTests COMMAND DuckTests)
endif()

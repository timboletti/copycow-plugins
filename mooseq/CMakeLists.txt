cmake_minimum_required(VERSION 3.22)

# Must be set before project(). Universal binary, macOS 11+.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(COPYCOW_MOOSEQ VERSION 0.5.1 LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(COPYCOW_BUILD_AU    "Also build an AU (its MIDI output is NOT usable in Ableton Live)" OFF)
option(COPYCOW_BUILD_TESTS "Build engine tests and the VST3 host test" ON)
set(COPYCOW_JUCE_PATH "" CACHE PATH "Local JUCE checkout (empty = download the pinned version)")

if(COPYCOW_JUCE_PATH)
    add_subdirectory("${COPYCOW_JUCE_PATH}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a) # 9.0.7
    FetchContent_MakeAvailable(JUCE)
endif()

# --- Engine: plain C++, no JUCE, no UI ---------------------------------------
add_library(MooseqEngine STATIC
    Source/Engine/HeldNotes.cpp
    Source/Engine/NoteOutput.cpp
    Source/Engine/Marbles.cpp
    Source/Engine/Patterns.cpp
    Source/Engine/Styles.cpp
    Source/Engine/Shaker.cpp
    Source/Engine/ArpEngine.cpp)
target_include_directories(MooseqEngine PUBLIC Source)
set_target_properties(MooseqEngine PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- Plugin ------------------------------------------------------------------
set(COPYCOW_FORMATS VST3)
if(APPLE AND COPYCOW_BUILD_AU)
    list(APPEND COPYCOW_FORMATS AU)
endif()

# IS_SYNTH + silent stereo output is deliberate: see docs/ARCHITEKTUR.md
juce_add_plugin(Mooseq
    PRODUCT_NAME                "CC MOOSEQ"
    COMPANY_NAME                "COPYCOW"
    BUNDLE_ID                   "com.copycow.mooseq"
    PLUGIN_MANUFACTURER_CODE    Cpcw
    PLUGIN_CODE                 Carp   # identifies the plugin in saved sets, never change
    FORMATS                     ${COPYCOW_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Instrument Tools
    COPY_PLUGIN_AFTER_BUILD     FALSE)

juce_add_binary_data(MooseqAssets SOURCES
    Assets/device_metall.jpg Assets/device_holz.jpg Assets/device_fell.jpg
    Assets/marble_on.png Assets/keep_on.png Assets/random_on.png
    Assets/led0.png Assets/led1.png Assets/led2.png Assets/led3.png
    Assets/led4.png Assets/led5.png Assets/led6.png Assets/led7.png
    Assets/skip_on.png Assets/mod_open_metall.png Assets/mod_open_holz.png Assets/mod_open_fell.png
    Assets/shake_metall.jpg Assets/shake_holz.jpg Assets/shake_fell.jpg
    Assets/shake_led0.png Assets/shake_led1.png Assets/shake_led2.png Assets/shake_led3.png
    Assets/shake_led4.png Assets/shake_led5.png Assets/shake_led6.png Assets/shake_led7.png
    Assets/shake_random_on.png Assets/shake_clear_on.png
    Assets/VT323-Regular.ttf)
set_target_properties(MooseqAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Mooseq PRIVATE
    Source/PluginProcessor.cpp
    Source/PatternBank.cpp
    Source/ShakeBank.cpp
    Source/MilkshakeDrawer.cpp
    Source/MapOverlay.cpp
    Source/DeviceParts.cpp
    Source/StepScreen.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Mooseq PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Mooseq
    PRIVATE MooseqEngine MooseqAssets juce::juce_audio_utils
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# --- Tests -------------------------------------------------------------------
if(COPYCOW_BUILD_TESTS)
    enable_testing()

    add_executable(EngineTests Tests/EngineTests.cpp)
    target_link_libraries(EngineTests PRIVATE MooseqEngine)
    add_test(NAME EngineTests COMMAND EngineTests)

    # Loads the finished .vst3 like a DAW does and checks what comes out of it.
    juce_add_console_app(Vst3HostTest PRODUCT_NAME "Vst3HostTest")
    target_sources(Vst3HostTest PRIVATE Tests/Vst3HostTest.cpp)
    target_compile_definitions(Vst3HostTest PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(Vst3HostTest PRIVATE
        juce::juce_audio_processors juce::juce_recommended_config_flags)
    add_dependencies(Vst3HostTest Mooseq_VST3)
    get_target_property(COPYCOW_VST3 Mooseq_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
    juce_add_console_app(UiSnapshot PRODUCT_NAME "UiSnapshot")
    target_sources(UiSnapshot PRIVATE Tests/UiSnapshot.cpp)
    target_link_libraries(UiSnapshot PRIVATE Mooseq MooseqEngine MooseqAssets juce::juce_audio_utils)

    add_test(NAME UiTest COMMAND UiSnapshot ui)

    add_test(NAME Vst3HostTest COMMAND Vst3HostTest "${COPYCOW_VST3}")
endif()

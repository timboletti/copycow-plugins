cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Aelteste unterstuetzte macOS-Version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal Binary")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
project(CopycowPitchFork VERSION 1.15.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()

option(PITCHFORK_BUILD_PLUGIN "VST3/AU bauen (benoetigt JUCE)" ON)
option(PITCHFORK_BUILD_TESTS "DSP-Tests bauen" ON)
set(PITCHFORK_EXTERNALS "" CACHE PATH "Ordner mit lokalen Kopien von JUCE, signalsmith-stretch, signalsmith-linear (sonst Download)")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
if(PITCHFORK_EXTERNALS)
  set(STRETCH_DIR "${PITCHFORK_EXTERNALS}/signalsmith-stretch")
  set(LINEAR_DIR "${PITCHFORK_EXTERNALS}/signalsmith-linear")
else()
  # SOURCE_SUBDIR zeigt ins Leere: nur herunterladen, deren CMake-Dateien nicht ausfuehren
  FetchContent_Declare(sig_stretch GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git GIT_TAG a670068d9aeb64913331d5cc29337b19a457a7df SOURCE_SUBDIR none)
  FetchContent_Declare(sig_linear GIT_REPOSITORY https://github.com/Signalsmith-Audio/linear.git GIT_TAG 7bb1c8f36794d6980080ce817c91f8da8fe56a66 SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(sig_stretch sig_linear)
  set(STRETCH_DIR "${sig_stretch_SOURCE_DIR}")
  set(LINEAR_DIR "${sig_linear_SOURCE_DIR}")
endif()

# DSP-Kern: reines C++, ohne JUCE testbar
add_library(pitchfork_dsp STATIC
  Source/dsp/Curve.cpp Source/dsp/Modulation.cpp Source/dsp/Interpolation.cpp
  Source/dsp/TimeDomainEngine.cpp Source/dsp/HybridEngine.cpp Source/dsp/VoiceColour.cpp Source/dsp/PitchForkCore.cpp)
target_include_directories(pitchfork_dsp PUBLIC Source/dsp)
target_include_directories(pitchfork_dsp SYSTEM PRIVATE "${STRETCH_DIR}" "${LINEAR_DIR}/include")
target_compile_options(pitchfork_dsp PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra $<$<CONFIG:Release>:-O3>>)

if(PITCHFORK_BUILD_TESTS)
  enable_testing()
  add_executable(pitchfork_tests Tests/DspTests.cpp)
  target_link_libraries(pitchfork_tests PRIVATE pitchfork_dsp)
  add_test(NAME dsp COMMAND pitchfork_tests)
endif()

if(PITCHFORK_BUILD_PLUGIN)
  if(PITCHFORK_EXTERNALS)
    add_subdirectory("${PITCHFORK_EXTERNALS}/JUCE" JUCE EXCLUDE_FROM_ALL)
  else()
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
  endif()

  set(FORMATS VST3)
  if(APPLE)
    list(APPEND FORMATS AU)
  endif()
  juce_add_plugin(PitchFork
    PRODUCT_NAME "CC PITCH-FORK"
    COMPANY_NAME "COPYCOW"
    BUNDLE_ID com.copycow.pitchfork
    PLUGIN_MANUFACTURER_CODE Copy
    PLUGIN_CODE Pfrk
    FORMATS ${FORMATS}
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx "Pitch Shift" Modulation
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(PitchFork PRIVATE
    Source/plugin/Parameters.cpp Source/plugin/Presets.cpp Source/plugin/PluginProcessor.cpp
    Source/ui/LookAndFeel.cpp Source/ui/Hardware.cpp Source/ui/Settings.cpp Source/ui/Milkshake.cpp Source/ui/Fields.cpp Source/ui/CurveEditor.cpp Source/ui/PluginEditor.cpp)
  # Exakte Vergleiche mit 0 und 1 sind beabsichtigt (bitgenaue Neutralstellung)
  if(NOT MSVC)
    target_compile_options(PitchFork PRIVATE -Wno-float-equal)
  endif()
  juce_add_binary_data(PitchForkAssets SOURCES Resources/VT323-Regular.ttf Resources/geraet_metall.jpg Resources/geraet_holz.jpg Resources/geraet_fell.jpg Resources/schublade_metall.jpg Resources/schublade_holz.jpg Resources/schublade_fell.jpg Resources/zustaende.png Resources/prozent.png)
  target_include_directories(PitchFork PRIVATE Source/plugin Source/ui)
  target_compile_definitions(PitchFork PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(PitchFork
    PRIVATE pitchfork_dsp PitchForkAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

  if(PITCHFORK_BUILD_TESTS)
    # Prueft Prozessor und Oberflaeche ohne DAW; schreibt auf Wunsch Screenshots
    juce_add_console_app(pitchfork_plugin_tests)
    # PluginEditor.cpp noch einmal, damit die Update-Lampe hier nicht ins Internet geht
    target_sources(pitchfork_plugin_tests PRIVATE Tests/PluginTests.cpp Source/ui/PluginEditor.cpp)
    target_compile_options(pitchfork_plugin_tests PRIVATE -Wno-macro-redefined)
    target_include_directories(pitchfork_plugin_tests PRIVATE Source/plugin Source/ui Source/dsp)
    target_compile_definitions(pitchfork_plugin_tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 COPYCOW_UPDATES_OFF=1 JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(pitchfork_plugin_tests PRIVATE PitchFork PitchForkAssets juce::juce_audio_utils)
    add_test(NAME plugin COMMAND pitchfork_plugin_tests)
  endif()
endif()

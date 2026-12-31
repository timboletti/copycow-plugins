cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
project(ZAPSTOCK VERSION 2.7.2 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(ZAP_TESTS "Build the test programs" ON)

# JUCE: use -DJUCE_DIR=/path/to/JUCE, otherwise it is downloaded
set(JUCE_DIR "" CACHE PATH "Local JUCE checkout")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(ZAP_FORMATS VST3)
if(APPLE)
  list(APPEND ZAP_FORMATS AU)
endif()
juce_add_plugin(ZAPSTOCK
  PRODUCT_NAME "CC ELECTRIC-COWBELL"
  COMPANY_NAME "COPYCOW"
  COMPANY_COPYRIGHT "COPYCOW"
  BUNDLE_ID "com.copycow.zapstock"
  PLUGIN_MANUFACTURER_CODE Copy
  PLUGIN_CODE Zapk # unchanged since the plugin was called ZAPSTOCK: Live sets keep finding it
  FORMATS ${ZAP_FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Drum Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(ZapFonts SOURCES
  Resources/BilleTim.ttf Resources/VT323.ttf Resources/title.svg Resources/badge.svg Resources/milkshake.svg Resources/percent.png Resources/nose1.jpg Resources/nose2.jpg Resources/milk_off.jpg Resources/milk_on.jpg Resources/milk_off_wood.jpg Resources/milk_on_wood.jpg Resources/panel_fur.jpg Resources/milk_off_fur.jpg Resources/milk_on_fur.jpg Resources/panel_wood.jpg Resources/panel.jpg Resources/parts.png)

set(ZAP_CORE Source/ParamDefs.cpp Source/Randomizer.cpp Source/FactoryPresets.cpp)
target_sources(ZAPSTOCK PRIVATE ${ZAP_CORE}
  Source/PluginProcessor.cpp Source/PresetManager.cpp Source/PluginEditor.cpp Source/ui/Screen.cpp Source/ui/Bell.cpp Source/ui/Controls.cpp Source/ui/Theme.cpp Source/ui/Milkshake.cpp)
target_compile_definitions(ZAPSTOCK PUBLIC
  $<$<BOOL:${ZAP_TESTS}>:JUCE_MODAL_LOOPS_PERMITTED=1> JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ZAPSTOCK PRIVATE ZapFonts juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags)
if(NOT MSVC)
  target_compile_options(ZAPSTOCK PRIVATE $<$<CONFIG:Release>:-O3> -Wall -Wextra -Wshadow -Wno-overloaded-virtual)
endif()

if(ZAP_TESTS)
  enable_testing()
  add_executable(zap_dsp_tests Tests/dsp_tests.cpp ${ZAP_CORE})
  add_test(NAME dsp COMMAND zap_dsp_tests)
  # runs against the real plugin processor and editor
  add_executable(zap_plugin_tests Tests/plugin_tests.cpp Source/PluginEditor.cpp) # the editor once more, without asking the homepage for updates
  target_link_libraries(zap_plugin_tests PRIVATE ZAPSTOCK ZapFonts juce::juce_audio_utils juce::juce_dsp)
  target_include_directories(zap_plugin_tests PRIVATE $<TARGET_PROPERTY:ZAPSTOCK,INCLUDE_DIRECTORIES>)
  target_compile_definitions(zap_plugin_tests PRIVATE COPYCOW_UPDATES_OFF=$<IF:$<BOOL:${ZAP_LAMP_PICTURE}>,0,1> $<TARGET_PROPERTY:ZAPSTOCK,COMPILE_DEFINITIONS>)
  add_test(NAME plugin COMMAND zap_plugin_tests)
endif()

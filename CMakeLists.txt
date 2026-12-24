cmake_minimum_required(VERSION 3.22)
project(Nostalgia VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Nostalgia
  COMPANY_NAME "Nostalgia" PLUGIN_MANUFACTURER_CODE Nstg PLUGIN_CODE Nos1
  FORMATS VST3 Standalone PRODUCT_NAME "nostalgia"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth)
juce_add_binary_data(NostalgiaArte SOURCES Source/fondo.png Source/fuente.ttf)
target_sources(Nostalgia PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(Nostalgia PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Nostalgia PRIVATE NostalgiaArte juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

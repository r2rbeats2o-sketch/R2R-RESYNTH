cmake_minimum_required(VERSION 3.22)
project(R2R_RESYNTH VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(R2R_RESYNTH
  COMPANY_NAME "DJ R2R"
  BUNDLE_ID "com.djr2r.resynth"
  PLUGIN_MANUFACTURER_CODE DJRR
  PLUGIN_CODE RSYN
  FORMATS VST3 Standalone
  PRODUCT_NAME "R2R RESYNTH"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(R2R_RESYNTH)

target_sources(R2R_RESYNTH PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_features(R2R_RESYNTH PRIVATE cxx_std_17)
target_compile_definitions(R2R_RESYNTH PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(R2R_RESYNTH PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  juce::juce_gui_extra
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)

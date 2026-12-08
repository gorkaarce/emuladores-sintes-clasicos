juce_add_plugin(LIRIO8
  COMPANY_NAME "Emuladores"
  PRODUCT_NAME "Lirio-8"
  PLUGIN_MANUFACTURER_CODE Emul
  PLUGIN_CODE Lri8
  FORMATS VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Synth
  MICROPHONE_PERMISSION_ENABLED TRUE)

juce_generate_juce_header(LIRIO8)

target_sources(LIRIO8 PRIVATE src/Engine.cpp src/PluginProcessor.cpp src/PluginEditor.cpp)
if(MSVC)
  target_compile_options(LIRIO8 PRIVATE /utf-8)
endif()
target_compile_definitions(LIRIO8 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(LIRIO8 PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(TARGET LIRIO8
  CLAP_ID "com.emuladores.lirio8"
  CLAP_FEATURES instrument synthesizer stereo)


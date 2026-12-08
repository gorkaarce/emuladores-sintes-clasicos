juce_add_plugin(PERKUSIO
  COMPANY_NAME "Emuladores"
  PRODUCT_NAME "Perkusio-16"
  PLUGIN_MANUFACTURER_CODE Emul
  PLUGIN_CODE Prk6
  FORMATS VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Drum
  MICROPHONE_PERMISSION_ENABLED FALSE)

juce_generate_juce_header(PERKUSIO)

target_sources(PERKUSIO PRIVATE src/Engine.cpp src/PluginProcessor.cpp src/PluginEditor.cpp)
if(MSVC)
  target_compile_options(PERKUSIO PRIVATE /utf-8)
endif()
target_compile_definitions(PERKUSIO PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(PERKUSIO PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(TARGET PERKUSIO
  CLAP_ID "com.emuladores.perkusio"
  CLAP_FEATURES instrument drum-machine stereo)

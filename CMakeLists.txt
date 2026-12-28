cmake_minimum_required(VERSION 3.22)
project(ToneHunterVST3 VERSION 0.1.0)

# JUCE is fetched automatically during configuration.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

function(add_tonehunter_plugin target code display_name is_reference)
    juce_add_plugin(${target}
        COMPANY_NAME "ToneHunter Audio"
        BUNDLE_ID "com.tonehunter.${target}"
        PLUGIN_MANUFACTURER_CODE ThAu
        PLUGIN_CODE ${code}
        FORMATS VST3
        PRODUCT_NAME "${display_name}"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(${target} PRIVATE Source/PluginProcessor.cpp Source/PluginProcessor.h)
    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        TONEHUNTER_REFERENCE=${is_reference})
    target_link_libraries(${target} PRIVATE
        juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
endfunction()

add_tonehunter_plugin(ToneHunterReference THRf "ToneHunter Reference" 1)
add_tonehunter_plugin(ToneHunterMatcher THMt "ToneHunter Matcher" 0)

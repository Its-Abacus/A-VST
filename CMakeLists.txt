cmake_minimum_required(VERSION 3.22)

# OBJC/OBJCXX are only needed for the AU wrapper, and AU only builds on
# Apple platforms in the first place - requesting those languages on
# Windows would make this project() call itself fail (MSVC has no
# Objective-C++ compiler), so both are gated behind APPLE.
if(APPLE)
    project(ClaudeVST VERSION 0.1.0 LANGUAGES C CXX OBJC OBJCXX)
else()
    project(ClaudeVST VERSION 0.1.0 LANGUAGES C CXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

if(APPLE)
    set(CLAUDEVST_FORMATS AU VST3 Standalone)
else()
    set(CLAUDEVST_FORMATS VST3 Standalone)
endif()

juce_add_plugin(ClaudeVST
    COMPANY_NAME "ClaudeVST"
    PLUGIN_MANUFACTURER_CODE Cvst
    PLUGIN_CODE Wtb1
    FORMATS ${CLAUDEVST_FORMATS}
    PRODUCT_NAME "ClaudeVST"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE)

juce_generate_juce_header(ClaudeVST)

target_sources(ClaudeVST PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ComputerKeyboardBar.cpp
    Source/Parameters/ParameterLayout.cpp
    Source/Parameters/Presets.cpp
    Source/DSP/Wavetable/WavetableGenerator.cpp
    Source/DSP/Wavetable/WavetableOscillator.cpp
    Source/DSP/Filter/SynthFilter.cpp
    Source/DSP/Voice/SynthSound.cpp
    Source/DSP/Voice/OscillatorSlot.cpp
    Source/DSP/Voice/SynthVoice.cpp
    Source/DSP/Modulation/LFO.cpp
    Source/DSP/Modulation/ModulationDestinations.cpp
    Source/DSP/Modulation/ModulationMatrix.cpp
    Source/DSP/Distortion/Distortion.cpp
    Source/DSP/Effects/ChorusEffect.cpp
    Source/DSP/Effects/DelayEffect.cpp
    Source/DSP/Effects/ReverbEffect.cpp
    Source/DSP/Effects/BitcrushEffect.cpp
    Source/UI/ClaudeVSTLookAndFeel.cpp
    Source/UI/WavetableDisplay.cpp
    Source/UI/EnvelopeDisplay.cpp
    Source/UI/LFODisplay.cpp
    Source/UI/FilterResponseDisplay.cpp
    Source/UI/ControlRowHelpers.cpp
    Source/UI/PresetBar.cpp
    Source/UI/SectionPanel.cpp)

target_include_directories(ClaudeVST PRIVATE Source)

target_compile_definitions(ClaudeVST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ClaudeVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(CLAUDEVST_BUILD_TESTS "Build DSP unit tests" ON)
if(CLAUDEVST_BUILD_TESTS)
    add_subdirectory(Tests)
endif()

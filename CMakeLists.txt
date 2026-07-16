cmake_minimum_required(VERSION 3.22)

# OBJC/OBJCXX are only needed for the AU wrapper, and AU only builds on
# Apple platforms in the first place - requesting those languages on
# Windows would make this project() call itself fail (MSVC has no
# Objective-C++ compiler), so both are gated behind APPLE.
if(APPLE)
    project(A-VST VERSION 0.1.0 LANGUAGES C CXX OBJC OBJCXX)
else()
    project(A-VST VERSION 0.1.0 LANGUAGES C CXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

if(APPLE)
    set(A_VST_FORMATS AU VST3 Standalone)
else()
    set(A_VST_FORMATS VST3 Standalone)
endif()

juce_add_plugin(A-VST
    COMPANY_NAME "A-VST"
    PLUGIN_MANUFACTURER_CODE Cvst
    PLUGIN_CODE Wtb1
    FORMATS ${A_VST_FORMATS}
    PRODUCT_NAME "A-VST"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE)

juce_generate_juce_header(A-VST)

target_sources(A-VST PRIVATE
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
    Source/UI/AVSTLookAndFeel.cpp
    Source/UI/WavetableDisplay.cpp
    Source/UI/EnvelopeDisplay.cpp
    Source/UI/LFODisplay.cpp
    Source/UI/FilterResponseDisplay.cpp
    Source/UI/ControlRowHelpers.cpp
    Source/UI/PresetBar.cpp
    Source/UI/SectionPanel.cpp)

target_include_directories(A-VST PRIVATE Source)

target_compile_definitions(A-VST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(A-VST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(A_VST_BUILD_TESTS "Build DSP unit tests" ON)
if(A_VST_BUILD_TESTS)
    add_subdirectory(Tests)
endif()

#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "ComputerKeyboardBar.h"
#include "UI/ClaudeVSTLookAndFeel.h"
#include "UI/SectionPanel.h"
#include "UI/PresetBar.h"

// Serum-inspired UI: a persistent left sidebar holding the effects rack
// (Distortion/Chorus/Delay/Reverb/Bitcrush - deliberately NOT a second tab,
// so it's always visible alongside the synthesis controls) and a scrollable
// main area with the oscillators (each with a live wavetable display),
// filter (with a response-curve display), envelopes and LFOs (each with a
// visual shape preview), a mod matrix, and macros. A preset bar and the
// computer-keyboard/piano-keyboard controls from Milestone 7 sit across the
// top.
//
// Scope notes carried over from planning:
//  - Mod-matrix assignment is still via Source/Destination combo boxes, not
//    drag-and-drop onto a knob (see ControlRowHelpers::ModulatableSlider for
//    the ring indicator that *is* implemented).
//  - Wavetable/LFO displays reflect the raw parameter value, not the
//    per-voice value after mod-matrix modulation (see WavetableDisplay.h).
class ClaudeVSTAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit ClaudeVSTAudioProcessorEditor (ClaudeVSTAudioProcessor&);
    ~ClaudeVSTAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;   // drives the mod-ring indicator refresh

    // The synthesis controls, laid out at their natural (taller than the
    // window) height and placed inside a scrolling Viewport.
    class MainContent : public juce::Component
    {
    public:
        explicit MainContent (ClaudeVSTAudioProcessor& processorToUse);
        void resized() override;

        std::vector<ControlRowHelpers::Row*> getAllRowPointers();

    private:
        std::vector<std::unique_ptr<SectionPanel>> panels;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainContent)
    };

    // The effects rack, in its own scrolling Viewport so it can hold all 5
    // effects at a readable size regardless of the window height.
    class EffectsSidebar : public juce::Component
    {
    public:
        explicit EffectsSidebar (ClaudeVSTAudioProcessor& processorToUse);
        void resized() override;

        std::vector<ControlRowHelpers::Row*> getAllRowPointers();

    private:
        std::vector<std::unique_ptr<SectionPanel>> panels;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectsSidebar)
    };

    ClaudeVSTLookAndFeel lookAndFeel;
    ClaudeVSTAudioProcessor& processorRef;

    PresetBar presetBar;
    ComputerKeyboardBar keyboardBar;
    juce::MidiKeyboardComponent pianoKeyboard;

    EffectsSidebar sidebar;
    juce::Viewport sidebarViewport;

    MainContent content;
    juce::Viewport contentViewport;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClaudeVSTAudioProcessorEditor)
};

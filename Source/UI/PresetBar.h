#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "../PluginProcessor.h"

// In-plugin preset browser: a dropdown listing every factory preset
// (Presets::getFactoryPresets(), grouped into category sections) plus any
// user-saved presets (AVSTAudioProcessor::getUserPresetNames()), backed
// by the standard AudioProcessor program API, with prev/next navigation and
// a Save button for writing the current state out as a new user preset.
//
// The Rand button is deliberately not a dropdown entry: unlike a real
// preset it should give a *different* result every time it's clicked, which
// doesn't fit the program-index model prev/next and the dropdown share - it
// just calls AVSTAudioProcessor::randomizeAllParameters() directly.
class PresetBar : public juce::Component,
                   private juce::Timer
{
public:
    explicit PresetBar (AVSTAudioProcessor& processorToUse);
    ~PresetBar() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshList();
    void refreshSelection();
    void goToPrevious();
    void goToNext();
    void promptToSave();

    AVSTAudioProcessor& processorRef;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Save" }, randomButton { "Rand" };
    int lastProgramIndex = -1;
    int lastNumPrograms = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
};

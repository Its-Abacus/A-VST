#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

// Approximate frequency-response curve for the current filter type/cutoff/
// resonance. Uses closed-form 2-pole resonant filter magnitude formulas
// (the standard analog-prototype approximations) rather than literally
// evaluating SynthFilter's actual coefficients - close enough to be a useful
// visual guide to what turning the knobs does, not a measurement tool.
class FilterResponseDisplay : public juce::Component,
                               private juce::Timer
{
public:
    FilterResponseDisplay (juce::AudioProcessorValueTreeState& stateToUse,
                            juce::String filterTypeParamId, juce::String cutoffParamId,
                            juce::String resonanceParamId);
    ~FilterResponseDisplay() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    juce::AudioProcessorValueTreeState& state;
    juce::String typeId, cutoffId, resonanceId;
    int lastType = -1;
    float lastCutoff = -1.0f, lastResonance = -1.0f;
};

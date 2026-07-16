#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

// Visual ADSR shape, redrawn live as the Attack/Decay/Sustain/Release knobs
// move. Segment widths use a log scale (not literal seconds) so both very
// short (1ms) and very long (5s) stage times stay visually legible in the
// same fixed-width display - a literal time axis would make short stages
// invisible whenever a long one is also present.
class EnvelopeDisplay : public juce::Component,
                         private juce::Timer
{
public:
    EnvelopeDisplay (juce::AudioProcessorValueTreeState& stateToUse,
                      juce::String attackParamId, juce::String decayParamId,
                      juce::String sustainParamId, juce::String releaseParamId);
    ~EnvelopeDisplay() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    juce::AudioProcessorValueTreeState& state;
    juce::String attackId, decayId, sustainId, releaseId;
    float lastAttack = -1.0f, lastDecay = -1.0f, lastSustain = -1.0f, lastRelease = -1.0f;
};

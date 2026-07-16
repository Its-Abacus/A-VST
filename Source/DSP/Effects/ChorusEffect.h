#pragma once

#include <juce_dsp/juce_dsp.h>

// Thin wrapper around juce::dsp::Chorus, applied once on the master bus
// (after Distortion) - like every other effects-rack stage, modulation/time-
// based effects react to the whole mix, not individual voices.
class ChorusEffect
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset() noexcept;

    void setEnabled (bool shouldBeEnabled) noexcept;
    void setRate (float hz) noexcept;
    void setDepth (float depth) noexcept;
    void setFeedback (float feedback) noexcept;
    void setMix (float mix) noexcept;

    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    bool enabled = false;
    juce::dsp::Chorus<float> chorus;
};

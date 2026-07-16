#pragma once

#include <juce_dsp/juce_dsp.h>

// Thin wrapper around juce::dsp::Reverb (an algorithmic Freeverb-style
// reverb). The wrapped reverb is always kept fully wet internally
// (wetLevel=1, dryLevel=0) - our own Mix parameter blends against a
// separately-held dry copy, the same pattern Distortion uses, so Mix behaves
// consistently across every effects-rack stage.
class ReverbEffect
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset() noexcept;

    void setEnabled (bool shouldBeEnabled) noexcept;
    void setRoomSize (float size) noexcept;
    void setDamping (float damping) noexcept;
    void setWidth (float width) noexcept;
    void setMix (float mix) noexcept;

    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    bool enabled = false;
    float mix = 0.3f;
    juce::dsp::Reverb::Parameters params;

    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> dryBuffer;
};

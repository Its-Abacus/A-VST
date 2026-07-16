#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

// Custom lo-fi effect: bit-depth quantisation plus sample-and-hold downsampling.
// Unlike the wavetable oscillators or the Distortion stage, this one's whole
// point IS the aliasing/stepping artifacts a naive implementation produces -
// no oversampling or band-limiting here, since a clean "digital glitch"
// character is the actual goal.
class BitcrushEffect
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset() noexcept;

    void setEnabled (bool shouldBeEnabled) noexcept;
    void setBitDepth (float bits) noexcept;       // 1-16
    void setRateReduction (int factor) noexcept;  // 1 (no reduction) - 50
    void setMix (float mix) noexcept;

    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    bool enabled = false;
    float bitDepth = 16.0f;
    int rateReduction = 1;
    float mix = 1.0f;

    int holdCounter = 0;
    std::array<float, 2> heldSample { 0.0f, 0.0f };
};

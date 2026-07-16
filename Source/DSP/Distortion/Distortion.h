#pragma once

#include <juce_dsp/juce_dsp.h>

// Master-bus waveshaper (not per-voice - see Distortion.cpp for why),
// applied once to the fully mixed stereo signal after all voices have been
// summed. Runs at 2x oversampling around the nonlinearity: clipping/folding
// creates new harmonics that can exceed the current sample rate's Nyquist
// frequency, and without oversampling those harmonics fold back down as
// audible aliasing - the same problem Milestone 1's wavetables solved for
// oscillator playback, revisited here for a different source of new
// harmonic content.
enum class DistortionType
{
    off,
    softClip,
    hardClip,
    wavefold,
    count
};

class Distortion
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset() noexcept;

    void setType (DistortionType type) noexcept;
    void setDrive (float newDrive) noexcept;
    void setMix (float newMix) noexcept;

    // In-place, whole-block processing (oversampling is inherently
    // block-based, unlike the per-sample filter/oscillator stages).
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // Report to the host via AudioProcessor::setLatencySamples() so DAWs can
    // time-align this plugin's output against the rest of the session.
    double getLatencySamples() const noexcept;

private:
    float shapeSample (float x) const noexcept;

    DistortionType currentType = DistortionType::off;
    float drive = 1.0f;
    float mix = 1.0f;
    float softClipCompensation = 1.0f;

    // 2 channels (matches every other DSP stage's "always stereo internally"
    // convention - see SynthFilter), 2^1 = 2x oversampling using the cheaper
    // IIR half-band filter (some phase distortion near Nyquist, but far less
    // CPU and latency than the linear-phase FIR option - a reasonable
    // trade-off for a synth voice, not a mastering chain).
    juce::dsp::Oversampling<float> oversampling { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };

    juce::AudioBuffer<float> dryBuffer;
};

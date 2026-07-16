#pragma once

#include <array>
#include <juce_dsp/juce_dsp.h>

// The 6 filter algorithms a voice can choose between. The same cutoff/
// resonance parameters (and mod-matrix destinations) are reinterpreted per
// type rather than adding a new pair of knobs for every filter - see
// SynthFilter::setCutoffFrequency/setResonance for exactly how each type
// maps them.
enum class FilterType
{
    svfLowPass,
    svfHighPass,
    svfBandPass,
    ladder,
    comb,
    formant,
    count
};

// Dispatches to one of several JUCE dsp filter implementations, all sharing
// the same cutoff/resonance control surface:
//  - SVF (low/high/band-pass): juce::dsp::StateVariableTPTFilter, numerically
//    stable under real-time parameter sweeps (see Milestone 1's notes).
//  - Ladder: juce::dsp::LadderFilter, a 24dB/octave Moog-style filter with
//    its own saturating nonlinearity - warmer/rounder than the SVF.
//  - Comb: a simple feedback delay (y[n] = x[n] + g*y[n-D]); resonance is
//    feedback amount, cutoff sets the delay time (and therefore the spacing
//    of the resulting frequency-domain comb teeth) - metallic/resonant.
//  - Formant: three parallel SVF band-passes at fixed ratios of the cutoff
//    frequency, giving a vowel-like/vocal quality; cutoff shifts and
//    resonance narrows the whole formant structure.
//
// One instance handles both stereo channels throughout.
class SynthFilter
{
public:
    SynthFilter();

    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset() noexcept;

    void setType (FilterType type) noexcept;
    void setCutoffFrequency (float hz) noexcept;
    void setResonance (float q) noexcept;

    void processStereoSample (float& left, float& right) noexcept;

private:
    void updateCombDelay() noexcept;
    void updateFormantFrequencies() noexcept;
    float processCombSample (int channel, float input) noexcept;
    float processFormantSample (int channel, float input) noexcept;

    static constexpr int numFormants = 3;
    static constexpr int maxCombDelaySamples = 32768;   // safe up to 192kHz at the 20Hz cutoff floor, with margin

    FilterType currentType = FilterType::svfLowPass;
    double sampleRate = 44100.0;
    float cutoffHz = 1000.0f;
    float resonanceQ = 0.7f;

    juce::dsp::StateVariableTPTFilter<float> svf;
    juce::dsp::LadderFilter<float> ladder;

    juce::dsp::DelayLine<float> combDelayLeft { maxCombDelaySamples };
    juce::dsp::DelayLine<float> combDelayRight { maxCombDelaySamples };
    float combFeedback = 0.0f;

    std::array<juce::dsp::StateVariableTPTFilter<float>, numFormants> formantFilters;
};

#include "SynthFilter.h"

SynthFilter::SynthFilter() = default;

void SynthFilter::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    svf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    svf.prepare (spec);

    ladder.setMode (juce::dsp::LadderFilterMode::LPF24);
    ladder.prepare (spec);

    juce::dsp::ProcessSpec monoSpec { spec.sampleRate, spec.maximumBlockSize, 1 };
    combDelayLeft.prepare (monoSpec);
    combDelayRight.prepare (monoSpec);

    for (auto& f : formantFilters)
    {
        f.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        f.prepare (spec);
    }

    setCutoffFrequency (cutoffHz);
    setResonance (resonanceQ);
}

void SynthFilter::reset() noexcept
{
    svf.reset();
    ladder.reset();
    combDelayLeft.reset();
    combDelayRight.reset();
    for (auto& f : formantFilters)
        f.reset();
}

void SynthFilter::setType (FilterType type) noexcept
{
    currentType = type;

    switch (type)
    {
        case FilterType::svfLowPass:  svf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);  break;
        case FilterType::svfHighPass: svf.setType (juce::dsp::StateVariableTPTFilterType::highpass); break;
        case FilterType::svfBandPass: svf.setType (juce::dsp::StateVariableTPTFilterType::bandpass); break;
        case FilterType::ladder:
        case FilterType::comb:
        case FilterType::formant:
        case FilterType::count:
            break;
    }
}

void SynthFilter::setCutoffFrequency (float hz) noexcept
{
    cutoffHz = hz;
    svf.setCutoffFrequency (hz);
    ladder.setCutoffFrequencyHz (hz);
    updateCombDelay();
    updateFormantFrequencies();
}

void SynthFilter::setResonance (float q) noexcept
{
    resonanceQ = q;
    svf.setResonance (q);
    // LadderFilter's resonance is 0..1 (self-oscillates near 1); our own
    // knob's range is 0.1..20, so rescale rather than adding a second
    // resonance parameter just for this filter type.
    ladder.setResonance (juce::jlimit (0.0f, 1.0f, q / 20.0f));
    combFeedback = juce::jlimit (0.0f, 0.98f, q / 20.0f);
    for (auto& f : formantFilters)
        f.setResonance (q);
}

void SynthFilter::updateCombDelay() noexcept
{
    auto delaySamples = juce::jlimit (1.0f, (float) maxCombDelaySamples - 1.0f, (float) (sampleRate / (double) cutoffHz));
    combDelayLeft.setDelay (delaySamples);
    combDelayRight.setDelay (delaySamples);
}

void SynthFilter::updateFormantFrequencies() noexcept
{
    // Fixed ratios above the cutoff frequency give a vowel-like "ah" formant
    // spread (roughly F1/F2/F3) that shifts as a whole when cutoff changes -
    // sweeping it (by hand or via the mod matrix) gives a "talking" quality.
    static constexpr float ratios[numFormants] = { 0.9f, 1.5f, 3.2f };

    for (int i = 0; i < numFormants; ++i)
        formantFilters[(size_t) i].setCutoffFrequency (juce::jlimit (20.0f, 20000.0f, cutoffHz * ratios[i]));
}

float SynthFilter::processCombSample (int channel, float input) noexcept
{
    auto& delay = (channel == 0) ? combDelayLeft : combDelayRight;
    auto delayedOutput = delay.popSample (0);
    auto output = input + combFeedback * delayedOutput;
    delay.pushSample (0, output);
    return output;
}

float SynthFilter::processFormantSample (int channel, float input) noexcept
{
    float sum = 0.0f;
    for (auto& f : formantFilters)
        sum += f.processSample (channel, input);
    return sum / (float) numFormants;
}

void SynthFilter::processStereoSample (float& left, float& right) noexcept
{
    switch (currentType)
    {
        case FilterType::svfLowPass:
        case FilterType::svfHighPass:
        case FilterType::svfBandPass:
            left  = svf.processSample (0, left);
            right = svf.processSample (1, right);
            break;

        case FilterType::ladder:
        {
            float channelData[2] = { left, right };
            float* channelPtrs[2] = { &channelData[0], &channelData[1] };
            juce::dsp::AudioBlock<float> block (channelPtrs, 2, 1);
            juce::dsp::ProcessContextReplacing<float> context (block);
            ladder.process (context);
            left = channelData[0];
            right = channelData[1];
            break;
        }

        case FilterType::comb:
            left  = processCombSample (0, left);
            right = processCombSample (1, right);
            break;

        case FilterType::formant:
            left  = processFormantSample (0, left);
            right = processFormantSample (1, right);
            break;

        case FilterType::count:
            break;
    }
}

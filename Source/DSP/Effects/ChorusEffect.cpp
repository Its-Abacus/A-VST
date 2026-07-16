#include "ChorusEffect.h"

void ChorusEffect::prepare (const juce::dsp::ProcessSpec& spec)
{
    chorus.prepare (spec);
}

void ChorusEffect::reset() noexcept
{
    chorus.reset();
}

void ChorusEffect::setEnabled (bool shouldBeEnabled) noexcept { enabled = shouldBeEnabled; }
void ChorusEffect::setRate (float hz) noexcept { chorus.setRate (hz); }
void ChorusEffect::setDepth (float depth) noexcept { chorus.setDepth (depth); }
void ChorusEffect::setFeedback (float feedback) noexcept { chorus.setFeedback (feedback); }
void ChorusEffect::setMix (float mix) noexcept { chorus.setMix (mix); }

void ChorusEffect::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! enabled)
        return;

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    chorus.process (context);
}

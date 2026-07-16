#include "ReverbEffect.h"

void ReverbEffect::prepare (const juce::dsp::ProcessSpec& spec)
{
    reverb.prepare (spec);

    params.wetLevel = 1.0f;
    params.dryLevel = 0.0f;
    reverb.setParameters (params);

    dryBuffer.setSize (2, (int) spec.maximumBlockSize, false, false, true);
}

void ReverbEffect::reset() noexcept
{
    reverb.reset();
}

void ReverbEffect::setEnabled (bool shouldBeEnabled) noexcept { enabled = shouldBeEnabled; }

void ReverbEffect::setRoomSize (float size) noexcept
{
    params.roomSize = juce::jlimit (0.0f, 1.0f, size);
    reverb.setParameters (params);
}

void ReverbEffect::setDamping (float damping) noexcept
{
    params.damping = juce::jlimit (0.0f, 1.0f, damping);
    reverb.setParameters (params);
}

void ReverbEffect::setWidth (float width) noexcept
{
    params.width = juce::jlimit (0.0f, 1.0f, width);
    reverb.setParameters (params);
}

void ReverbEffect::setMix (float newMix) noexcept
{
    mix = juce::jlimit (0.0f, 1.0f, newMix);
}

void ReverbEffect::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! enabled)
        return;

    auto numSamples = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    reverb.process (context);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* wet = buffer.getWritePointer (ch);
        auto* dry = dryBuffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
            wet[i] = dry[i] + mix * (wet[i] - dry[i]);
    }
}

#include "BitcrushEffect.h"
#include <cmath>

void BitcrushEffect::prepare (const juce::dsp::ProcessSpec&)
{
    reset();
}

void BitcrushEffect::reset() noexcept
{
    holdCounter = 0;
    heldSample = { 0.0f, 0.0f };
}

void BitcrushEffect::setEnabled (bool shouldBeEnabled) noexcept { enabled = shouldBeEnabled; }
void BitcrushEffect::setBitDepth (float bits) noexcept { bitDepth = juce::jlimit (1.0f, 16.0f, bits); }
void BitcrushEffect::setRateReduction (int factor) noexcept { rateReduction = juce::jmax (1, factor); }
void BitcrushEffect::setMix (float newMix) noexcept { mix = juce::jlimit (0.0f, 1.0f, newMix); }

void BitcrushEffect::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! enabled)
        return;

    auto numSamples = buffer.getNumSamples();
    auto numChannels = juce::jmin (buffer.getNumChannels(), 2);

    auto levels = std::pow (2.0f, bitDepth - 1.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        bool updateHold = (holdCounter == 0);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            auto input = data[i];

            if (updateHold)
                heldSample[(size_t) ch] = std::round (input * levels) / levels;

            data[i] = input + mix * (heldSample[(size_t) ch] - input);
        }

        holdCounter = (holdCounter + 1) % rateReduction;
    }
}

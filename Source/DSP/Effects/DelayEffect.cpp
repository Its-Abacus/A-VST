#include "DelayEffect.h"

namespace
{
    // Beats-per-cycle for each sync division choice, same convention as
    // SynthVoice::lfoFrequencyHz's syncDivisionBeats.
    constexpr float syncDivisionBeats[] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f };
}

void DelayEffect::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    juce::dsp::ProcessSpec monoSpec { spec.sampleRate, spec.maximumBlockSize, 1 };
    delayLeft.prepare (monoSpec);
    delayRight.prepare (monoSpec);
}

void DelayEffect::reset() noexcept
{
    delayLeft.reset();
    delayRight.reset();
}

void DelayEffect::setEnabled (bool shouldBeEnabled) noexcept { enabled = shouldBeEnabled; }
void DelayEffect::setTimeMs (float ms) noexcept { timeMs = ms; }
void DelayEffect::setSync (bool shouldSync) noexcept { sync = shouldSync; }
void DelayEffect::setSyncDivisionIndex (int index) noexcept { syncDivisionIndex = index; }
void DelayEffect::setHostBpm (double bpm) noexcept { hostBpm = bpm; }
void DelayEffect::setFeedback (float newFeedback) noexcept { feedback = juce::jlimit (0.0f, 0.95f, newFeedback); }
void DelayEffect::setPingPong (bool shouldPingPong) noexcept { pingPong = shouldPingPong; }
void DelayEffect::setMix (float newMix) noexcept { mix = juce::jlimit (0.0f, 1.0f, newMix); }

void DelayEffect::updateDelayTime() noexcept
{
    float ms = timeMs;

    if (sync)
    {
        auto index = juce::jlimit (0, (int) (sizeof (syncDivisionBeats) / sizeof (float)) - 1, syncDivisionIndex);
        auto beatsPerCycle = (double) syncDivisionBeats[index];
        auto secondsPerCycle = (beatsPerCycle * 60.0) / juce::jmax (1.0, hostBpm);
        ms = (float) (secondsPerCycle * 1000.0);
    }

    ms = juce::jlimit (1.0f, 2000.0f, ms);
    auto delaySamples = (float) ((double) ms * 0.001 * sampleRate);
    delayLeft.setDelay (delaySamples);
    delayRight.setDelay (delaySamples);
}

void DelayEffect::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (! enabled)
        return;

    updateDelayTime();

    auto numSamples = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    if (numChannels == 1)
    {
        auto* data = buffer.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i)
        {
            auto input = data[i];
            auto delayed = delayLeft.popSample (0);
            delayLeft.pushSample (0, input + feedback * delayed);
            data[i] = input + mix * delayed;
        }
        return;
    }

    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        auto inputLeft = left[i];
        auto inputRight = right[i];

        auto delayedLeft = delayLeft.popSample (0);
        auto delayedRight = delayRight.popSample (0);

        float feedLeft, feedRight;
        if (pingPong)
        {
            // Cross-feed: the echo that comes out of the *other* channel's
            // delay line feeds back into this one, so repeats alternate
            // left/right instead of staying fixed - the classic ping-pong
            // delay effect.
            feedLeft  = inputLeft  + feedback * delayedRight;
            feedRight = inputRight + feedback * delayedLeft;
        }
        else
        {
            feedLeft  = inputLeft  + feedback * delayedLeft;
            feedRight = inputRight + feedback * delayedRight;
        }

        delayLeft.pushSample (0, feedLeft);
        delayRight.pushSample (0, feedRight);

        left[i]  = inputLeft  + mix * delayedLeft;
        right[i] = inputRight + mix * delayedRight;
    }
}

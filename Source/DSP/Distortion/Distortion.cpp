#include "Distortion.h"
#include <cmath>

// Applied once on the master bus (after juce::Synthesiser sums every voice),
// not per-voice like the filter/oscillators: a waveshaper's whole job is to
// react to the combined signal's energy, and processing it once here is
// ~16x cheaper than giving every polyphony voice its own oversampled
// instance for what would sound essentially the same on a single held note
// anyway.
void Distortion::prepare (const juce::dsp::ProcessSpec& spec)
{
    oversampling.initProcessing ((size_t) spec.maximumBlockSize);
    dryBuffer.setSize (2, (int) spec.maximumBlockSize, false, false, true);
    reset();
}

void Distortion::reset() noexcept
{
    oversampling.reset();
}

void Distortion::setType (DistortionType type) noexcept
{
    currentType = type;
}

void Distortion::setDrive (float newDrive) noexcept
{
    drive = juce::jmax (1.0f, newDrive);

    // Soft clip's output level drops as drive increases (tanh saturates
    // toward +-1 regardless of how hard you push it in) - dividing by
    // tanh(drive) keeps perceived loudness roughly constant so the Drive
    // knob controls *character* rather than *volume*.
    auto compensation = std::tanh (drive);
    softClipCompensation = compensation > 1.0e-6f ? compensation : 1.0f;
}

void Distortion::setMix (float newMix) noexcept
{
    mix = juce::jlimit (0.0f, 1.0f, newMix);
}

double Distortion::getLatencySamples() const noexcept
{
    return (double) oversampling.getLatencyInSamples();
}

float Distortion::shapeSample (float x) const noexcept
{
    switch (currentType)
    {
        case DistortionType::off:
            return x;

        case DistortionType::softClip:
            return std::tanh (drive * x) / softClipCompensation;

        case DistortionType::hardClip:
            return juce::jlimit (-1.0f, 1.0f, drive * x);

        // A cheap, stable wavefolder approximation: as drive pushes the
        // signal past sin()'s own period, the waveform "folds" back on
        // itself instead of clipping flat - the wavefolding character
        // classic West Coast synths (and a lot of aggressive modern EDM
        // bass design) are built around.
        case DistortionType::wavefold:
            return std::sin (drive * x * juce::MathConstants<float>::halfPi);

        case DistortionType::count:
            break;
    }

    return x;
}

void Distortion::process (juce::AudioBuffer<float>& buffer) noexcept
{
    // Deliberately NOT an early-return when off: shapeSample() is already an
    // identity function in that case, and always running the oversampling
    // pass keeps this stage's reported latency constant regardless of type.
    // Changing PluginProcessor's reported latency on the fly (e.g. only
    // while a non-Off type is selected) would force the host to shift its
    // delay compensation mid-playback, an audible glitch - constant latency
    // avoids that at the cost of a cheap up/down-sample pass when idle.
    auto numSamples = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    juce::dsp::AudioBlock<float> block (buffer);
    auto upBlock = oversampling.processSamplesUp (block);

    for (size_t ch = 0; ch < upBlock.getNumChannels(); ++ch)
    {
        auto* data = upBlock.getChannelPointer (ch);
        for (size_t i = 0; i < upBlock.getNumSamples(); ++i)
            data[i] = shapeSample (data[i]);
    }

    oversampling.processSamplesDown (block);

    if (mix < 1.0f)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* wet = buffer.getWritePointer (ch);
            auto* dry = dryBuffer.getReadPointer (ch);
            for (int i = 0; i < numSamples; ++i)
                wet[i] = dry[i] + mix * (wet[i] - dry[i]);
        }
    }
}

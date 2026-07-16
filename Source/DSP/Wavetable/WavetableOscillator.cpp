#include "WavetableOscillator.h"

WavetableOscillator::WavetableOscillator (std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSetToUse)
    : tableSet (std::move (tableSetToUse))
{
    jassert (tableSet != nullptr);
}

void WavetableOscillator::setFrequency (float frequencyHz, double sampleRate) noexcept
{
    auto tableSizeOverSampleRate = (float) ((double) WavetableGenerator::tableSize / sampleRate);
    tableDelta = frequencyHz * tableSizeOverSampleRate;
    mipIndex = WavetableGenerator::chooseMipIndex ((double) frequencyHz, sampleRate);
}

void WavetableOscillator::setMorphPosition (int waveIndex, float morphAmount01) noexcept
{
    frameIndexA = juce::jlimit (0, WavetableGenerator::numFrames - 1, waveIndex);
    frameIndexB = juce::jmin (frameIndexA + 1, WavetableGenerator::numFrames - 1);
    frameFrac = juce::jlimit (0.0f, 1.0f, morphAmount01);
}

void WavetableOscillator::reset() noexcept
{
    currentIndex = 0.0f;
}

float WavetableOscillator::readTable (const juce::AudioSampleBuffer& table) const noexcept
{
    auto index0 = (int) currentIndex;
    auto index1 = index0 + 1;
    auto frac = currentIndex - (float) index0;

    auto* samples = table.getReadPointer (0);
    return samples[index0] + frac * (samples[index1] - samples[index0]);
}

float WavetableOscillator::getNextSample() noexcept
{
    const auto& tables = tableSet->tables;
    auto sampleA = readTable (tables[(size_t) frameIndexA][(size_t) mipIndex]);
    auto sampleB = readTable (tables[(size_t) frameIndexB][(size_t) mipIndex]);
    auto value = sampleA + frameFrac * (sampleB - sampleA);

    currentIndex += tableDelta;
    if (currentIndex >= (float) WavetableGenerator::tableSize)
        currentIndex -= (float) WavetableGenerator::tableSize;

    return value;
}

#pragma once

#include <memory>
#include "WavetableGenerator.h"

// A phase-accumulator, table-lookup oscillator over a mipmapped, multi-frame
// wavetable set. The table set itself is owned elsewhere and shared
// read-only across every voice - it is generated once and never copied or
// mutated per voice.
//
// Two independent lookups happen per sample: which two adjacent FRAMES to
// crossfade between (the "morph" position, e.g. sine -> saw -> growl), and
// which MIP level to read from within those frames (chosen from the note's
// frequency so playback stays alias-free - see WavetableGenerator.h).
class WavetableOscillator
{
public:
    explicit WavetableOscillator (std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSetToUse);

    void setFrequency (float frequencyHz, double sampleRate) noexcept;

    // waveIndex explicitly selects the base frame (e.g. Saw); morphAmount01
    // then crossfades from that frame toward the *next* one in the sequence
    // (0 = pure waveIndex, 1 = pure waveIndex+1) - so picking the wave and
    // dialling in how much it blends toward its neighbour are two separate
    // controls, rather than one knob doing both.
    void setMorphPosition (int waveIndex, float morphAmount01) noexcept;

    void reset() noexcept;

    // Linear interpolation both within a table (reduces quantisation noise
    // from the finite table length) and between the two morph frames
    // (a simple, cheap time-domain crossfade - full spectral morphing is a
    // later refinement).
    float getNextSample() noexcept;

private:
    float readTable (const juce::AudioSampleBuffer& table) const noexcept;

    std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSet;

    float currentIndex = 0.0f;
    float tableDelta = 0.0f;

    int mipIndex = 0;
    int frameIndexA = 0;
    int frameIndexB = 0;
    float frameFrac = 0.0f;
};

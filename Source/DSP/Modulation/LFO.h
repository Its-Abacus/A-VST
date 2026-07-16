#pragma once

#include <juce_core/juce_core.h>
#include "CustomLfoShape.h"

// A modulation-rate (not audio-rate) LFO: phase is advanced once per block
// by exactly that block's worth of time, matching the mod matrix's
// control-rate design (see ModulationMatrix.h) - no need for per-sample
// resolution on a signal that's only ever read once per block anyway.
enum class LfoShape
{
    sine,
    triangle,
    square,
    saw,
    randomSampleHold,
    custom,
    count
};

class LFO
{
public:
    LFO() noexcept;

    void reset() noexcept;
    void setShape (LfoShape newShape) noexcept;

    // Non-owning: must outlive the LFO. Supplies the samples read back when
    // shape == custom (see CustomLfoShape - one shared, user-drawable table
    // per LFO slot, owned by the processor).
    void setCustomShapeSource (const CustomLfoShape* source) noexcept { customShapeSource = source; }

    // Advances the phase by (numSamples / sampleRate) seconds at the given
    // frequency, then returns the new current value (bipolar, -1..1).
    float advanceAndGetValue (int numSamples, double sampleRate, double frequencyHz) noexcept;

private:
    double phase = 0.0;
    LfoShape shape = LfoShape::sine;
    float currentRandomValue = 0.0f;
    juce::Random rng;
    const CustomLfoShape* customShapeSource = nullptr;
};

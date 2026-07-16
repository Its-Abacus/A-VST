#include "LFO.h"
#include <cmath>

LFO::LFO() noexcept
    : rng (1234567)   // fixed seed: deterministic (and thus testable) Random S&H sequence,
                       // indistinguishable by ear from a "true" random source
{
}

void LFO::reset() noexcept
{
    phase = 0.0;
    currentRandomValue = 0.0f;
}

void LFO::setShape (LfoShape newShape) noexcept
{
    shape = newShape;
}

float LFO::advanceAndGetValue (int numSamples, double sampleRate, double frequencyHz) noexcept
{
    auto increment = frequencyHz * (double) numSamples / sampleRate;
    auto newPhase = phase + increment;

    if (shape == LfoShape::randomSampleHold)
        if (increment >= 1.0 || std::floor (newPhase) > std::floor (phase))
            currentRandomValue = rng.nextFloat() * 2.0f - 1.0f;

    phase = newPhase - std::floor (newPhase);

    switch (shape)
    {
        case LfoShape::sine:
            return std::sin (juce::MathConstants<float>::twoPi * (float) phase);

        case LfoShape::triangle:
        {
            auto t = 2.0f * (float) (phase - std::floor (phase + 0.5));
            return 2.0f * std::abs (t) - 1.0f;
        }

        case LfoShape::square:
            return phase < 0.5 ? 1.0f : -1.0f;

        case LfoShape::saw:
            return 2.0f * (float) phase - 1.0f;

        case LfoShape::randomSampleHold:
            return currentRandomValue;

        case LfoShape::custom:
            return customShapeSource != nullptr ? customShapeSource->getInterpolated ((float) phase)
                                                 : std::sin (juce::MathConstants<float>::twoPi * (float) phase);

        case LfoShape::count:
            break;
    }

    return 0.0f;
}

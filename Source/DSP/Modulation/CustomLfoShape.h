#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>

// A user-drawn LFO shape: a fixed number of points spanning one cycle
// (bipolar, -1..1), read back with linear interpolation. One instance is
// owned by ClaudeVSTAudioProcessor per LFO slot and shared by every voice's
// LFO for that slot (drawing is a global edit, not per-voice/per-note).
//
// Points are individually atomic rather than guarded by a lock: the UI
// thread writes points one at a time while the user drags, and the audio
// thread reads them once per block through LFO::advanceAndGetValue - a torn
// read of a single float mid-drag is inaudible (worst case one control-rate
// sample is briefly off by a fraction), so relaxed atomics are enough and
// avoid ever blocking the audio thread on the UI thread.
class CustomLfoShape
{
public:
    static constexpr int numPoints = 64;

    CustomLfoShape() noexcept { reset(); }

    // Resets to a plain sine so picking "Custom" without having drawn
    // anything yet still produces a sensible, audible shape rather than
    // silence.
    void reset() noexcept
    {
        for (int i = 0; i < numPoints; ++i)
            points[(size_t) i].store (std::sin (juce::MathConstants<float>::twoPi * (float) i / (float) numPoints),
                                       std::memory_order_relaxed);
    }

    void setPoint (int index, float value) noexcept
    {
        if (index < 0 || index >= numPoints)
            return;
        points[(size_t) index].store (juce::jlimit (-1.0f, 1.0f, value), std::memory_order_relaxed);
    }

    float getPoint (int index) const noexcept
    {
        return points[(size_t) juce::jlimit (0, numPoints - 1, index)].load (std::memory_order_relaxed);
    }

    // Linearly interpolated read at an arbitrary phase, wrapping at 1.0.
    float getInterpolated (float phase01) const noexcept
    {
        auto wrapped = phase01 - std::floor (phase01);
        auto scaled = wrapped * (float) numPoints;
        auto index0 = (int) scaled % numPoints;
        auto index1 = (index0 + 1) % numPoints;
        auto frac = scaled - std::floor (scaled);
        return getPoint (index0) + frac * (getPoint (index1) - getPoint (index0));
    }

    juce::String toCsv() const
    {
        juce::StringArray tokens;
        for (int i = 0; i < numPoints; ++i)
            tokens.add (juce::String (getPoint (i), 5));
        return tokens.joinIntoString (",");
    }

    // Leaves the shape untouched if the string doesn't look like a valid
    // export of this table (wrong count) - covers loading a project/preset
    // saved before this feature existed, or a hand-edited file.
    void fromCsv (const juce::String& csv) noexcept
    {
        if (csv.isEmpty())
            return;

        auto tokens = juce::StringArray::fromTokens (csv, ",", "");
        if (tokens.size() != numPoints)
            return;

        for (int i = 0; i < numPoints; ++i)
            setPoint (i, tokens[i].getFloatValue());
    }

private:
    std::array<std::atomic<float>, numPoints> points;
};

#include "FilterResponseDisplay.h"
#include "ClaudeVSTLookAndFeel.h"
#include "../DSP/Filter/SynthFilter.h"
#include <cmath>

namespace
{
    float lowpassMagnitude (float f, float fc, float q)
    {
        auto ratio = f / fc;
        auto denom = std::sqrt (juce::square (1.0f - ratio * ratio) + juce::square (ratio / q));
        return denom > 1.0e-6f ? 1.0f / denom : 0.0f;
    }

    float highpassMagnitude (float f, float fc, float q)
    {
        auto ratio = f / fc;
        auto denom = std::sqrt (juce::square (1.0f - ratio * ratio) + juce::square (ratio / q));
        return denom > 1.0e-6f ? (ratio * ratio) / denom : 0.0f;
    }

    float bandpassMagnitude (float f, float fc, float q)
    {
        auto ratio = f / fc;
        auto denom = std::sqrt (juce::square (1.0f - ratio * ratio) + juce::square (ratio / q));
        return denom > 1.0e-6f ? (ratio / q) / denom : 0.0f;
    }

    // Closed-form magnitude of a feedback comb filter y[n] = x[n] + g*y[n-D]
    // (same structure as SynthFilter's actual comb implementation): periodic
    // peaks at multiples of fc = 1/D.
    float combMagnitude (float f, float fc, float feedbackGain)
    {
        auto g = juce::jlimit (0.0f, 0.98f, feedbackGain);
        auto denom = std::sqrt (1.0f - 2.0f * g * std::cos (juce::MathConstants<float>::twoPi * f / fc) + g * g);
        return denom > 1.0e-6f ? (1.0f - g) / denom : 0.0f;
    }

    float responseAt (FilterType type, float f, float cutoff, float resonanceQ)
    {
        auto q = juce::jmax (0.3f, resonanceQ * 0.5f);

        switch (type)
        {
            case FilterType::svfLowPass:  return lowpassMagnitude (f, cutoff, q);
            case FilterType::svfHighPass: return highpassMagnitude (f, cutoff, q);
            case FilterType::svfBandPass: return bandpassMagnitude (f, cutoff, q);

            case FilterType::ladder:
            {
                auto lp = lowpassMagnitude (f, cutoff, q);
                return lp * lp;   // approximates the steeper 24dB/oct rolloff
            }

            case FilterType::comb:
                return combMagnitude (f, cutoff, resonanceQ / 20.0f);

            case FilterType::formant:
            {
                static constexpr float ratios[] = { 0.9f, 1.5f, 3.2f };
                float maxMag = 0.0f;
                for (auto r : ratios)
                    maxMag = juce::jmax (maxMag, bandpassMagnitude (f, cutoff * r, q));
                return maxMag;
            }

            case FilterType::count:
                break;
        }

        return 1.0f;
    }
}

FilterResponseDisplay::FilterResponseDisplay (juce::AudioProcessorValueTreeState& stateToUse,
                                               juce::String filterTypeParamId, juce::String cutoffParamId,
                                               juce::String resonanceParamId)
    : state (stateToUse), typeId (std::move (filterTypeParamId)),
      cutoffId (std::move (cutoffParamId)), resonanceId (std::move (resonanceParamId))
{
    startTimerHz (12);
}

FilterResponseDisplay::~FilterResponseDisplay() = default;

void FilterResponseDisplay::timerCallback()
{
    auto* typeParam = state.getRawParameterValue (typeId);
    auto* cutoffParam = state.getRawParameterValue (cutoffId);
    auto* resonanceParam = state.getRawParameterValue (resonanceId);
    if (typeParam == nullptr || cutoffParam == nullptr || resonanceParam == nullptr)
        return;

    auto type = (int) std::lround (typeParam->load());
    auto cutoff = cutoffParam->load();
    auto resonance = resonanceParam->load();

    if (type != lastType || ! juce::exactlyEqual (cutoff, lastCutoff) || ! juce::exactlyEqual (resonance, lastResonance))
    {
        lastType = type; lastCutoff = cutoff; lastResonance = resonance;
        repaint();
    }
}

void FilterResponseDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (ClaudeVSTLookAndFeel::panelColour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (ClaudeVSTLookAndFeel::accentColourDim);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    auto* typeParam = state.getRawParameterValue (typeId);
    auto* cutoffParam = state.getRawParameterValue (cutoffId);
    auto* resonanceParam = state.getRawParameterValue (resonanceId);
    if (typeParam == nullptr || cutoffParam == nullptr || resonanceParam == nullptr)
        return;

    auto type = (FilterType) juce::jlimit (0, (int) FilterType::count - 1, (int) std::lround (typeParam->load()));
    auto cutoff = juce::jmax (20.0f, cutoffParam->load());
    auto resonance = resonanceParam->load();

    auto drawArea = bounds.reduced (6.0f);
    if (drawArea.getWidth() < 2.0f)
        return;

    constexpr float minFreq = 20.0f, maxFreq = 20000.0f, maxDisplayMagnitude = 2.5f;

    juce::Path path;
    auto numPixels = (int) drawArea.getWidth();

    for (int x = 0; x < numPixels; ++x)
    {
        auto t = (float) x / (float) numPixels;
        auto freq = minFreq * std::pow (maxFreq / minFreq, t);   // log-frequency x-axis
        auto magnitude = juce::jlimit (0.0f, maxDisplayMagnitude, responseAt (type, freq, cutoff, resonance));
        auto normalized = magnitude / maxDisplayMagnitude;

        auto px = drawArea.getX() + (float) x;
        auto py = drawArea.getBottom() - normalized * drawArea.getHeight();

        if (x == 0)
            path.startNewSubPath (px, py);
        else
            path.lineTo (px, py);
    }

    auto fillPath = path;
    fillPath.lineTo (drawArea.getRight(), drawArea.getBottom());
    fillPath.lineTo (drawArea.getX(), drawArea.getBottom());
    fillPath.closeSubPath();
    g.setColour (ClaudeVSTLookAndFeel::accentColour.withAlpha (0.2f));
    g.fillPath (fillPath);

    g.setColour (ClaudeVSTLookAndFeel::accentColour);
    g.strokePath (path, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

#include "EnvelopeDisplay.h"
#include "ClaudeVSTLookAndFeel.h"
#include <cmath>

EnvelopeDisplay::EnvelopeDisplay (juce::AudioProcessorValueTreeState& stateToUse,
                                   juce::String attackParamId, juce::String decayParamId,
                                   juce::String sustainParamId, juce::String releaseParamId)
    : state (stateToUse),
      attackId (std::move (attackParamId)), decayId (std::move (decayParamId)),
      sustainId (std::move (sustainParamId)), releaseId (std::move (releaseParamId))
{
    startTimerHz (15);
}

EnvelopeDisplay::~EnvelopeDisplay() = default;

void EnvelopeDisplay::timerCallback()
{
    auto getParam = [this] (const juce::String& id)
    {
        auto* p = state.getRawParameterValue (id);
        return p != nullptr ? p->load() : 0.0f;
    };

    auto a = getParam (attackId), d = getParam (decayId), s = getParam (sustainId), r = getParam (releaseId);

    if (! juce::exactlyEqual (a, lastAttack) || ! juce::exactlyEqual (d, lastDecay)
        || ! juce::exactlyEqual (s, lastSustain) || ! juce::exactlyEqual (r, lastRelease))
    {
        lastAttack = a; lastDecay = d; lastSustain = s; lastRelease = r;
        repaint();
    }
}

void EnvelopeDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (ClaudeVSTLookAndFeel::panelColour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (ClaudeVSTLookAndFeel::accentColourDim);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    auto getParam = [this] (const juce::String& id)
    {
        auto* p = state.getRawParameterValue (id);
        return p != nullptr ? p->load() : 0.0f;
    };

    auto attack = getParam (attackId);
    auto decay = getParam (decayId);
    auto sustain = juce::jlimit (0.0f, 1.0f, getParam (sustainId));
    auto release = getParam (releaseId);

    auto drawArea = bounds.reduced (6.0f);
    if (drawArea.getWidth() < 10.0f)
        return;

    auto segWeight = [] (float seconds) { return std::log (1.0f + seconds * 10.0f); };
    auto wA = segWeight (attack);
    auto wD = segWeight (decay);
    auto wS = 0.6f;   // fixed visual width for the sustain plateau (it has no time of its own)
    auto wR = segWeight (release);
    auto total = juce::jmax (0.001f, wA + wD + wS + wR);

    auto x0 = drawArea.getX();
    auto xA = x0 + drawArea.getWidth() * (wA / total);
    auto xD = xA + drawArea.getWidth() * (wD / total);
    auto xS = xD + drawArea.getWidth() * (wS / total);
    auto xR = xS + drawArea.getWidth() * (wR / total);

    auto yTop = drawArea.getY();
    auto yBottom = drawArea.getBottom();
    auto ySustain = yBottom - sustain * drawArea.getHeight();

    juce::Path path;
    path.startNewSubPath (x0, yBottom);
    path.lineTo (xA, yTop);
    path.lineTo (xD, ySustain);
    path.lineTo (xS, ySustain);
    path.lineTo (xR, yBottom);

    auto fillPath = path;
    fillPath.closeSubPath();
    g.setColour (ClaudeVSTLookAndFeel::accentColour.withAlpha (0.22f));
    g.fillPath (fillPath);

    g.setColour (ClaudeVSTLookAndFeel::accentColour);
    g.strokePath (path, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

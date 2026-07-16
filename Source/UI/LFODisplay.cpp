#include "LFODisplay.h"
#include "ClaudeVSTLookAndFeel.h"
#include <cmath>

namespace
{
    constexpr int numCyclesShown = 2;
    constexpr int stepsPerCycle = 4;   // for the Random S&H preview

    float shapeValue (LfoShape shape, float phase01, const CustomLfoShape& customShape)
    {
        switch (shape)
        {
            case LfoShape::sine:
                return std::sin (juce::MathConstants<float>::twoPi * phase01);

            case LfoShape::triangle:
            {
                auto t = 2.0f * (phase01 - std::floor (phase01 + 0.5f));
                return 2.0f * std::abs (t) - 1.0f;
            }

            case LfoShape::square:
                return phase01 < 0.5f ? 1.0f : -1.0f;

            case LfoShape::saw:
                return 2.0f * phase01 - 1.0f;

            case LfoShape::randomSampleHold:
            {
                auto stepIndex = (int) std::floor (phase01 * (float) stepsPerCycle);
                auto x = std::sin ((float) stepIndex * 12.9898f) * 43758.5453f;
                auto frac = x - std::floor (x);
                return 2.0f * frac - 1.0f;
            }

            case LfoShape::custom:
                return customShape.getInterpolated (phase01);

            case LfoShape::count:
                break;
        }
        return 0.0f;
    }
}

LFODisplay::LFODisplay (juce::AudioProcessorValueTreeState& stateToUse, juce::String shapeParamId, CustomLfoShape& customShapeToUse)
    : state (stateToUse), shapeId (std::move (shapeParamId)), customShape (customShapeToUse)
{
    startTimerHz (10);
}

LFODisplay::~LFODisplay() = default;

bool LFODisplay::isCustomShapeActive() const
{
    auto* param = state.getRawParameterValue (shapeId);
    if (param == nullptr)
        return false;
    auto shape = (LfoShape) juce::jlimit (0, (int) LfoShape::count - 1, (int) std::lround (param->load()));
    return shape == LfoShape::custom;
}

void LFODisplay::timerCallback()
{
    auto* param = state.getRawParameterValue (shapeId);
    if (param == nullptr)
        return;

    auto shapeIndex = (int) std::lround (param->load());
    if (shapeIndex != lastShapeIndex)
    {
        lastShapeIndex = shapeIndex;
        repaint();
    }

    setMouseCursor (isCustomShapeActive() ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
}

void LFODisplay::drawSegment (juce::Point<float> from, juce::Point<float> to)
{
    auto drawArea = getLocalBounds().toFloat().reduced (6.0f);
    if (drawArea.getWidth() < 2.0f || drawArea.getHeight() < 2.0f)
        return;

    auto xToIndex = [&drawArea] (float x)
    {
        auto t = juce::jlimit (0.0f, 1.0f, (x - drawArea.getX()) / drawArea.getWidth());
        return (int) std::round (t * (float) (CustomLfoShape::numPoints - 1));
    };
    auto yToValue = [&drawArea] (float y)
    {
        auto t = juce::jlimit (0.0f, 1.0f, (drawArea.getBottom() - y) / drawArea.getHeight());
        return t * 2.0f - 1.0f;
    };

    auto startIndex = xToIndex (from.x);
    auto endIndex = xToIndex (to.x);
    auto lowIndex = juce::jmin (startIndex, endIndex);
    auto highIndex = juce::jmax (startIndex, endIndex);

    for (int i = lowIndex; i <= highIndex; ++i)
    {
        auto t = highIndex != lowIndex ? (float) (i - startIndex) / (float) (endIndex - startIndex) : 0.0f;
        auto y = from.y + t * (to.y - from.y);
        customShape.setPoint (i, yToValue (y));
    }
}

void LFODisplay::mouseDown (const juce::MouseEvent& event)
{
    if (! isCustomShapeActive())
        return;

    lastDragPosition = event.position;
    drawSegment (event.position, event.position);
    repaint();
}

void LFODisplay::mouseDrag (const juce::MouseEvent& event)
{
    if (! isCustomShapeActive())
        return;

    drawSegment (lastDragPosition, event.position);
    lastDragPosition = event.position;
    repaint();
}

void LFODisplay::mouseDoubleClick (const juce::MouseEvent&)
{
    if (! isCustomShapeActive())
        return;

    customShape.reset();
    repaint();
}

void LFODisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (ClaudeVSTLookAndFeel::panelColour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (ClaudeVSTLookAndFeel::accentColourDim);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    auto* param = state.getRawParameterValue (shapeId);
    auto shapeIndex = param != nullptr ? (int) std::lround (param->load()) : 0;
    auto shape = (LfoShape) juce::jlimit (0, (int) LfoShape::count - 1, shapeIndex);
    auto isCustom = shape == LfoShape::custom;

    auto drawArea = bounds.reduced (6.0f);
    if (drawArea.getWidth() < 2.0f)
        return;

    // Editing wants exactly the one cycle that's actually stored, drawn wide
    // for precision; every other shape still shows 2 cycles for context on
    // how it repeats.
    auto numCycles = isCustom ? 1 : numCyclesShown;

    juce::Path path;
    auto numPixels = (int) drawArea.getWidth();

    for (int x = 0; x < numPixels; ++x)
    {
        auto phaseTotal = ((float) x / (float) numPixels) * (float) numCycles;
        auto phase = phaseTotal - std::floor (phaseTotal);
        auto value = shapeValue (shape, phase, customShape);

        auto px = drawArea.getX() + (float) x;
        auto py = drawArea.getCentreY() - value * drawArea.getHeight() * 0.45f;

        if (x == 0)
            path.startNewSubPath (px, py);
        else
            path.lineTo (px, py);
    }

    g.setColour (ClaudeVSTLookAndFeel::textColourDim.withAlpha (0.3f));
    g.drawHorizontalLine ((int) drawArea.getCentreY(), drawArea.getX(), drawArea.getRight());

    g.setColour (ClaudeVSTLookAndFeel::accentColour);
    g.strokePath (path, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (isCustom)
    {
        g.setColour (ClaudeVSTLookAndFeel::textColourDim);
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText ("drag to draw, double-click to reset", drawArea.removeFromBottom (13.0f),
                    juce::Justification::centredRight);
    }
}

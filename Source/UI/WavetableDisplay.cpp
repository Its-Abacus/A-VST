#include "WavetableDisplay.h"
#include "ClaudeVSTLookAndFeel.h"

WavetableDisplay::WavetableDisplay (juce::AudioProcessorValueTreeState& stateToUse,
                                     std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSetToUse,
                                     juce::String waveSelectParamIdToUse, juce::String morphParamIdToUse)
    : state (stateToUse), tableSet (std::move (tableSetToUse)),
      waveSelectParamId (std::move (waveSelectParamIdToUse)), morphParamId (std::move (morphParamIdToUse))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (24);
}

WavetableDisplay::~WavetableDisplay() = default;

void WavetableDisplay::mouseDown (const juce::MouseEvent&)
{
    showWaveMenu();
}

void WavetableDisplay::showWaveMenu()
{
    auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (waveSelectParamId));
    if (choiceParam == nullptr)
        return;

    juce::PopupMenu menu;
    auto currentIndex = choiceParam->getIndex();
    for (int i = 0; i < choiceParam->choices.size(); ++i)
        menu.addItem (i + 1, choiceParam->choices[i], true, i == currentIndex);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
        [choiceParam] (int result)
        {
            if (result > 0)
                choiceParam->setValueNotifyingHost (choiceParam->convertTo0to1 ((float) (result - 1)));
        });
}

void WavetableDisplay::timerCallback()
{
    auto* waveParam = state.getRawParameterValue (waveSelectParamId);
    auto* morphParam = state.getRawParameterValue (morphParamId);
    if (waveParam == nullptr || morphParam == nullptr)
        return;

    auto wave = (int) std::lround (waveParam->load());
    auto morph = morphParam->load();

    if (wave != lastDrawnWave || ! juce::exactlyEqual (morph, lastDrawnMorph))
    {
        lastDrawnWave = wave;
        lastDrawnMorph = morph;
        repaint();
    }
}

void WavetableDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (ClaudeVSTLookAndFeel::panelColour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (ClaudeVSTLookAndFeel::accentColourDim);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    if (tableSet == nullptr || tableSet->tables.empty())
        return;

    auto* waveParam = state.getRawParameterValue (waveSelectParamId);
    auto* morphParam = state.getRawParameterValue (morphParamId);

    auto numFrames = (int) tableSet->tables.size();
    auto waveIndex = waveParam != nullptr ? juce::jlimit (0, numFrames - 1, (int) std::lround (waveParam->load())) : 0;
    auto morph = morphParam != nullptr ? juce::jlimit (0.0f, 1.0f, morphParam->load()) : 0.0f;

    auto frameIndexA = waveIndex;
    auto frameIndexB = juce::jmin (waveIndex + 1, numFrames - 1);

    // A mid-detail mip: enough harmonics to show character (Growl's bump,
    // Chaos's irregularity) without the visual noise of the full 1024-
    // harmonic table, which is finer detail than a few hundred pixels could
    // usefully show anyway.
    constexpr size_t displayMip = 2;
    auto& tableA = tableSet->tables[(size_t) frameIndexA][displayMip];
    auto& tableB = tableSet->tables[(size_t) frameIndexB][displayMip];
    auto tableSize = WavetableGenerator::tableSize;

    auto drawArea = bounds.reduced (6.0f);
    if (drawArea.getWidth() < 2.0f || drawArea.getHeight() < 2.0f)
        return;

    juce::Path path;
    auto numPixels = (int) drawArea.getWidth();

    for (int x = 0; x < numPixels; ++x)
    {
        auto tablePos = ((float) x / (float) numPixels) * (float) tableSize;
        auto index0 = (int) tablePos;
        auto pixelFrac = tablePos - (float) index0;
        auto index1 = juce::jmin (index0 + 1, tableSize);

        auto sampleA = tableA.getSample (0, index0) + pixelFrac * (tableA.getSample (0, index1) - tableA.getSample (0, index0));
        auto sampleB = tableB.getSample (0, index0) + pixelFrac * (tableB.getSample (0, index1) - tableB.getSample (0, index0));
        auto value = sampleA + morph * (sampleB - sampleA);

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

    if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (waveSelectParamId)))
    {
        auto waveName = waveIndex < choiceParam->choices.size() ? choiceParam->choices[waveIndex] : juce::String();
        g.setColour (ClaudeVSTLookAndFeel::textColourDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (waveName + " (click to change)", drawArea.removeFromBottom (14.0f),
                    juce::Justification::centredRight);
    }
}

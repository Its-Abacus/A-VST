#include "SectionPanel.h"
#include "ClaudeVSTLookAndFeel.h"

SectionPanel::SectionPanel (juce::AudioProcessorValueTreeState& stateToUse, juce::String titleToUse)
    : state (stateToUse), title (std::move (titleToUse))
{
    newRow();
}

void SectionPanel::newRow()
{
    rows.emplace_back();
}

void SectionPanel::addSlider (const juce::String& labelText, const juce::String& paramId)
{
    ControlRowHelpers::addSlider (*this, rows.back(), state, labelText, paramId);
}

void SectionPanel::addCombo (const juce::String& labelText, const juce::String& paramId)
{
    ControlRowHelpers::addCombo (*this, rows.back(), state, labelText, paramId);
}

void SectionPanel::addToggle (const juce::String& labelText, const juce::String& paramId)
{
    ControlRowHelpers::addToggle (*this, rows.back(), state, labelText, paramId);
}

void SectionPanel::setDisplay (std::unique_ptr<juce::Component> displayToUse, int heightToUse)
{
    display = std::move (displayToUse);
    displayHeight = heightToUse;
    addAndMakeVisible (*display);
}

int SectionPanel::getPreferredHeight() const
{
    auto height = titleHeight + padding;
    if (display != nullptr)
        height += displayHeight + padding;
    height += (int) rows.size() * rowHeight;
    return height;
}

std::vector<ControlRowHelpers::Row*> SectionPanel::getAllRowPointers()
{
    std::vector<ControlRowHelpers::Row*> result;
    for (auto& row : rows)
        result.push_back (&row);
    return result;
}

void SectionPanel::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (ClaudeVSTLookAndFeel::panelColour);
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (ClaudeVSTLookAndFeel::panelColourLight);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    g.setColour (ClaudeVSTLookAndFeel::accentColour);
    g.setFont (juce::Font (juce::FontOptions (13.0f)).boldened());
    g.drawText (title, bounds.reduced (10.0f, 2.0f).removeFromTop ((float) titleHeight),
                juce::Justification::centredLeft);
}

void SectionPanel::resized()
{
    auto area = getLocalBounds().reduced (padding);
    area.removeFromTop (titleHeight);

    if (display != nullptr)
    {
        display->setBounds (area.removeFromTop (displayHeight));
        area.removeFromTop (padding);
    }

    for (auto& row : rows)
        ControlRowHelpers::layoutRow (row, area.removeFromTop (rowHeight));
}

#pragma once

#include "ControlRowHelpers.h"

// A titled, bordered panel containing rows of controls (built via
// addSlider/addCombo/addToggle, appended into the current row - call
// newRow() to start a fresh one) and an optional display component (e.g.
// WavetableDisplay/EnvelopeDisplay/LFODisplay/FilterResponseDisplay) shown
// above the rows. Every section of the main content area and the effects
// sidebar is one of these, so the panel visuals (background, border, title)
// and row layout only need implementing once.
class SectionPanel : public juce::Component
{
public:
    SectionPanel (juce::AudioProcessorValueTreeState& stateToUse, juce::String title);

    void addSlider (const juce::String& labelText, const juce::String& paramId);
    void addCombo (const juce::String& labelText, const juce::String& paramId);
    void addToggle (const juce::String& labelText, const juce::String& paramId);
    void newRow();

    // Panel takes ownership and displays it above the control rows.
    void setDisplay (std::unique_ptr<juce::Component> displayToUse, int heightToUse);

    void paint (juce::Graphics&) override;
    void resized() override;

    int getPreferredHeight() const;
    std::vector<ControlRowHelpers::Row*> getAllRowPointers();

private:
    juce::AudioProcessorValueTreeState& state;
    juce::String title;

    std::unique_ptr<juce::Component> display;
    int displayHeight = 0;

    std::vector<ControlRowHelpers::Row> rows;

    static constexpr int titleHeight = 20;
    static constexpr int rowHeight = 76;
    static constexpr int padding = 8;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SectionPanel)
};

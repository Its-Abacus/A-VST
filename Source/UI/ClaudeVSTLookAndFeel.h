#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

// A dark, custom-drawn theme replacing JUCE's default OS-native widget
// rendering: arc-style rotary knobs (a filled value arc + a pointer, not the
// stock metal-look dial), LED-style toggle buttons, and flat combo boxes -
// aiming for the same visual language as Serum/Vital-style wavetable synths
// rather than a generic plugin UI.
class ClaudeVSTLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ClaudeVSTLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                            juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                            bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                        int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    static const juce::Colour backgroundColour;
    static const juce::Colour panelColour;
    static const juce::Colour panelColourLight;
    static const juce::Colour accentColour;
    static const juce::Colour accentColourDim;
    static const juce::Colour modRingColour;
    static const juce::Colour textColour;
    static const juce::Colour textColourDim;
};

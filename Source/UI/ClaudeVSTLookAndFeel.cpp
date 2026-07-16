#include "ClaudeVSTLookAndFeel.h"
#include "ControlRowHelpers.h"

const juce::Colour ClaudeVSTLookAndFeel::backgroundColour  { 0xff17171c };
const juce::Colour ClaudeVSTLookAndFeel::panelColour       { 0xff222229 };
const juce::Colour ClaudeVSTLookAndFeel::panelColourLight  { 0xff2f2f38 };
const juce::Colour ClaudeVSTLookAndFeel::accentColour      { 0xffb659ff };
const juce::Colour ClaudeVSTLookAndFeel::accentColourDim   { 0xff6a5080 };
const juce::Colour ClaudeVSTLookAndFeel::modRingColour     { 0xff4cd9ff };
const juce::Colour ClaudeVSTLookAndFeel::textColour        { 0xffe8e8f0 };
const juce::Colour ClaudeVSTLookAndFeel::textColourDim     { 0xff8a8a96 };

ClaudeVSTLookAndFeel::ClaudeVSTLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, backgroundColour);

    setColour (juce::Slider::textBoxTextColourId, textColour);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    setColour (juce::Slider::rotarySliderOutlineColourId, panelColourLight);

    setColour (juce::Label::textColourId, textColour);

    setColour (juce::ComboBox::backgroundColourId, panelColour);
    setColour (juce::ComboBox::textColourId, textColour);
    setColour (juce::ComboBox::outlineColourId, accentColourDim);
    setColour (juce::ComboBox::arrowColourId, textColour);

    setColour (juce::PopupMenu::backgroundColourId, panelColourLight);
    setColour (juce::PopupMenu::textColourId, textColour);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentColourDim);
    setColour (juce::PopupMenu::highlightedTextColourId, textColour);

    setColour (juce::ToggleButton::textColourId, textColour);

    setColour (juce::TextButton::buttonColourId, panelColourLight);
    setColour (juce::TextButton::textColourOffId, textColour);
    setColour (juce::TextButton::textColourOnId, backgroundColour);

    setColour (juce::ScrollBar::thumbColourId, accentColourDim);
}

void ClaudeVSTLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto radius = diameter * 0.5f;
    auto centre = bounds.getCentre();
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    auto lineWidth = juce::jmax (2.0f, radius * 0.2f);
    auto arcRadius = radius - lineWidth * 0.5f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (panelColourLight);
    g.strokePath (track, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (slider.isEnabled() ? accentColour : accentColourDim);
    g.strokePath (valueArc, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto knobRadius = juce::jmax (2.0f, arcRadius - lineWidth * 0.9f);
    g.setColour (panelColour);
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    g.setColour (accentColourDim);
    g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

    juce::Path pointer;
    auto pointerLength = knobRadius * 0.85f;
    auto pointerThickness = juce::jmax (2.0f, lineWidth * 0.45f);
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -pointerLength, pointerThickness, pointerLength, pointerThickness * 0.4f);
    g.setColour (textColour);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));

    // Simplified stand-in for Serum's drag-to-assign mod rings: an extra
    // outer ring when this knob's parameter is an active mod-matrix
    // destination (assignment itself is still via the Mod Matrix panel's
    // combo boxes, not drag-and-drop onto the knob).
    if (auto* modSlider = dynamic_cast<ModulatableSlider*> (&slider))
    {
        if (modSlider->isModTarget)
        {
            juce::Path modRing;
            auto ringRadius = arcRadius + lineWidth * 0.75f;
            modRing.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
            g.setColour (modRingColour);
            g.strokePath (modRing, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
}

void ClaudeVSTLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                              bool shouldDrawButtonAsHighlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    auto ledSize = juce::jmin (bounds.getHeight() - 6.0f, 14.0f);
    auto ledBounds = juce::Rectangle<float> (bounds.getX() + 2.0f, bounds.getCentreY() - ledSize * 0.5f, ledSize, ledSize);

    g.setColour (button.getToggleState() ? accentColour : panelColourLight);
    g.fillEllipse (ledBounds);
    g.setColour (accentColourDim);
    g.drawEllipse (ledBounds, 1.0f);

    if (! button.getButtonText().isEmpty())
    {
        g.setColour (textColour.withAlpha (shouldDrawButtonAsHighlighted ? 1.0f : 0.85f));
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawText (button.getButtonText(), bounds.withTrimmedLeft (ledSize + 8.0f),
                    juce::Justification::centredLeft);
    }
}

void ClaudeVSTLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                          int, int, int, int, juce::ComboBox&)
{
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    g.setColour (panelColour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (accentColourDim);
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    auto arrowZone = bounds.removeFromRight (20.0f);
    juce::Path arrow;
    arrow.startNewSubPath (arrowZone.getCentreX() - 4.0f, arrowZone.getCentreY() - 2.0f);
    arrow.lineTo (arrowZone.getCentreX(), arrowZone.getCentreY() + 3.0f);
    arrow.lineTo (arrowZone.getCentreX() + 4.0f, arrowZone.getCentreY() - 2.0f);
    g.setColour (textColour);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ClaudeVSTLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                                  bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    auto colour = panelColourLight;
    if (shouldDrawButtonAsDown)
        colour = accentColourDim;
    else if (shouldDrawButtonAsHighlighted)
        colour = panelColourLight.brighter (0.15f);

    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (accentColourDim);
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
}

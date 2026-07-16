#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <memory>
#include <vector>

// A juce::Slider that can show a coloured ring when its bound parameter is
// an active modulation-matrix destination - the simplified stand-in for
// Serum's drag-to-assign mod rings (see ClaudeVSTLookAndFeel::drawRotarySlider,
// which checks isModTarget). Assignment is still done via the Source/
// Destination combo boxes in the Mod Matrix panel, not by dragging onto the
// knob itself - true drag-and-drop assignment is future work.
class ModulatableSlider : public juce::Slider
{
public:
    using juce::Slider::Slider;
    bool isModTarget = false;
};

// Shared control-building helpers used by both the main content area and the
// effects sidebar, so neither needs its own copy of this bookkeeping.
namespace ControlRowHelpers
{
    // One control (Slider, ComboBox, or ToggleButton - only the matching
    // attachment is non-null) plus its label. Component::setBounds() works
    // polymorphically across all three, so layout code doesn't need to know
    // which kind a given control is.
    struct LabelledControl
    {
        juce::Label label;
        std::unique_ptr<juce::Component> control;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
        juce::String paramId;   // kept for the mod-ring lookup
    };

    using Row = std::vector<std::unique_ptr<LabelledControl>>;

    void addSlider (juce::Component& parent, Row& row, juce::AudioProcessorValueTreeState& state,
                     const juce::String& labelText, const juce::String& paramId);
    void addCombo (juce::Component& parent, Row& row, juce::AudioProcessorValueTreeState& state,
                    const juce::String& labelText, const juce::String& paramId);
    void addToggle (juce::Component& parent, Row& row, juce::AudioProcessorValueTreeState& state,
                     const juce::String& labelText, const juce::String& paramId);

    void layoutRow (Row& row, juce::Rectangle<int> area);

    // Scans every ModulatableSlider in the given rows and sets isModTarget
    // based on whether its paramId currently appears as an active mod-slot
    // destination; repaints any that changed. Called periodically from a
    // Timer (see PluginEditor.cpp).
    void updateModTargets (juce::AudioProcessorValueTreeState& state, const std::vector<Row*>& rows);
}

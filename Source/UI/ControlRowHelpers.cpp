#include "ControlRowHelpers.h"
#include "../DSP/Modulation/ModulationDestinations.h"
#include "../Parameters/ParameterIDs.h"
#include <cstring>

namespace ControlRowHelpers
{
    void addSlider (juce::Component& parent, Row& row, juce::AudioProcessorValueTreeState& state,
                     const juce::String& labelText, const juce::String& paramId)
    {
        auto lc = std::make_unique<LabelledControl>();
        lc->paramId = paramId;

        auto slider = std::make_unique<ModulatableSlider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 55, 18);

        parent.addAndMakeVisible (*slider);
        lc->sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, *slider);

        lc->label.setText (labelText, juce::dontSendNotification);
        lc->label.setJustificationType (juce::Justification::centred);
        lc->label.setFont (lc->label.getFont().withHeight (12.0f));
        parent.addAndMakeVisible (lc->label);

        lc->control = std::move (slider);
        row.push_back (std::move (lc));
    }

    void addCombo (juce::Component& parent, Row& row, juce::AudioProcessorValueTreeState& state,
                    const juce::String& labelText, const juce::String& paramId)
    {
        auto lc = std::make_unique<LabelledControl>();
        lc->paramId = paramId;

        auto combo = std::make_unique<juce::ComboBox>();
        if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramId)))
        {
            int itemId = 1;
            for (auto& choice : choiceParam->choices)
                combo->addItem (choice, itemId++);
        }

        parent.addAndMakeVisible (*combo);
        lc->comboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramId, *combo);

        lc->label.setText (labelText, juce::dontSendNotification);
        lc->label.setJustificationType (juce::Justification::centred);
        lc->label.setFont (lc->label.getFont().withHeight (12.0f));
        parent.addAndMakeVisible (lc->label);

        lc->control = std::move (combo);
        row.push_back (std::move (lc));
    }

    void addToggle (juce::Component& parent, Row& row, juce::AudioProcessorValueTreeState& state,
                     const juce::String& labelText, const juce::String& paramId)
    {
        auto lc = std::make_unique<LabelledControl>();
        lc->paramId = paramId;

        auto toggle = std::make_unique<juce::ToggleButton> (labelText);
        parent.addAndMakeVisible (*toggle);
        lc->buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, *toggle);

        // The toggle draws its own label text (see ClaudeVSTLookAndFeel::drawToggleButton),
        // so the separate label stays empty and just reserves layout space for alignment
        // with slider/combo columns in the same row.
        lc->control = std::move (toggle);
        row.push_back (std::move (lc));
    }

    void layoutRow (Row& row, juce::Rectangle<int> area)
    {
        if (row.empty())
            return;

        auto columnWidth = area.getWidth() / (int) row.size();

        for (auto& lc : row)
        {
            auto column = area.removeFromLeft (columnWidth);

            if (dynamic_cast<juce::ToggleButton*> (lc->control.get()) != nullptr)
            {
                lc->label.setBounds (column.removeFromTop (0));   // unused for toggles
                lc->control->setBounds (column.reduced (2));
            }
            else
            {
                lc->label.setBounds (column.removeFromTop (16));
                lc->control->setBounds (column.reduced (2));
            }
        }
    }

    void updateModTargets (juce::AudioProcessorValueTreeState& state, const std::vector<Row*>& rows)
    {
        const char* slotDestIds[] = { ParameterIDs::modSlot1Dest, ParameterIDs::modSlot2Dest,
                                       ParameterIDs::modSlot3Dest, ParameterIDs::modSlot4Dest };
        const char* slotSourceIds[] = { ParameterIDs::modSlot1Source, ParameterIDs::modSlot2Source,
                                         ParameterIDs::modSlot3Source, ParameterIDs::modSlot4Source };

        const auto& destinations = ModulationDestinations::getAll();
        juce::StringArray activeDestIds;

        for (int i = 0; i < 4; ++i)
        {
            auto* sourceParam = state.getRawParameterValue (slotSourceIds[i]);
            auto* destParam = state.getRawParameterValue (slotDestIds[i]);
            if (sourceParam == nullptr || destParam == nullptr)
                continue;

            if (sourceParam->load() <= 0.5f)   // source index 0 = "None"
                continue;

            auto destIndex = (int) std::lround (destParam->load()) - 1;
            if (destIndex >= 0 && destIndex < (int) destinations.size())
                activeDestIds.add (destinations[(size_t) destIndex].id);
        }

        for (auto* row : rows)
        {
            for (auto& lc : *row)
            {
                if (auto* modSlider = dynamic_cast<ModulatableSlider*> (lc->control.get()))
                {
                    auto shouldBeTarget = activeDestIds.contains (lc->paramId);
                    if (modSlider->isModTarget != shouldBeTarget)
                    {
                        modSlider->isModTarget = shouldBeTarget;
                        modSlider->repaint();
                    }
                }
            }
        }
    }
}

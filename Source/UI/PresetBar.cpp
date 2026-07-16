#include "PresetBar.h"
#include "ClaudeVSTLookAndFeel.h"
#include "../Parameters/Presets.h"

PresetBar::PresetBar (ClaudeVSTAudioProcessor& processorToUse)
    : processorRef (processorToUse)
{
    addAndMakeVisible (presetBox);
    presetBox.onChange = [this]
    {
        auto id = presetBox.getSelectedId();
        if (id > 0)
        {
            processorRef.setCurrentProgram (id - 1);
            lastProgramIndex = processorRef.getCurrentProgram();
        }
    };

    prevButton.onClick = [this] { goToPrevious(); };
    nextButton.onClick = [this] { goToNext(); };
    saveButton.onClick = [this] { promptToSave(); };
    randomButton.onClick = [this] { processorRef.randomizeAllParameters(); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    addAndMakeVisible (saveButton);
    addAndMakeVisible (randomButton);

    refreshList();
    startTimerHz (5);   // catches program changes made via the host's own UI
}

PresetBar::~PresetBar() = default;

void PresetBar::goToPrevious()
{
    auto numPrograms = processorRef.getNumPrograms();
    if (numPrograms <= 0)
        return;
    auto index = (processorRef.getCurrentProgram() - 1 + numPrograms) % numPrograms;
    processorRef.setCurrentProgram (index);
    refreshSelection();
}

void PresetBar::goToNext()
{
    auto numPrograms = processorRef.getNumPrograms();
    if (numPrograms <= 0)
        return;
    auto index = (processorRef.getCurrentProgram() + 1) % numPrograms;
    processorRef.setCurrentProgram (index);
    refreshSelection();
}

void PresetBar::promptToSave()
{
    auto* window = new juce::AlertWindow ("Save Preset", "Enter a name for this preset:", juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", processorRef.getProgramName (processorRef.getCurrentProgram()));
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    window->enterModalState (true,
        juce::ModalCallbackFunction::create ([this, window] (int result)
        {
            if (result == 1)
            {
                auto name = window->getTextEditorContents ("name").trim();
                if (name.isNotEmpty())
                {
                    processorRef.savePresetAs (name);
                    refreshList();
                }
            }
        }),
        true);
}

void PresetBar::refreshList()
{
    presetBox.clear (juce::dontSendNotification);

    const auto& factory = Presets::getFactoryPresets();
    auto numFactory = processorRef.getNumFactoryPresets();
    auto numPrograms = processorRef.getNumPrograms();

    // One section per category (Bass, Lead, Pad, ...), each listing its
    // presets in their original declared order - a category is skipped
    // entirely if no factory preset belongs to it.
    for (auto category : Presets::getAllCategories())
    {
        bool headingAdded = false;
        for (int i = 0; i < numFactory; ++i)
        {
            if (factory[(size_t) i].category != category)
                continue;

            if (! headingAdded)
            {
                presetBox.addSectionHeading (Presets::getCategoryName (category));
                headingAdded = true;
            }
            presetBox.addItem (processorRef.getProgramName (i), i + 1);
        }
    }

    if (numPrograms > numFactory)
    {
        presetBox.addSectionHeading ("User");
        for (int i = numFactory; i < numPrograms; ++i)
            presetBox.addItem (processorRef.getProgramName (i), i + 1);
    }

    lastNumPrograms = numPrograms;
    refreshSelection();
}

void PresetBar::refreshSelection()
{
    auto index = processorRef.getCurrentProgram();
    lastProgramIndex = index;
    presetBox.setSelectedId (index + 1, juce::dontSendNotification);
}

void PresetBar::timerCallback()
{
    if (processorRef.getNumPrograms() != lastNumPrograms)
        refreshList();
    else if (processorRef.getCurrentProgram() != lastProgramIndex)
        refreshSelection();
}

void PresetBar::paint (juce::Graphics& g)
{
    g.setColour (ClaudeVSTLookAndFeel::panelColour);
    g.fillRect (getLocalBounds());
}

void PresetBar::resized()
{
    auto area = getLocalBounds().reduced (4);
    prevButton.setBounds (area.removeFromLeft (24));
    nextButton.setBounds (area.removeFromRight (24));
    randomButton.setBounds (area.removeFromRight (44));
    area.removeFromRight (4);
    saveButton.setBounds (area.removeFromRight (52));
    area.removeFromRight (4);
    presetBox.setBounds (area);
}

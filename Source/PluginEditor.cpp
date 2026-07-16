#include "PluginEditor.h"
#include "Parameters/ParameterIDs.h"
#include "UI/WavetableDisplay.h"
#include "UI/EnvelopeDisplay.h"
#include "UI/LFODisplay.h"
#include "UI/FilterResponseDisplay.h"

namespace
{
    constexpr int presetBarHeight = 34;
    constexpr int keyboardBarHeight = 26;
    constexpr int pianoHeight = 40;
    constexpr int sidebarWidth = 250;
    constexpr int contentWidth = 820;
    constexpr int panelSpacing = 8;
}

// ----------------------------------------------------------------------
// MainContent
// ----------------------------------------------------------------------

ClaudeVSTAudioProcessorEditor::MainContent::MainContent (ClaudeVSTAudioProcessor& processorToUse)
{
    auto& state = processorToUse.apvts;

    {
        auto panel = std::make_unique<SectionPanel> (state, "Osc A");
        panel->setDisplay (std::make_unique<WavetableDisplay> (state, processorToUse.getWaveTableSet(),
                                                                 ParameterIDs::oscAWaveSelect, ParameterIDs::oscAMorph), 70);
        panel->addSlider ("Morph", ParameterIDs::oscAMorph);
        panel->addSlider ("Level", ParameterIDs::oscALevel);
        panel->addSlider ("Pan", ParameterIDs::oscAPan);
        panel->newRow();
        panel->addSlider ("Octave", ParameterIDs::oscAOctave);
        panel->addSlider ("Semitone", ParameterIDs::oscASemitone);
        panel->addSlider ("Fine", ParameterIDs::oscAFine);
        panel->newRow();
        panel->addSlider ("Uni Voices", ParameterIDs::oscAUnisonVoices);
        panel->addSlider ("Uni Detune", ParameterIDs::oscAUnisonDetune);
        panel->addSlider ("Uni Width", ParameterIDs::oscAUnisonWidth);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Osc B");
        panel->setDisplay (std::make_unique<WavetableDisplay> (state, processorToUse.getWaveTableSet(),
                                                                 ParameterIDs::oscBWaveSelect, ParameterIDs::oscBMorph), 70);
        panel->addSlider ("Morph", ParameterIDs::oscBMorph);
        panel->addSlider ("Level", ParameterIDs::oscBLevel);
        panel->addSlider ("Pan", ParameterIDs::oscBPan);
        panel->newRow();
        panel->addSlider ("Octave", ParameterIDs::oscBOctave);
        panel->addSlider ("Semitone", ParameterIDs::oscBSemitone);
        panel->addSlider ("Fine", ParameterIDs::oscBFine);
        panel->newRow();
        panel->addSlider ("Uni Voices", ParameterIDs::oscBUnisonVoices);
        panel->addSlider ("Uni Detune", ParameterIDs::oscBUnisonDetune);
        panel->addSlider ("Uni Width", ParameterIDs::oscBUnisonWidth);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Filter");
        panel->setDisplay (std::make_unique<FilterResponseDisplay> (state, ParameterIDs::filterType,
                                                                      ParameterIDs::filterCutoff, ParameterIDs::filterResonance), 70);
        panel->addCombo ("Type", ParameterIDs::filterType);
        panel->addSlider ("Cutoff", ParameterIDs::filterCutoff);
        panel->addSlider ("Resonance", ParameterIDs::filterResonance);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Amp Envelope");
        panel->setDisplay (std::make_unique<EnvelopeDisplay> (state, ParameterIDs::ampAttack, ParameterIDs::ampDecay,
                                                                ParameterIDs::ampSustain, ParameterIDs::ampRelease), 60);
        panel->addSlider ("Attack", ParameterIDs::ampAttack);
        panel->addSlider ("Decay", ParameterIDs::ampDecay);
        panel->addSlider ("Sustain", ParameterIDs::ampSustain);
        panel->addSlider ("Release", ParameterIDs::ampRelease);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "LFO 1");
        panel->setDisplay (std::make_unique<LFODisplay> (state, ParameterIDs::lfo1Shape, processorToUse.customLfo1Shape), 80);
        panel->addCombo ("Shape", ParameterIDs::lfo1Shape);
        panel->addSlider ("Rate", ParameterIDs::lfo1Rate);
        panel->addToggle ("Retrig", ParameterIDs::lfo1Retrig);
        panel->newRow();
        panel->addToggle ("Sync", ParameterIDs::lfo1Sync);
        panel->addCombo ("Division", ParameterIDs::lfo1SyncDivision);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "LFO 2");
        panel->setDisplay (std::make_unique<LFODisplay> (state, ParameterIDs::lfo2Shape, processorToUse.customLfo2Shape), 80);
        panel->addCombo ("Shape", ParameterIDs::lfo2Shape);
        panel->addSlider ("Rate", ParameterIDs::lfo2Rate);
        panel->addToggle ("Retrig", ParameterIDs::lfo2Retrig);
        panel->newRow();
        panel->addToggle ("Sync", ParameterIDs::lfo2Sync);
        panel->addCombo ("Division", ParameterIDs::lfo2SyncDivision);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Mod Envelope");
        panel->setDisplay (std::make_unique<EnvelopeDisplay> (state, ParameterIDs::modEnvAttack, ParameterIDs::modEnvDecay,
                                                                ParameterIDs::modEnvSustain, ParameterIDs::modEnvRelease), 60);
        panel->addSlider ("Attack", ParameterIDs::modEnvAttack);
        panel->addSlider ("Decay", ParameterIDs::modEnvDecay);
        panel->addSlider ("Sustain", ParameterIDs::modEnvSustain);
        panel->addSlider ("Release", ParameterIDs::modEnvRelease);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Macros");
        panel->addSlider ("Macro 1", ParameterIDs::macro1);
        panel->addSlider ("Macro 2", ParameterIDs::macro2);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Mod Matrix");
        const char* sourceIds[] = { ParameterIDs::modSlot1Source, ParameterIDs::modSlot2Source,
                                     ParameterIDs::modSlot3Source, ParameterIDs::modSlot4Source };
        const char* destIds[]   = { ParameterIDs::modSlot1Dest, ParameterIDs::modSlot2Dest,
                                     ParameterIDs::modSlot3Dest, ParameterIDs::modSlot4Dest };
        const char* depthIds[]  = { ParameterIDs::modSlot1Depth, ParameterIDs::modSlot2Depth,
                                     ParameterIDs::modSlot3Depth, ParameterIDs::modSlot4Depth };

        for (int i = 0; i < 4; ++i)
        {
            if (i > 0)
                panel->newRow();
            panel->addCombo ("Source", sourceIds[i]);
            panel->addCombo ("Destination", destIds[i]);
            panel->addSlider ("Depth", depthIds[i]);
        }
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    int totalHeight = panelSpacing;
    for (auto& panel : panels)
        totalHeight += panel->getPreferredHeight() + panelSpacing;
    setSize (contentWidth, totalHeight);
}

void ClaudeVSTAudioProcessorEditor::MainContent::resized()
{
    auto width = getWidth();
    int y = panelSpacing;

    for (auto& panel : panels)
    {
        auto h = panel->getPreferredHeight();
        panel->setBounds (panelSpacing, y, width - panelSpacing * 2, h);
        y += h + panelSpacing;
    }
}

std::vector<ControlRowHelpers::Row*> ClaudeVSTAudioProcessorEditor::MainContent::getAllRowPointers()
{
    std::vector<ControlRowHelpers::Row*> result;
    for (auto& panel : panels)
        for (auto* row : panel->getAllRowPointers())
            result.push_back (row);
    return result;
}

// ----------------------------------------------------------------------
// EffectsSidebar
// ----------------------------------------------------------------------

ClaudeVSTAudioProcessorEditor::EffectsSidebar::EffectsSidebar (ClaudeVSTAudioProcessor& processorToUse)
{
    auto& state = processorToUse.apvts;

    {
        auto panel = std::make_unique<SectionPanel> (state, "Distortion");
        panel->addCombo ("Type", ParameterIDs::distortionType);
        panel->newRow();
        panel->addSlider ("Drive", ParameterIDs::distortionDrive);
        panel->addSlider ("Mix", ParameterIDs::distortionMix);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Chorus");
        panel->addToggle ("On", ParameterIDs::chorusEnable);
        panel->addSlider ("Rate", ParameterIDs::chorusRate);
        panel->newRow();
        panel->addSlider ("Depth", ParameterIDs::chorusDepth);
        panel->addSlider ("Fdbk", ParameterIDs::chorusFeedback);
        panel->newRow();
        panel->addSlider ("Mix", ParameterIDs::chorusMix);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Delay");
        panel->addToggle ("On", ParameterIDs::delayEnable);
        panel->addSlider ("Time", ParameterIDs::delayTime);
        panel->newRow();
        panel->addToggle ("Sync", ParameterIDs::delaySync);
        panel->addCombo ("Div", ParameterIDs::delaySyncDivision);
        panel->newRow();
        panel->addSlider ("Fdbk", ParameterIDs::delayFeedback);
        panel->addToggle ("Ping Pong", ParameterIDs::delayPingPong);
        panel->newRow();
        panel->addSlider ("Mix", ParameterIDs::delayMix);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Reverb");
        panel->addToggle ("On", ParameterIDs::reverbEnable);
        panel->addSlider ("Size", ParameterIDs::reverbRoomSize);
        panel->newRow();
        panel->addSlider ("Damp", ParameterIDs::reverbDamping);
        panel->addSlider ("Width", ParameterIDs::reverbWidth);
        panel->newRow();
        panel->addSlider ("Mix", ParameterIDs::reverbMix);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    {
        auto panel = std::make_unique<SectionPanel> (state, "Bitcrush");
        panel->addToggle ("On", ParameterIDs::bitcrushEnable);
        panel->addSlider ("Depth", ParameterIDs::bitcrushDepth);
        panel->newRow();
        panel->addSlider ("Rate /", ParameterIDs::bitcrushRateReduction);
        panel->addSlider ("Mix", ParameterIDs::bitcrushMix);
        addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
    }

    int totalHeight = panelSpacing;
    for (auto& panel : panels)
        totalHeight += panel->getPreferredHeight() + panelSpacing;
    setSize (sidebarWidth, totalHeight);
}

void ClaudeVSTAudioProcessorEditor::EffectsSidebar::resized()
{
    auto width = getWidth();
    int y = panelSpacing;

    for (auto& panel : panels)
    {
        auto h = panel->getPreferredHeight();
        panel->setBounds (panelSpacing, y, width - panelSpacing * 2, h);
        y += h + panelSpacing;
    }
}

std::vector<ControlRowHelpers::Row*> ClaudeVSTAudioProcessorEditor::EffectsSidebar::getAllRowPointers()
{
    std::vector<ControlRowHelpers::Row*> result;
    for (auto& panel : panels)
        for (auto* row : panel->getAllRowPointers())
            result.push_back (row);
    return result;
}

// ----------------------------------------------------------------------
// ClaudeVSTAudioProcessorEditor
// ----------------------------------------------------------------------

ClaudeVSTAudioProcessorEditor::ClaudeVSTAudioProcessorEditor (ClaudeVSTAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      presetBar (p),
      keyboardBar (p),
      pianoKeyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      sidebar (p),
      content (p)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (presetBar);
    addAndMakeVisible (keyboardBar);

    addAndMakeVisible (pianoKeyboard);
    pianoKeyboard.setAvailableRange (24, 108);
    pianoKeyboard.setLowestVisibleKey (48);

    addAndMakeVisible (sidebarViewport);
    sidebarViewport.setViewedComponent (&sidebar, false);
    sidebarViewport.setScrollBarsShown (true, false);

    addAndMakeVisible (contentViewport);
    contentViewport.setViewedComponent (&content, false);
    contentViewport.setScrollBarsShown (true, false);

    setSize (1100, 820);
    startTimerHz (5);
}

ClaudeVSTAudioProcessorEditor::~ClaudeVSTAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void ClaudeVSTAudioProcessorEditor::timerCallback()
{
    auto rows = content.getAllRowPointers();
    auto sidebarRows = sidebar.getAllRowPointers();
    rows.insert (rows.end(), sidebarRows.begin(), sidebarRows.end());
    ControlRowHelpers::updateModTargets (processorRef.apvts, rows);
}

void ClaudeVSTAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (ClaudeVSTLookAndFeel::backgroundColour);
}

void ClaudeVSTAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    presetBar.setBounds (area.removeFromTop (presetBarHeight));
    keyboardBar.setBounds (area.removeFromTop (keyboardBarHeight));
    pianoKeyboard.setBounds (area.removeFromTop (pianoHeight));

    sidebarViewport.setBounds (area.removeFromLeft (sidebarWidth));
    contentViewport.setBounds (area);
}

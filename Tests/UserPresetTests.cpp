#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters/ParameterIDs.h"

// Covers ClaudeVSTAudioProcessor's user (custom) preset save/load path added
// alongside the PresetBar dropdown+Save UI: presets saved to
// getUserPresetsDirectory() must be selectable via the same program API used
// for factory presets, restore the exact state that was saved, and be picked
// up by a *different* processor instance (simulating relaunching the plugin)
// via the directory scan that runs at construction.
//
// These tests write real files under getUserPresetsDirectory() (there's no
// injectable test directory - the plugin only ever looks in one real place)
// so every test cleans up whatever it created, and also clears any
// same-named leftover from a previous crashed run before it starts.
class UserPresetTests : public juce::UnitTest
{
public:
    UserPresetTests() : juce::UnitTest ("User presets") {}

    void runTest() override
    {
        const juce::String presetName = "__ClaudeVSTUnitTest_Preset__";
        auto presetFile = ClaudeVSTAudioProcessor::getUserPresetsDirectory()
                               .getChildFile (juce::File::createLegalFileName (presetName) + ".xml");
        presetFile.deleteFile();

        beginTest ("Saving a preset adds it to the program list and it round-trips");
        {
            ClaudeVSTAudioProcessor processor;
            processor.setPlayConfigDetails (0, 2, 44100.0, 512);
            processor.prepareToPlay (44100.0, 512);

            auto numFactory = processor.getNumFactoryPresets();
            auto numBefore = processor.getNumPrograms();
            expectEquals (numBefore, numFactory);

            auto* cutoffParam = processor.apvts.getParameter (ParameterIDs::filterCutoff);
            expect (cutoffParam != nullptr);
            const float distinctiveCutoff = 3333.0f;
            cutoffParam->setValueNotifyingHost (cutoffParam->convertTo0to1 (distinctiveCutoff));

            processor.savePresetAs (presetName);

            expectEquals (processor.getNumPrograms(), numFactory + 1);
            expectEquals (processor.getCurrentProgram(), numFactory);
            expectEquals (processor.getProgramName (numFactory), presetName);
            expect (presetFile.existsAsFile());

            // Switch away, then back, and confirm the saved value survives
            // the round trip through disk (not just an in-memory copy).
            cutoffParam->setValueNotifyingHost (cutoffParam->convertTo0to1 (500.0f));
            processor.setCurrentProgram (numFactory);
            expectWithinAbsoluteError (processor.apvts.getRawParameterValue (ParameterIDs::filterCutoff)->load(),
                                        distinctiveCutoff, 1.0f);
        }

        beginTest ("A new processor instance discovers previously saved user presets on disk");
        {
            expect (presetFile.existsAsFile());

            ClaudeVSTAudioProcessor freshProcessor;
            freshProcessor.setPlayConfigDetails (0, 2, 44100.0, 512);
            freshProcessor.prepareToPlay (44100.0, 512);

            auto numFactory = freshProcessor.getNumFactoryPresets();
            expectEquals (freshProcessor.getNumPrograms(), numFactory + 1);
            expectEquals (freshProcessor.getProgramName (numFactory), presetName);

            bool found = false;
            for (auto& name : freshProcessor.getUserPresetNames())
                found = found || name == presetName;
            expect (found);
        }

        presetFile.deleteFile();
    }
};

static UserPresetTests userPresetTests;

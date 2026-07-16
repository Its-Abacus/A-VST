#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Modulation/ModulationMatrix.h"
#include "Parameters/ParameterIDs.h"
#include <cstring>

class ModulationMatrixTests : public juce::UnitTest
{
public:
    ModulationMatrixTests() : juce::UnitTest ("ModulationMatrix") {}

    void runTest() override
    {
        // A standalone parameter with the same range as the real
        // filterCutoff parameter, used to exercise apply()'s normalised
        // conversion math without needing a full APVTS/processor.
        juce::AudioParameterFloat cutoffParam (juce::ParameterID { "testCutoff", 1 }, "Test Cutoff",
                                                juce::NormalisableRange<float> (20.0f, 20000.0f), 2000.0f);

        const auto& destinations = ModulationDestinations::getAll();
        int cutoffDestIndex = -1;
        for (int i = 0; i < (int) destinations.size(); ++i)
            if (std::strcmp (destinations[(size_t) i].id, ParameterIDs::filterCutoff) == 0)
                cutoffDestIndex = i + 1; // 1-based; 0 means "None"

        expect (cutoffDestIndex > 0);

        beginTest ("No active slots leaves the base value unchanged");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            ModulationMatrix::SourceValues sources;
            auto result = ModulationMatrix::apply (ParameterIDs::filterCutoff, &cutoffParam, 5000.0f, slots, sources);
            expectEquals (result, 5000.0f);
        }

        beginTest ("A slot targeting a different parameter has no effect");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            slots[0] = { ModulationMatrix::sourceLfo1, cutoffDestIndex, 1.0f };
            ModulationMatrix::SourceValues sources;
            sources.lfo1 = 1.0f;

            auto result = ModulationMatrix::apply ("someOtherParam", &cutoffParam, 5000.0f, slots, sources);
            expectEquals (result, 5000.0f);
        }

        beginTest ("Positive depth at max source value pushes toward the top of the range");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            slots[0] = { ModulationMatrix::sourceLfo1, cutoffDestIndex, 1.0f };
            ModulationMatrix::SourceValues sources;
            sources.lfo1 = 1.0f;   // full bipolar +1

            // base normalised(2000/20000-ish range with default skew=1 here since no skew set) + 1.0 offset -> clamps to 1.0 normalised -> 20000 Hz
            auto result = ModulationMatrix::apply (ParameterIDs::filterCutoff, &cutoffParam, 2000.0f, slots, sources);
            expectWithinAbsoluteError (result, 20000.0f, 1.0f);
        }

        beginTest ("Negative depth at max source value pushes toward the bottom of the range, clamped");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            slots[0] = { ModulationMatrix::sourceLfo1, cutoffDestIndex, -1.0f };
            ModulationMatrix::SourceValues sources;
            sources.lfo1 = 1.0f;

            auto result = ModulationMatrix::apply (ParameterIDs::filterCutoff, &cutoffParam, 2000.0f, slots, sources);
            expectWithinAbsoluteError (result, 20.0f, 1.0f);
        }

        beginTest ("Two slots on the same destination sum, and can cancel out");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            slots[0] = { ModulationMatrix::sourceLfo1, cutoffDestIndex, 0.4f };
            slots[1] = { ModulationMatrix::sourceLfo2, cutoffDestIndex, -0.4f };
            ModulationMatrix::SourceValues sources;
            sources.lfo1 = 1.0f;
            sources.lfo2 = 1.0f;

            auto result = ModulationMatrix::apply (ParameterIDs::filterCutoff, &cutoffParam, 2000.0f, slots, sources);
            expectWithinAbsoluteError (result, 2000.0f, 1.0f);
        }

        beginTest ("A slot with sourceIndex None is inactive even if depth is nonzero");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            slots[0] = { ModulationMatrix::sourceNone, cutoffDestIndex, 1.0f };
            ModulationMatrix::SourceValues sources;

            auto result = ModulationMatrix::apply (ParameterIDs::filterCutoff, &cutoffParam, 5000.0f, slots, sources);
            expectEquals (result, 5000.0f);
        }

        beginTest ("Macro sources are read correctly");
        {
            std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots {};
            slots[0] = { ModulationMatrix::sourceMacro1, cutoffDestIndex, 1.0f };
            ModulationMatrix::SourceValues sources;
            sources.macro1 = 1.0f;

            auto result = ModulationMatrix::apply (ParameterIDs::filterCutoff, &cutoffParam, 2000.0f, slots, sources);
            expectWithinAbsoluteError (result, 20000.0f, 1.0f);
        }
    }
};

static ModulationMatrixTests modulationMatrixTests;

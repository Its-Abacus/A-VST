#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/Presets.h"

// Drives the real AudioProcessor with real MIDI, headless - no GUI/host
// needed. Confirms the full oscillator -> filter -> envelope chain actually
// produces sound on note-on and goes silent after the release tail.
class PluginProcessorSmokeTests : public juce::UnitTest
{
public:
    PluginProcessorSmokeTests() : juce::UnitTest ("PluginProcessor audio smoke test") {}

    void runTest() override
    {
        ClaudeVSTAudioProcessor processor;

        const double sampleRate = 44100.0;
        const int blockSize = 512;
        processor.setPlayConfigDetails (0, 2, sampleRate, blockSize);
        processor.prepareToPlay (sampleRate, blockSize);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;

        beginTest ("Note-on produces non-silent audio once the envelope has attacked");
        {
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);

            float maxAbs = 0.0f;
            auto numBlocks = (int) (0.3 * sampleRate / blockSize) + 1;

            for (int block = 0; block < numBlocks; ++block)
            {
                buffer.clear();
                processor.processBlock (buffer, midi);
                midi.clear();

                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    maxAbs = juce::jmax (maxAbs, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
            }

            expect (maxAbs > 0.01f);
        }

        beginTest ("Note-off leads to silence after the release tail");
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);

            auto numBlocks = (int) (2.0 * sampleRate / blockSize) + 1;
            float maxAbsOnLastBlock = 0.0f;

            for (int block = 0; block < numBlocks; ++block)
            {
                buffer.clear();
                processor.processBlock (buffer, midi);
                midi.clear();

                if (block == numBlocks - 1)
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        maxAbsOnLastBlock = juce::jmax (maxAbsOnLastBlock, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
            }

            expect (maxAbsOnLastBlock < 0.001f);
        }

        beginTest ("Every factory preset applies its values and produces audible sound");
        {
            const auto& presets = Presets::getFactoryPresets();
            expectEquals (processor.getNumPrograms(), (int) presets.size());

            for (int i = 0; i < (int) presets.size(); ++i)
            {
                processor.setCurrentProgram (i);
                expectEquals (processor.getCurrentProgram(), i);
                expectEquals (processor.getProgramName (i), presets[(size_t) i].name);
                expectWithinAbsoluteError (processor.apvts.getRawParameterValue (ParameterIDs::oscAMorph)->load(),
                                            presets[(size_t) i].oscA.morph, 0.001f);

                midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);

                float maxAbs = 0.0f;
                auto numBlocks = (int) (0.3 * sampleRate / blockSize) + 1;

                for (int block = 0; block < numBlocks; ++block)
                {
                    buffer.clear();
                    processor.processBlock (buffer, midi);
                    midi.clear();

                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        maxAbs = juce::jmax (maxAbs, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
                }

                expect (maxAbs > 0.005f);

                midi.addEvent (juce::MidiMessage::noteOff (1, 57), 0);
                buffer.clear();
                processor.processBlock (buffer, midi);
                midi.clear();
            }
        }
    }
};

static PluginProcessorSmokeTests pluginProcessorSmokeTests;

#include "PluginProcessor.h"
#include "Parameters/ParameterIDs.h"
#include "DSP/Modulation/LFO.h"
#include <cmath>

class RandomizeTests : public juce::UnitTest
{
public:
    RandomizeTests() : juce::UnitTest ("Randomize") {}

    void runTest() override
    {
        beginTest ("Randomizing changes the parameter state");
        {
            ClaudeVSTAudioProcessor processor;
            processor.setPlayConfigDetails (0, 2, 44100.0, 512);
            processor.prepareToPlay (44100.0, 512);

            auto before = processor.apvts.copyState().toXmlString();
            processor.randomizeAllParameters();
            auto after = processor.apvts.copyState().toXmlString();

            expect (before != after, "Expected randomizeAllParameters() to change at least one parameter");
        }

        beginTest ("Randomized LFO shape never lands on the user's Custom shape");
        {
            ClaudeVSTAudioProcessor processor;
            processor.setPlayConfigDetails (0, 2, 44100.0, 512);
            processor.prepareToPlay (44100.0, 512);

            auto customIndex = (int) LfoShape::count - 1;

            for (int i = 0; i < 100; ++i)
            {
                processor.randomizeAllParameters();
                auto lfo1Shape = (int) std::lround (processor.apvts.getRawParameterValue (ParameterIDs::lfo1Shape)->load());
                auto lfo2Shape = (int) std::lround (processor.apvts.getRawParameterValue (ParameterIDs::lfo2Shape)->load());
                expect (lfo1Shape != customIndex);
                expect (lfo2Shape != customIndex);
            }
        }

        beginTest ("Randomized patches are usually capable of producing audible sound");
        {
            // Randomness could occasionally land on a very quiet combination
            // by chance (e.g. both oscillator waves picking silence-adjacent
            // settings simultaneously is not possible since level is biased
            // audible, but a slow attack + short render window could still
            // read quiet) - so this checks that the clear majority of rolls
            // are audible rather than requiring every single one to be.
            int audibleCount = 0;
            constexpr int numTrials = 20;
            constexpr double sampleRate = 44100.0;
            constexpr int blockSize = 512;

            for (int trial = 0; trial < numTrials; ++trial)
            {
                ClaudeVSTAudioProcessor processor;
                processor.setPlayConfigDetails (0, 2, sampleRate, blockSize);
                processor.prepareToPlay (sampleRate, blockSize);
                processor.randomizeAllParameters();

                juce::AudioBuffer<float> buffer (2, blockSize);
                juce::MidiBuffer midi;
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

                if (maxAbs > 0.005f)
                    ++audibleCount;
            }

            expect (audibleCount >= (numTrials * 3) / 4,
                    "Fewer than 3/4 of randomized patches were audible within 0.3s: " + juce::String (audibleCount) + "/" + juce::String (numTrials));
        }
    }
};

static RandomizeTests randomizeTests;

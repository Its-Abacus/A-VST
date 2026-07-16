#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters/Presets.h"
#include <cmath>
#include <vector>

namespace
{
    // Renders a single held note and returns the RMS of each
    // chunkSamples-sized chunk, skipping the first skipSeconds to avoid
    // measuring the attack transient.
    std::vector<float> renderChunkRmsSeries (ClaudeVSTAudioProcessor& processor, double sampleRate, int blockSize,
                                              int chunkSamples, double totalSeconds, double skipSeconds)
    {
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 100), 0);

        std::vector<float> chunkRms;
        juce::AudioBuffer<float> chunkAccum (2, chunkSamples);
        int chunkFill = 0;
        chunkAccum.clear();

        auto totalSamples = (int) (totalSeconds * sampleRate);
        auto skipSamples = (int) (skipSeconds * sampleRate);
        int samplesRendered = 0;

        while (samplesRendered < totalSamples)
        {
            buffer.clear();
            processor.processBlock (buffer, midi);
            midi.clear();

            for (int i = 0; i < buffer.getNumSamples() && samplesRendered < totalSamples; ++i, ++samplesRendered)
            {
                if (samplesRendered < skipSamples)
                    continue;

                for (int ch = 0; ch < chunkAccum.getNumChannels(); ++ch)
                    chunkAccum.setSample (ch, chunkFill, buffer.getSample (ch, i));

                if (++chunkFill == chunkSamples)
                {
                    chunkRms.push_back (chunkAccum.getRMSLevel (0, 0, chunkSamples));
                    chunkFill = 0;
                }
            }
        }

        return chunkRms;
    }

    float coefficientOfVariation (const std::vector<float>& values)
    {
        if (values.empty())
            return 0.0f;

        double mean = 0.0;
        for (auto v : values)
            mean += v;
        mean /= (double) values.size();

        if (mean < 1.0e-6)
            return 0.0f;

        double variance = 0.0;
        for (auto v : values)
            variance += (v - mean) * (v - mean);
        variance /= (double) values.size();

        return (float) (std::sqrt (variance) / mean);
    }
}

// End-to-end proof that modulation is actually audible through the real
// AudioProcessor, not just correct in isolated unit tests: a preset that
// routes an LFO to filter cutoff should show much more loudness variation
// over a held note than a preset with no modulation at all.
class ModulationIntegrationTests : public juce::UnitTest
{
public:
    ModulationIntegrationTests() : juce::UnitTest ("Modulation integration") {}

    void runTest() override
    {
        const double sampleRate = 44100.0;
        const int blockSize = 256;

        beginTest ("Wobble Bass produces far more RMS variation over time than a static preset");
        {
            const auto& presets = Presets::getFactoryPresets();
            int wobbleIndex = -1, initIndex = -1;
            for (int i = 0; i < (int) presets.size(); ++i)
            {
                if (presets[(size_t) i].name == "Wobble Bass") wobbleIndex = i;
                if (presets[(size_t) i].name == "Init") initIndex = i;
            }
            expect (wobbleIndex >= 0);
            expect (initIndex >= 0);

            ClaudeVSTAudioProcessor wobbleProcessor;
            wobbleProcessor.setPlayConfigDetails (0, 2, sampleRate, blockSize);
            wobbleProcessor.prepareToPlay (sampleRate, blockSize);
            wobbleProcessor.setCurrentProgram (wobbleIndex);
            auto wobbleRms = renderChunkRmsSeries (wobbleProcessor, sampleRate, blockSize, 512, 1.0, 0.05);

            ClaudeVSTAudioProcessor initProcessor;
            initProcessor.setPlayConfigDetails (0, 2, sampleRate, blockSize);
            initProcessor.prepareToPlay (sampleRate, blockSize);
            initProcessor.setCurrentProgram (initIndex);
            auto initRms = renderChunkRmsSeries (initProcessor, sampleRate, blockSize, 512, 1.0, 0.05);

            auto wobbleCv = coefficientOfVariation (wobbleRms);
            auto initCv = coefficientOfVariation (initRms);

            logMessage ("Wobble Bass RMS coefficient of variation: " + juce::String (wobbleCv, 4));
            logMessage ("Init RMS coefficient of variation: " + juce::String (initCv, 4));

            expect (wobbleCv > initCv * 3.0f);
            expect (wobbleCv > 0.05f);
        }
    }
};

static ModulationIntegrationTests modulationIntegrationTests;

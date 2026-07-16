#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters/ParameterIDs.h"

// Sanity-checks CPU cost at the new, higher polyphony (16 voices) with both
// oscillator slots active and maxed-out unison on each - the worst case for
// how much per-sample work Milestone 3 added. Not a precise benchmark (CI/dev
// machines vary), just a regression guard that rendering stays comfortably
// faster than real-time.
class PerformanceTests : public juce::UnitTest
{
public:
    PerformanceTests() : juce::UnitTest ("PluginProcessor CPU cost") {}

    void runTest() override
    {
        ClaudeVSTAudioProcessor processor;

        const double sampleRate = 44100.0;
        const int blockSize = 512;
        processor.setPlayConfigDetails (0, 2, sampleRate, blockSize);
        processor.prepareToPlay (sampleRate, blockSize);

        // Max out both oscillators' unison voice counts and turn Osc B on,
        // so every one of the 16 voices does its worst-case amount of
        // per-sample work (2 oscillator slots x 8 unison voices each).
        auto setParam = [&processor] (const char* id, float value)
        {
            if (auto* param = processor.apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 (value));
        };
        setParam (ParameterIDs::oscALevel, 1.0f);
        setParam (ParameterIDs::oscAUnisonVoices, 8.0f);
        setParam (ParameterIDs::oscBLevel, 1.0f);
        setParam (ParameterIDs::oscBUnisonVoices, 8.0f);

        beginTest ("16-voice, dual-osc, 8x unison playback renders faster than real-time");
        {
            juce::AudioBuffer<float> buffer (2, blockSize);
            juce::MidiBuffer midi;

            // Fill all 16 voices with distinct, overlapping notes.
            for (int n = 0; n < 16; ++n)
                midi.addEvent (juce::MidiMessage::noteOn (1, 40 + n, (juce::uint8) 100), 0);

            const double secondsToRender = 1.0;
            auto numBlocks = (int) (secondsToRender * sampleRate / blockSize);

            auto start = juce::Time::getMillisecondCounterHiRes();

            for (int block = 0; block < numBlocks; ++block)
            {
                buffer.clear();
                processor.processBlock (buffer, midi);
                midi.clear();
            }

            auto elapsedSeconds = (juce::Time::getMillisecondCounterHiRes() - start) / 1000.0;

            logMessage ("Rendered " + juce::String (secondsToRender) + "s of 16-voice audio in "
                        + juce::String (elapsedSeconds, 3) + "s ("
                        + juce::String (secondsToRender / juce::jmax (0.001, elapsedSeconds), 1) + "x real-time)");

            expect (elapsedSeconds < secondsToRender * 0.5);
        }
    }
};

static PerformanceTests performanceTests;

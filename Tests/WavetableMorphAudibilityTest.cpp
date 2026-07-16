#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters/ParameterIDs.h"
#include <cmath>

namespace
{
    float peakAbs (const juce::AudioBuffer<float>& buffer, int channel)
    {
        return buffer.getMagnitude (channel, 0, buffer.getNumSamples());
    }

    float meanAbsDifference (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int channel)
    {
        auto n = juce::jmin (a.getNumSamples(), b.getNumSamples());
        float sum = 0.0f;
        for (int i = 0; i < n; ++i)
            sum += std::abs (a.getSample (channel, i) - b.getSample (channel, i));
        return sum / (float) n;
    }

    juce::AudioBuffer<float> renderOscASteadyState (double sampleRate, int blockSize, int waveSelect, float filterCutoff)
    {
        ClaudeVSTAudioProcessor processor;
        processor.setPlayConfigDetails (0, 2, sampleRate, blockSize);
        processor.prepareToPlay (sampleRate, blockSize);

        auto setParam = [&processor] (const char* id, float value)
        {
            if (auto* param = processor.apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 (value));
        };

        // Isolate Osc A (Osc B off, no unison blur) so only the wave
        // selection differs between renders. Morph stays at 0 (pure
        // waveSelect, no blend toward the next frame).
        setParam (ParameterIDs::oscALevel, 1.0f);
        setParam (ParameterIDs::oscAUnisonVoices, 1.0f);
        setParam (ParameterIDs::oscAWaveSelect, (float) waveSelect);
        setParam (ParameterIDs::oscAMorph, 0.0f);
        setParam (ParameterIDs::oscBLevel, 0.0f);
        setParam (ParameterIDs::filterType, 0.0f); // SVF low-pass
        setParam (ParameterIDs::filterCutoff, filterCutoff);
        setParam (ParameterIDs::filterResonance, 0.1f);
        setParam (ParameterIDs::ampAttack, 0.001f);
        setParam (ParameterIDs::ampDecay, 0.001f);
        setParam (ParameterIDs::ampSustain, 1.0f);
        setParam (ParameterIDs::ampRelease, 0.5f);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110), 0); // C3, ~130.8Hz

        // Render past the attack into steady state, then capture one block.
        int blocksToRender = (int) (0.2 * sampleRate / blockSize) + 1;
        for (int b = 0; b < blocksToRender; ++b)
        {
            buffer.clear();
            processor.processBlock (buffer, midi);
            midi.clear();
        }

        buffer.clear();
        processor.processBlock (buffer, midi);
        return buffer;
    }
}

// Regression guard for a real bug found during manual testing: the Growl and
// Chaos wavetable frames' amplitude functions were also randomising/boosting
// the *fundamental* harmonic, which drowned out exactly the upper-harmonic
// content meant to make them sound distinct - and that distinguishing
// content lived mostly in harmonics high enough to be filtered away by any
// typical bass-preset cutoff (900Hz-2kHz), so switching waves barely changed
// the sound. Both are fixed now (fundamental always fixed at 1.0, character
// concentrated in low-mid harmonics that survive a bass filter) - this test
// proves picking a different wave stays clearly audible at realistic
// cutoffs, not just with the filter wide open.
//
// Uses Wave Select directly (not Morph) since that's what now picks the
// base frame - see WavetableOscillator::setMorphPosition.
class WavetableMorphAudibilityTests : public juce::UnitTest
{
public:
    WavetableMorphAudibilityTests() : juce::UnitTest ("Wavetable morph audibility") {}

    void runTest() override
    {
        const double sampleRate = 44100.0;
        const int blockSize = 512;

        // Cutoffs spanning "typical bass preset" (900Hz, matching Growl
        // Bass/Wobble Bass) up to wide open.
        for (float cutoff : { 900.0f, 2000.0f, 4000.0f, 19900.0f })
        {
            beginTest ("Wave selection is audible at filter cutoff " + juce::String (cutoff) + "Hz");

            auto sineBuffer  = renderOscASteadyState (sampleRate, blockSize, 0, cutoff); // Sine
            auto sawBuffer   = renderOscASteadyState (sampleRate, blockSize, 2, cutoff); // Saw
            auto growlBuffer = renderOscASteadyState (sampleRate, blockSize, 5, cutoff); // Growl
            auto chaosBuffer = renderOscASteadyState (sampleRate, blockSize, 6, cutoff); // Chaos

            expect (peakAbs (sineBuffer, 0) > 0.01f);
            expect (peakAbs (chaosBuffer, 0) > 0.01f);

            // Every non-sine wave must differ from the sine reference by a
            // clearly audible amount, not just a measurement-noise amount -
            // this threshold is well below every value observed after the
            // fix (0.08-0.24) but well above the pre-fix regression (0.02).
            constexpr float minAudibleDifference = 0.03f;

            expect (meanAbsDifference (sineBuffer, sawBuffer, 0) > minAudibleDifference,
                    "Saw vs Sine too similar at cutoff " + juce::String (cutoff));
            expect (meanAbsDifference (sineBuffer, growlBuffer, 0) > minAudibleDifference,
                    "Growl vs Sine too similar at cutoff " + juce::String (cutoff));
            expect (meanAbsDifference (sineBuffer, chaosBuffer, 0) > minAudibleDifference,
                    "Chaos vs Sine too similar at cutoff " + juce::String (cutoff));
        }
    }
};

static WavetableMorphAudibilityTests wavetableMorphAudibilityTests;

#include <juce_dsp/juce_dsp.h>
#include "DSP/Effects/ChorusEffect.h"
#include "DSP/Effects/DelayEffect.h"
#include "DSP/Effects/ReverbEffect.h"
#include "DSP/Effects/BitcrushEffect.h"
#include <cmath>

namespace
{
    juce::AudioBuffer<float> makeNoiseBuffer (int numChannels, int numSamples, int seed)
    {
        juce::AudioBuffer<float> buffer (numChannels, numSamples);
        juce::Random rng (seed);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
                data[i] = rng.nextFloat() * 2.0f - 1.0f;
        }
        return buffer;
    }

    bool isFiniteAndBounded (const juce::AudioBuffer<float>& buffer, float ceiling)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getReadPointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (data[i]) || std::abs (data[i]) > ceiling)
                    return false;
        }
        return true;
    }
}

class EffectsRackTests : public juce::UnitTest
{
public:
    EffectsRackTests() : juce::UnitTest ("Effects rack") {}

    void runTest() override
    {
        const double sampleRate = 44100.0;
        const int blockSize = 512;
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) blockSize, 2 };

        beginTest ("Chorus stays finite/bounded and measurably changes the signal when enabled");
        {
            ChorusEffect chorus;
            chorus.prepare (spec);
            chorus.reset();
            chorus.setEnabled (true);
            chorus.setRate (1.5f);
            chorus.setDepth (0.6f);
            chorus.setFeedback (0.3f);
            chorus.setMix (0.8f);

            auto original = makeNoiseBuffer (2, blockSize, 10);
            auto processed = original;

            for (int block = 0; block < 10; ++block)
                chorus.process (processed);

            expect (isFiniteAndBounded (processed, 10.0f));

            float diff = 0.0f;
            for (int i = 0; i < blockSize; ++i)
                diff += std::abs (processed.getSample (0, i) - original.getSample (0, i));
            expect (diff / (float) blockSize > 0.01f);
        }

        beginTest ("Disabled Chorus leaves the signal untouched");
        {
            ChorusEffect chorus;
            chorus.prepare (spec);
            chorus.reset();
            chorus.setEnabled (false);

            auto original = makeNoiseBuffer (2, blockSize, 11);
            auto processed = original;
            chorus.process (processed);

            for (int i = 0; i < blockSize; ++i)
                expectEquals (processed.getSample (0, i), original.getSample (0, i));
        }

        beginTest ("Delay produces an echo of an impulse at the expected time, and stays stable over many blocks");
        {
            DelayEffect delay;
            delay.prepare (spec);
            delay.reset();
            delay.setEnabled (true);
            delay.setTimeMs (100.0f);   // 100ms = 4410 samples at 44100Hz
            delay.setSync (false);
            delay.setFeedback (0.4f);
            delay.setPingPong (false);
            delay.setMix (1.0f);

            juce::AudioBuffer<float> buffer (2, blockSize);
            buffer.clear();
            buffer.setSample (0, 0, 1.0f);   // impulse in the first sample
            buffer.setSample (1, 0, 1.0f);

            int totalRendered = 0;
            int echoBlockIndex = -1, echoSampleIndex = -1;
            const int expectedEchoSample = (int) (0.1 * sampleRate);

            for (int block = 0; block < 20; ++block)
            {
                if (block > 0)
                    buffer.clear();

                delay.process (buffer);
                expect (isFiniteAndBounded (buffer, 20.0f));

                for (int i = 0; i < blockSize; ++i)
                {
                    if (std::abs (buffer.getSample (0, i)) > 0.3f && totalRendered + i > 10)
                    {
                        echoBlockIndex = block;
                        echoSampleIndex = totalRendered + i;
                        break;
                    }
                }
                if (echoBlockIndex >= 0)
                    break;

                totalRendered += blockSize;
            }

            expect (echoSampleIndex > 0);
            expectWithinAbsoluteError (echoSampleIndex, expectedEchoSample, 4);
        }

        beginTest ("Ping-pong delay crosses a left-only impulse's energy over to the right channel");
        {
            // With ping-pong's cross-feedback (feedLeft uses the *right*
            // line's tap and vice versa), a left-only impulse's first repeat
            // (one delay-time later) stays on the left - it's carried by the
            // direct, not-yet-crossed feedback path - but by the *second*
            // repeat (two delay-times later) the cross-feedback has carried
            // energy into the right line. Without ping-pong, a channel that
            // started completely silent (right, here) has no path to ever
            // become non-zero at all. That contrast - right channel reached
            // vs. never reached - is what actually distinguishes ping-pong
            // from a plain stereo delay, so that's what this test checks,
            // rather than asserting a specific repeat is "first".
            auto renderMaxRightEnergy = [&] (bool pingPong)
            {
                DelayEffect delay;
                delay.prepare (spec);
                delay.reset();
                delay.setEnabled (true);
                delay.setTimeMs (50.0f);
                delay.setSync (false);
                delay.setFeedback (0.5f);
                delay.setPingPong (pingPong);
                delay.setMix (1.0f);

                juce::AudioBuffer<float> buffer (2, blockSize);
                buffer.clear();
                buffer.setSample (0, 0, 1.0f);   // impulse on the LEFT channel only

                float maxRight = 0.0f;
                for (int block = 0; block < 10; ++block)
                {
                    if (block > 0)
                        buffer.clear();
                    delay.process (buffer);

                    for (int i = 0; i < blockSize; ++i)
                        maxRight = juce::jmax (maxRight, std::abs (buffer.getSample (1, i)));
                }
                return maxRight;
            };

            auto pingPongRightEnergy = renderMaxRightEnergy (true);
            auto plainRightEnergy = renderMaxRightEnergy (false);

            expect (pingPongRightEnergy > 0.05f);
            expectWithinAbsoluteError (plainRightEnergy, 0.0f, 1.0e-6f);
        }

        beginTest ("Reverb stays finite/bounded and adds energy after the direct signal (a tail)");
        {
            ReverbEffect reverb;
            reverb.prepare (spec);
            reverb.reset();
            reverb.setEnabled (true);
            reverb.setRoomSize (0.8f);
            reverb.setDamping (0.3f);
            reverb.setWidth (1.0f);
            reverb.setMix (1.0f);

            juce::AudioBuffer<float> buffer (2, blockSize);
            buffer.clear();
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            reverb.process (buffer);
            expect (isFiniteAndBounded (buffer, 20.0f));

            // Render several more (silent input) blocks - a real reverb tail
            // should still be producing audible output well after the
            // original impulse.
            float tailEnergy = 0.0f;
            for (int block = 0; block < 5; ++block)
            {
                buffer.clear();
                reverb.process (buffer);
                expect (isFiniteAndBounded (buffer, 20.0f));
                tailEnergy += buffer.getMagnitude (0, 0, blockSize);
            }

            expect (tailEnergy > 0.01f);
        }

        beginTest ("Bitcrush quantises to the requested bit depth");
        {
            BitcrushEffect bitcrush;
            bitcrush.prepare (spec);
            bitcrush.reset();
            bitcrush.setEnabled (true);
            bitcrush.setBitDepth (2.0f);       // only 4 levels total (2^(2-1)=2 -> +-2 levels)
            bitcrush.setRateReduction (1);
            bitcrush.setMix (1.0f);

            juce::AudioBuffer<float> buffer (2, blockSize);
            double phase = 0.0;
            const double angleDelta = juce::MathConstants<double>::twoPi * 300.0 / sampleRate;
            for (int i = 0; i < blockSize; ++i)
            {
                auto sample = (float) (0.9 * std::sin (phase));
                buffer.setSample (0, i, sample);
                buffer.setSample (1, i, sample);
                phase += angleDelta;
            }

            bitcrush.process (buffer);
            expect (isFiniteAndBounded (buffer, 2.0f));

            // At 2 bits (2 quantisation levels above zero), the output can
            // only take a small number of distinct values - collect the
            // unique values and confirm it's a small set, not a smooth curve.
            std::vector<float> uniqueValues;
            for (int i = 0; i < blockSize; ++i)
            {
                auto v = buffer.getSample (0, i);
                bool seen = false;
                for (auto existing : uniqueValues)
                    if (std::abs (existing - v) < 1.0e-6f)
                        { seen = true; break; }
                if (! seen)
                    uniqueValues.push_back (v);
            }
            expect (uniqueValues.size() < 10);
        }

        beginTest ("Bitcrush rate reduction holds a sample constant across the reduction factor");
        {
            BitcrushEffect bitcrush;
            bitcrush.prepare (spec);
            bitcrush.reset();
            bitcrush.setEnabled (true);
            bitcrush.setBitDepth (16.0f);
            bitcrush.setRateReduction (8);
            bitcrush.setMix (1.0f);

            auto buffer = makeNoiseBuffer (2, blockSize, 20);
            bitcrush.process (buffer);
            expect (isFiniteAndBounded (buffer, 2.0f));

            // Every run of 8 consecutive output samples (starting at a
            // reduction-factor boundary) should be constant.
            bool sawHeldRun = false;
            for (int i = 0; i + 7 < blockSize; i += 8)
            {
                auto first = buffer.getSample (0, i);
                bool allEqual = true;
                for (int j = 1; j < 8; ++j)
                    if (! juce::exactlyEqual (buffer.getSample (0, i + j), first))
                        allEqual = false;
                if (allEqual)
                    sawHeldRun = true;
            }
            expect (sawHeldRun);
        }

        beginTest ("Disabled effects all leave the signal untouched");
        {
            DelayEffect delay; delay.prepare (spec); delay.reset(); delay.setEnabled (false);
            ReverbEffect reverb; reverb.prepare (spec); reverb.reset(); reverb.setEnabled (false);
            BitcrushEffect bitcrush; bitcrush.prepare (spec); bitcrush.reset(); bitcrush.setEnabled (false);

            auto original = makeNoiseBuffer (2, blockSize, 30);

            auto a = original; delay.process (a);
            auto b = original; reverb.process (b);
            auto c = original; bitcrush.process (c);

            for (int i = 0; i < blockSize; ++i)
            {
                expectEquals (a.getSample (0, i), original.getSample (0, i));
                expectEquals (b.getSample (0, i), original.getSample (0, i));
                expectEquals (c.getSample (0, i), original.getSample (0, i));
            }
        }
    }
};

static EffectsRackTests effectsRackTests;

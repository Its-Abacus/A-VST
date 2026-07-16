#include <juce_core/juce_core.h>
#include "DSP/Modulation/LFO.h"

class LFOTests : public juce::UnitTest
{
public:
    LFOTests() : juce::UnitTest ("LFO") {}

    void runTest() override
    {
        const double sampleRate = 44100.0;

        beginTest ("Sine shape stays within [-1, 1] and completes a full cycle at its rate");
        {
            LFO lfo;
            lfo.setShape (LfoShape::sine);

            float minValue = 1.0f, maxValue = -1.0f;
            const double frequencyHz = 2.0;
            const int blockSize = 64;
            const int numBlocks = (int) (sampleRate / frequencyHz / blockSize) + 4; // a bit over one cycle

            for (int i = 0; i < numBlocks; ++i)
            {
                auto v = lfo.advanceAndGetValue (blockSize, sampleRate, frequencyHz);
                minValue = juce::jmin (minValue, v);
                maxValue = juce::jmax (maxValue, v);
                expect (v >= -1.0f && v <= 1.0f);
            }

            expect (maxValue > 0.9f);
            expect (minValue < -0.9f);
        }

        beginTest ("Square shape only ever returns +1 or -1");
        {
            LFO lfo;
            lfo.setShape (LfoShape::square);

            for (int i = 0; i < 200; ++i)
            {
                auto v = lfo.advanceAndGetValue (37, sampleRate, 5.0);
                expect (juce::exactlyEqual (v, 1.0f) || juce::exactlyEqual (v, -1.0f));
            }
        }

        beginTest ("Saw shape rises monotonically within a cycle then wraps");
        {
            LFO lfo;
            lfo.setShape (LfoShape::saw);

            auto previous = lfo.advanceAndGetValue (0, sampleRate, 1.0);
            int wraps = 0;

            for (int i = 0; i < 500; ++i)
            {
                auto v = lfo.advanceAndGetValue (100, sampleRate, 1.0);
                if (v < previous)
                    ++wraps;
                else
                    expect (v >= previous);
                previous = v;
            }

            expect (wraps > 0);
        }

        beginTest ("Random S&H holds a constant value between cycle wraps, then jumps");
        {
            LFO lfo;
            lfo.setShape (LfoShape::randomSampleHold);

            // Sub-cycle steps: value should not change within the same cycle.
            auto first = lfo.advanceAndGetValue (10, sampleRate, 1.0);
            auto second = lfo.advanceAndGetValue (10, sampleRate, 1.0);
            expectEquals (first, second);

            // Advancing a full cycle should (with overwhelming probability
            // for a real RNG, and deterministically for our fixed seed)
            // produce a different held value at least once over many cycles.
            bool sawChange = false;
            auto held = second;
            for (int i = 0; i < 20; ++i)
            {
                auto v = lfo.advanceAndGetValue ((int) sampleRate, sampleRate, 1.0); // one full second = one full cycle at 1Hz
                if (! juce::exactlyEqual (v, held))
                    sawChange = true;
                held = v;
            }
            expect (sawChange);
        }

        beginTest ("reset() returns phase to the start of the cycle");
        {
            LFO lfo;
            lfo.setShape (LfoShape::saw);
            lfo.advanceAndGetValue (5000, sampleRate, 3.0);
            lfo.reset();
            auto v = lfo.advanceAndGetValue (0, sampleRate, 3.0);
            expectWithinAbsoluteError (v, -1.0f, 1.0e-6f);
        }

        beginTest ("Two LFO instances with a fixed seed are deterministic");
        {
            LFO a, b;
            a.setShape (LfoShape::randomSampleHold);
            b.setShape (LfoShape::randomSampleHold);

            for (int i = 0; i < 10; ++i)
            {
                auto va = a.advanceAndGetValue ((int) sampleRate, sampleRate, 1.0);
                auto vb = b.advanceAndGetValue ((int) sampleRate, sampleRate, 1.0);
                expectEquals (va, vb);
            }
        }
    }
};

static LFOTests lfoTests;

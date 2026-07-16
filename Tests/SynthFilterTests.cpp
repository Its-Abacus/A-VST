#include <juce_dsp/juce_dsp.h>
#include "DSP/Filter/SynthFilter.h"
#include <cmath>

namespace
{
    const char* filterTypeName (FilterType type)
    {
        switch (type)
        {
            case FilterType::svfLowPass:  return "SVF Low-pass";
            case FilterType::svfHighPass: return "SVF High-pass";
            case FilterType::svfBandPass: return "SVF Band-pass";
            case FilterType::ladder:      return "Ladder";
            case FilterType::comb:        return "Comb";
            case FilterType::formant:     return "Formant";
            case FilterType::count:       break;
        }
        return "?";
    }
}

// Every filter type must stay numerically stable (no NaN/Inf, no runaway
// blow-up) across the full cutoff/resonance range, including the extremes
// where self-oscillation is expected (high resonance on Ladder/Comb) - a
// filter that's *loud* there is fine, one that's NaN or diverges to
// infinity is a real bug that would silence or corrupt a voice.
class SynthFilterTests : public juce::UnitTest
{
public:
    SynthFilterTests() : juce::UnitTest ("SynthFilter") {}

    void runTest() override
    {
        const double sampleRate = 44100.0;
        const int blockSize = 512;
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) blockSize, 2 };

        float cutoffs[] = { 20.0f, 100.0f, 1000.0f, 5000.0f, 15000.0f, 19999.0f };
        float resonances[] = { 0.1f, 1.0f, 5.0f, 10.0f, 20.0f };

        for (int typeIndex = 0; typeIndex < (int) FilterType::count; ++typeIndex)
        {
            auto type = (FilterType) typeIndex;

            beginTest (juce::String ("Stays finite and bounded across cutoff/resonance sweep: ") + filterTypeName (type));

            for (auto cutoff : cutoffs)
            {
                for (auto resonance : resonances)
                {
                    SynthFilter filter;
                    filter.prepare (spec);
                    filter.reset();
                    filter.setType (type);
                    filter.setCutoffFrequency (cutoff);
                    filter.setResonance (resonance);

                    juce::Random rng (1);
                    bool allFinite = true;
                    bool allBounded = true;

                    // A second of noisy excitation is a harder stability
                    // test than a pure tone - it hits every frequency at once.
                    for (int i = 0; i < (int) sampleRate; ++i)
                    {
                        float left = rng.nextFloat() * 2.0f - 1.0f;
                        float right = rng.nextFloat() * 2.0f - 1.0f;
                        filter.processStereoSample (left, right);

                        if (! std::isfinite (left) || ! std::isfinite (right))
                            allFinite = false;

                        if (std::abs (left) > 100.0f || std::abs (right) > 100.0f)
                            allBounded = false;
                    }

                    expect (allFinite, "NaN/Inf at cutoff=" + juce::String (cutoff) + " resonance=" + juce::String (resonance));
                    expect (allBounded, "Unbounded output at cutoff=" + juce::String (cutoff) + " resonance=" + juce::String (resonance));
                }
            }
        }

        beginTest ("SVF low-pass measurably attenuates a tone well above cutoff");
        {
            SynthFilter filter;
            filter.prepare (spec);
            filter.reset();
            filter.setType (FilterType::svfLowPass);
            filter.setCutoffFrequency (200.0f);
            filter.setResonance (0.7f);

            float maxAbs = 0.0f;
            double phase = 0.0;
            const double freq = 8000.0; // well above the 200Hz cutoff
            const double angleDelta = juce::MathConstants<double>::twoPi * freq / sampleRate;

            for (int i = 0; i < (int) sampleRate; ++i)
            {
                float sample = (float) std::sin (phase);
                phase += angleDelta;
                float left = sample, right = sample;
                filter.processStereoSample (left, right);
                if (i > (int) sampleRate / 2) // skip settling time
                    maxAbs = juce::jmax (maxAbs, std::abs (left));
            }

            expect (maxAbs < 0.1f);
        }

        beginTest ("Comb filter produces periodic ringing after an impulse (feedback resonance)");
        {
            SynthFilter filter;
            filter.prepare (spec);
            filter.reset();
            filter.setType (FilterType::comb);
            filter.setCutoffFrequency (500.0f);
            filter.setResonance (18.0f); // high feedback

            float left = 1.0f, right = 1.0f;
            filter.processStereoSample (left, right); // impulse

            float sumAbsTail = 0.0f;
            for (int i = 0; i < 4000; ++i)
            {
                left = 0.0f;
                right = 0.0f;
                filter.processStereoSample (left, right);
                sumAbsTail += std::abs (left);
            }

            // A comb filter with strong feedback should still be audibly
            // ringing thousands of samples after a single impulse; a plain
            // low-pass or a broken feedback path would have died out to
            // near-silence almost immediately.
            expect (sumAbsTail > 0.5f);
        }
    }
};

static SynthFilterTests synthFilterTests;

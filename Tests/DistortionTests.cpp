#include <juce_dsp/juce_dsp.h>
#include "DSP/Distortion/Distortion.h"
#include <cmath>

namespace
{
    const char* distortionTypeName (DistortionType type)
    {
        switch (type)
        {
            case DistortionType::off:       return "Off";
            case DistortionType::softClip:  return "Soft Clip";
            case DistortionType::hardClip:  return "Hard Clip";
            case DistortionType::wavefold:  return "Wavefold";
            case DistortionType::count:     break;
        }
        return "?";
    }
}

class DistortionTests : public juce::UnitTest
{
public:
    DistortionTests() : juce::UnitTest ("Distortion") {}

    void runTest() override
    {
        const double sampleRate = 44100.0;
        const int blockSize = 512;
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) blockSize, 2 };

        float drives[] = { 1.0f, 2.0f, 5.0f, 10.0f, 20.0f };
        float mixes[] = { 0.0f, 0.5f, 1.0f };

        for (int typeIndex = 0; typeIndex < (int) DistortionType::count; ++typeIndex)
        {
            auto type = (DistortionType) typeIndex;

            beginTest (juce::String ("Stays finite and bounded across drive/mix sweep: ") + distortionTypeName (type));

            for (auto drive : drives)
            {
                for (auto mix : mixes)
                {
                    Distortion distortion;
                    distortion.prepare (spec);
                    distortion.reset();
                    distortion.setType (type);
                    distortion.setDrive (drive);
                    distortion.setMix (mix);

                    juce::Random rng (1);
                    juce::AudioBuffer<float> buffer (2, blockSize);

                    bool allFinite = true;
                    bool allBounded = true;

                    // A few blocks of noisy excitation, feeding the same
                    // instance repeatedly like real playback would.
                    for (int block = 0; block < 20; ++block)
                    {
                        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        {
                            auto* data = buffer.getWritePointer (ch);
                            for (int i = 0; i < blockSize; ++i)
                                data[i] = rng.nextFloat() * 2.0f - 1.0f;
                        }

                        distortion.process (buffer);

                        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        {
                            auto* data = buffer.getReadPointer (ch);
                            for (int i = 0; i < blockSize; ++i)
                            {
                                if (! std::isfinite (data[i]))
                                    allFinite = false;
                                if (std::abs (data[i]) > 100.0f)
                                    allBounded = false;
                            }
                        }
                    }

                    expect (allFinite, "NaN/Inf at drive=" + juce::String (drive) + " mix=" + juce::String (mix));
                    expect (allBounded, "Unbounded output at drive=" + juce::String (drive) + " mix=" + juce::String (mix));
                }
            }
        }

        beginTest ("Off type leaves signal energy (roughly) unchanged");
        {
            // Uses a smooth low-frequency tone rather than white noise: the
            // oversampling stage's filters introduce a few samples of group
            // delay even when the nonlinearity is an identity function, so a
            // fast-changing/uncorrelated signal (noise) would show large
            // point-wise "differences" purely from that misalignment, not
            // from any actual processing inaccuracy. A slowly-varying tone
            // barely changes over a few samples, so comparing RMS energy
            // (which doesn't care about the small time shift) is the
            // meaningful, robust check here.
            Distortion distortion;
            distortion.prepare (spec);
            distortion.reset();
            distortion.setType (DistortionType::off);
            distortion.setDrive (10.0f);
            distortion.setMix (1.0f);

            juce::AudioBuffer<float> buffer (2, blockSize);
            double phase = 0.0;
            const double angleDelta = juce::MathConstants<double>::twoPi * 100.0 / sampleRate;
            for (int i = 0; i < blockSize; ++i)
            {
                auto sample = (float) (0.7 * std::sin (phase));
                buffer.setSample (0, i, sample);
                buffer.setSample (1, i, sample);
                phase += angleDelta;
            }

            auto originalRms = buffer.getRMSLevel (0, 0, blockSize);

            distortion.process (buffer);

            auto processedRms = buffer.getRMSLevel (0, 0, blockSize);
            expectWithinAbsoluteError (processedRms, originalRms, 0.05f);
        }

        beginTest ("Hard clip pins a driven signal right up against the +-1 ceiling");
        {
            Distortion distortion;
            distortion.prepare (spec);
            distortion.reset();
            distortion.setType (DistortionType::hardClip);
            distortion.setDrive (10.0f);
            distortion.setMix (1.0f);

            juce::AudioBuffer<float> buffer (2, blockSize);
            double phase = 0.0;
            const double angleDelta = juce::MathConstants<double>::twoPi * 200.0 / sampleRate;
            for (int i = 0; i < blockSize; ++i)
            {
                auto sample = (float) (0.8 * std::sin (phase));
                buffer.setSample (0, i, sample);
                buffer.setSample (1, i, sample);
                phase += angleDelta;
            }

            distortion.process (buffer);

            // Driving a 0.8-peak sine by 10x into a hard clipper must clamp
            // it right up against +-1 - the whole point of "hard clip".
            expect (buffer.getMagnitude (0, 0, blockSize) > 0.95f);
        }

        beginTest ("Latency is reported and stays constant regardless of type");
        {
            Distortion distortion;
            distortion.prepare (spec);

            auto offLatency = distortion.getLatencySamples();
            distortion.setType (DistortionType::wavefold);
            auto wavefoldLatency = distortion.getLatencySamples();

            expect (offLatency >= 0.0);
            expectWithinAbsoluteError (offLatency, wavefoldLatency, 1.0e-6);
        }
    }
};

static DistortionTests distortionTests;

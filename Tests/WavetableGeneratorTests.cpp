#include <juce_core/juce_core.h>
#include "DSP/Wavetable/WavetableGenerator.h"

class WavetableGeneratorTests : public juce::UnitTest
{
public:
    WavetableGeneratorTests() : juce::UnitTest ("WavetableGenerator") {}

    void runTest() override
    {
        auto tableSet = WavetableGenerator::generateAll();

        beginTest ("Generates every frame at every mip level");
        {
            expectEquals ((int) tableSet->tables.size(), WavetableGenerator::numFrames);
            for (auto& frame : tableSet->tables)
                expectEquals ((int) frame.size(), WavetableGenerator::numMipLevels);
        }

        beginTest ("Every table has no NaN/Inf and the correct guard-sample length");
        {
            for (auto& frame : tableSet->tables)
            {
                for (auto& table : frame)
                {
                    expectEquals (table.getNumSamples(), WavetableGenerator::tableSize + 1);

                    bool allFinite = true;
                    auto* samples = table.getReadPointer (0);
                    for (int i = 0; i < table.getNumSamples(); ++i)
                        if (! std::isfinite (samples[i]))
                            allFinite = false;
                    expect (allFinite);

                    expectWithinAbsoluteError (samples[WavetableGenerator::tableSize], samples[0], 1.0e-6f);
                }
            }
        }

        beginTest ("Reference mip (the one calibrating each frame's loudness) is peak-normalised close to 1.0");
        {
            // Frames are normalised against a musically-representative mid
            // mip level (not mip 0's 1024-harmonic table, which no note in
            // the practical playing range ever actually uses) - see
            // generateAll()'s comment for why.
            constexpr int referenceMip = 4;
            for (auto& frame : tableSet->tables)
            {
                auto magnitude = frame[(size_t) referenceMip].getMagnitude (0, 0, WavetableGenerator::tableSize);
                expectWithinAbsoluteError (magnitude, 1.0f, 0.05f);
            }
        }

        beginTest ("Harmonic caps halve per mip level down to 1");
        {
            int previousCap = WavetableGenerator::maxHarmonic * 2;
            for (int mip = 0; mip < WavetableGenerator::numMipLevels; ++mip)
            {
                auto cap = WavetableGenerator::harmonicCapForMip (mip);
                expect (cap < previousCap);
                expect (cap >= 1);
                previousCap = cap;
            }
            expectEquals (WavetableGenerator::harmonicCapForMip (WavetableGenerator::numMipLevels - 1), 1);
        }

        beginTest ("chooseMipIndex stays alias-free: harmonic cap * frequency never exceeds Nyquist");
        {
            const double sampleRate = 44100.0;
            double testFrequencies[] = { 20.0, 55.0, 220.0, 440.0, 1000.0, 4000.0, 10000.0, 18000.0 };

            for (auto freq : testFrequencies)
            {
                auto mip = WavetableGenerator::chooseMipIndex (freq, sampleRate);
                auto cap = WavetableGenerator::harmonicCapForMip (mip);
                expect ((double) cap * freq <= sampleRate / 2.0 + 1.0);
            }
        }

        beginTest ("chooseMipIndex picks the highest-fidelity safe mip (mip 0 for very low notes)");
        {
            expectEquals (WavetableGenerator::chooseMipIndex (20.0, 44100.0), 0);
        }
    }
};

static WavetableGeneratorTests wavetableGeneratorTests;

#include "WavetableGenerator.h"
#include <cmath>

namespace WavetableGenerator
{
    namespace
    {
        using AmplitudeFn = float (*) (int);

        // sum_{n=1}^{N} sin(n*theta)/n converges to a band-limited sawtooth
        // ramp - see Milestone 1's WavetableGenerator for the full aliasing
        // explanation this is generalising.
        float sineAmplitude (int n) noexcept     { return n == 1 ? 1.0f : 0.0f; }

        float triangleAmplitude (int n) noexcept
        {
            if (n % 2 == 0)
                return 0.0f;

            auto k = (n - 1) / 2;
            auto sign = (k % 2 == 0) ? 1.0f : -1.0f;
            return sign / (float) (n * n);
        }

        float sawAmplitude (int n) noexcept      { return 1.0f / (float) n; }

        float squareAmplitude (int n) noexcept
        {
            return (n % 2 != 0) ? 1.0f / (float) n : 0.0f;
        }

        float pulseAmplitude (int n) noexcept
        {
            constexpr float duty = 0.25f;
            return std::sin (juce::MathConstants<float>::pi * (float) n * duty) / (float) n;
        }

        // Hand-designed spectrum: a resonant bump centred on the 5th harmonic
        // (not higher) on top of the usual 1/n roll-off, aiming for the
        // vocal/growly quality common in dubstep-style wobble basses. Centring
        // the bump low is deliberate: a typical bass patch's filter cutoff
        // (roughly 900Hz-2kHz) only lets a handful of low harmonics through
        // on a bass-register note, so a bump parked at harmonic 10+ would be
        // filtered away before it's ever audible - putting the character in
        // harmonics 3-7 keeps it audible at realistic bass filter settings.
        // The fundamental (n=1) is deliberately left untouched - it's the
        // amplitude every other frame (sine/saw/triangle/square/pulse) is
        // itself normalised against, so boosting it here would just make the
        // frame louder/more sine-dominated rather than more "growly"; all
        // the character has to live in n>=2 to actually be audible as a
        // *different timbre* rather than a *different volume*.
        float growlAmplitude (int n) noexcept
        {
            if (n == 1)
                return 1.0f;

            auto d = ((float) n - 5.0f) / 2.0f;
            auto bump = 3.5f * std::exp (-0.5f * d * d);
            return (1.0f + bump) / (float) n;
        }

        // Deterministic pseudo-random per-harmonic amplitude (a fixed
        // function of n, not a stateful RNG) so every mip level of this frame
        // uses the exact same per-harmonic values, just truncated at a
        // different harmonic count - an inharmonic-sounding but still
        // perfectly periodic texture, useful as a morph target for
        // glitchy/unexpected pads and basses.
        //
        // The randomisation range (0.15x-1.6x the saw's 1/n amplitude, versus
        // a narrower 0.3x-1.0x previously) is deliberately wide so the
        // irregularity is audible even through a filter that only lets the
        // first handful of harmonics through - the same reasoning as growl's
        // low-harmonic bump above.
        float chaosAmplitude (int n) noexcept
        {
            if (n == 1)
                return 1.0f;

            auto x = std::sin ((float) n * 12.9898f) * 43758.5453f;
            auto frac = x - std::floor (x);
            return (1.0f / (float) n) * (0.15f + 1.45f * frac);
        }

        AmplitudeFn amplitudeFunctionFor (Frame frame) noexcept
        {
            switch (frame)
            {
                case Frame::sine:     return sineAmplitude;
                case Frame::triangle: return triangleAmplitude;
                case Frame::saw:      return sawAmplitude;
                case Frame::square:   return squareAmplitude;
                case Frame::pulse:    return pulseAmplitude;
                case Frame::growl:    return growlAmplitude;
                case Frame::chaos:    return chaosAmplitude;
                case Frame::count:    break;
            }

            jassertfalse;
            return sineAmplitude;
        }

        juce::AudioSampleBuffer synthesizeFrame (AmplitudeFn amplitudeFn, int harmonicCap, float gain)
        {
            juce::AudioSampleBuffer buffer (1, tableSize + 1);
            buffer.clear();

            auto* samples = buffer.getWritePointer (0);
            const auto angleDelta = juce::MathConstants<double>::twoPi / (double) tableSize;

            for (int harmonic = 1; harmonic <= harmonicCap; ++harmonic)
            {
                auto amp = (double) amplitudeFn (harmonic);
                if (amp == 0.0)
                    continue;

                auto angle = 0.0;
                for (int i = 0; i < tableSize; ++i)
                {
                    samples[i] += (float) (amp * std::sin (angle * (double) harmonic));
                    angle += angleDelta;
                }
            }

            buffer.applyGain (gain);

            // Guard sample duplicates index 0 for branch-free wraparound
            // interpolation in the oscillator.
            samples[tableSize] = samples[0];
            return buffer;
        }
    }

    int harmonicCapForMip (int mipIndex) noexcept
    {
        jassert (mipIndex >= 0 && mipIndex < numMipLevels);
        return juce::jmax (1, maxHarmonic >> mipIndex);
    }

    int chooseMipIndex (double frequencyHz, double sampleRate) noexcept
    {
        if (frequencyHz <= 0.0)
            return 0;

        auto maxSafeHarmonic = (int) std::floor (sampleRate / (2.0 * frequencyHz));

        for (int mip = 0; mip < numMipLevels; ++mip)
            if (harmonicCapForMip (mip) <= maxSafeHarmonic)
                return mip;

        return numMipLevels - 1;
    }

    std::shared_ptr<const MipmappedWavetable> generateAll()
    {
        auto result = std::make_shared<MipmappedWavetable>();
        result->tables.resize (numFrames);

        for (int frameIndex = 0; frameIndex < numFrames; ++frameIndex)
        {
            auto amplitudeFn = amplitudeFunctionFor ((Frame) frameIndex);

            // Normalise once, from a musically-representative mid mip level,
            // and reuse that same gain for every mip level of this frame.
            // Normalising each mip independently would make loudness jump as
            // the oscillator switches mips across the keyboard.
            //
            // The reference mip is deliberately NOT mip 0 (the full 1024-
            // harmonic table): that table is only ever selected for notes
            // below ~20Hz, well outside any practical playing range,  so
            // calibrating loudness against it makes every frame's *actually
            // audible* loudness inconsistent - a harmonic-rich frame (saw,
            // growl, chaos) loses more amplitude than a sparse one (sine)
            // when truncated down to the ~16-128 harmonics a real bass/mid
            // note actually uses, so the two ended up sounding unevenly
            // loud/quiet as well as differently-voiced. referenceMip lands
            // in that realistic range instead.
            constexpr int referenceMip = 4;   // harmonic cap 64 - covers ~130Hz-ish notes and up
            auto reference = synthesizeFrame (amplitudeFn, harmonicCapForMip (referenceMip), 1.0f);
            auto magnitude = reference.getMagnitude (0, 0, tableSize);
            auto gain = magnitude > 0.0f ? 1.0f / magnitude : 1.0f;

            auto& mips = result->tables[(size_t) frameIndex];
            mips.resize ((size_t) numMipLevels);

            for (int mip = 0; mip < numMipLevels; ++mip)
                mips[(size_t) mip] = synthesizeFrame (amplitudeFn, harmonicCapForMip (mip), gain);
        }

        return result;
    }
}

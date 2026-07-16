#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>
#include <vector>

// Builds a set of band-limited, mipmapped, multi-frame wavetables using
// additive synthesis - the same alias-avoidance technique Milestone 1 used
// for its single saw table, generalised two ways:
//
//  1. Multiple FRAMES: instead of one waveform, each table set holds several
//     named waveform shapes (see Frame below). An oscillator can crossfade
//     ("morph") between adjacent frames for movement/character beyond a
//     single static timbre.
//
//  2. Multiple MIP LEVELS per frame: a table built with harmonics safe for a
//     low note will alias when played back at a high note (the same
//     Nyquist-folding problem from Milestone 1, just revisited per-note
//     instead of once globally). Each frame is precomputed at several
//     harmonic-count "mip" levels; the oscillator picks the highest-fidelity
//     mip that's still alias-free for the note being played, the same idea
//     as mipmapped textures in graphics.
//
// Every harmonic amplitude is expressed as a closed-form function of the
// harmonic number, so every mip level is synthesised directly (no FFT round
// trip needed) - deterministic and simple to unit test.
namespace WavetableGenerator
{
    constexpr int tableSize = 2048;
    constexpr int maxHarmonic = tableSize / 2;   // Nyquist bin for this table length
    constexpr int numMipLevels = 11;              // harmonic caps: 1024, 512, ..., 1

    enum class Frame
    {
        sine,
        triangle,
        saw,
        square,
        pulse,
        growl,
        chaos,
        count
    };

    constexpr int numFrames = (int) Frame::count;

    // Harmonic cap for a given mip index: 1024 >> mipIndex, floored at 1.
    int harmonicCapForMip (int mipIndex) noexcept;

    // Picks the highest-fidelity mip level that stays alias-free for a note
    // at frequencyHz played back at the given sample rate.
    int chooseMipIndex (double frequencyHz, double sampleRate) noexcept;

    struct MipmappedWavetable
    {
        // tables[(int) frame][mipIndex] - each buffer is one channel of
        // tableSize + 1 samples (guard sample at the end duplicates index 0,
        // matching Milestone 1's oscillator wraparound convention).
        std::vector<std::vector<juce::AudioSampleBuffer>> tables;
    };

    // Generates every frame at every mip level. Called once at startup (not
    // on the audio thread) - the result is shared, read-only, across every
    // voice's oscillator.
    std::shared_ptr<const MipmappedWavetable> generateAll();
}

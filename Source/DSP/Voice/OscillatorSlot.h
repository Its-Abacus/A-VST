#pragma once

#include <array>
#include <vector>
#include "../Wavetable/WavetableOscillator.h"

// One oscillator "slot" as it appears in a Serum-style synth: a wavetable
// morph position, a stereo level/pan, a coarse/fine transpose, and up to
// maxUnisonVoices detuned+spread copies summed together for thickness
// ("unison"/supersaw-style stacking).
//
// Unison voices are spread symmetrically: voice i's detune and pan offset
// scale with its position from the centre, so the stack stays balanced
// around the slot's own pan/pitch regardless of how many voices are active.
// Level is compensated by 1/sqrt(N) - detuned unison voices are roughly
// uncorrelated, so that keeps perceived loudness ~constant as voice count
// changes (unlike 1/N, which would sum coherently-summed signals correctly
// but makes detuned stacks feel quieter than a single voice).
struct OscillatorSlotParams
{
    int waveSelect = 0;              // which base frame (0=Sine..6=Chaos, see WavetableGenerator::Frame)
    float morph = 0.0f;             // 0..1 - blends from waveSelect toward the *next* frame
    float level = 1.0f;             // 0..1
    float pan = 0.0f;                // -1..1
    int octave = 0;                  // -2..2
    int semitone = 0;                // -12..12
    float fineCents = 0.0f;          // -50..50
    int unisonVoices = 1;            // 1..OscillatorSlot::maxUnisonVoices
    float unisonDetuneCents = 0.0f;  // 0..50
    float unisonWidth = 0.0f;        // 0..1
};

class OscillatorSlot
{
public:
    static constexpr int maxUnisonVoices = 8;

    explicit OscillatorSlot (std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSet);

    void reset() noexcept;

    // Call once on note-on with the note's un-transposed frequency; cached so
    // setParams() can be re-applied later (e.g. mid-note automation) without
    // needing the frequency passed in again.
    void setBaseFrequency (float noteFrequencyHz, double sampleRate) noexcept;

    // Recomputes every unison voice's frequency/pan/gain from the slot
    // parameters. Called at block rate, same cadence as the filter/envelope
    // parameters elsewhere in the voice.
    void setParams (const OscillatorSlotParams& newParams) noexcept;

    // Advances every active unison oscillator by one sample and accumulates
    // its panned, level-compensated output into outLeft/outRight.
    void renderAdd (float& outLeft, float& outRight) noexcept;

private:
    std::vector<WavetableOscillator> oscillators;
    std::array<float, maxUnisonVoices> voiceGainLeft {};
    std::array<float, maxUnisonVoices> voiceGainRight {};
    int activeVoices = 1;

    float baseFrequencyHz = 440.0f;
    double currentSampleRate = 44100.0;
};

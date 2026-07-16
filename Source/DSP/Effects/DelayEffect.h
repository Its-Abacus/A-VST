#pragma once

#include <juce_dsp/juce_dsp.h>

// A stereo feedback delay (custom, not juce::dsp::DelayLine's own block
// process() - built directly on push/popSample so the feedback path and
// optional ping-pong cross-feed are straightforward to express). Time can be
// free-running (ms) or tempo-synced, using the same note-division convention
// as the LFOs (see LFO.h/SynthVoice's lfoFrequencyHz).
class DelayEffect
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset() noexcept;

    void setEnabled (bool shouldBeEnabled) noexcept;
    void setTimeMs (float ms) noexcept;
    void setSync (bool shouldSync) noexcept;
    void setSyncDivisionIndex (int index) noexcept;
    void setHostBpm (double bpm) noexcept;
    void setFeedback (float newFeedback) noexcept;
    void setPingPong (bool shouldPingPong) noexcept;
    void setMix (float newMix) noexcept;

    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    void updateDelayTime() noexcept;

    bool enabled = false;
    bool pingPong = false;
    float feedback = 0.3f;
    float mix = 0.3f;

    bool sync = false;
    int syncDivisionIndex = 2;
    float timeMs = 300.0f;
    double hostBpm = 120.0;
    double sampleRate = 44100.0;

    // 2 seconds at up to 192kHz, with margin - covers the full free-time
    // range (clamped to 1-2000ms, see updateDelayTime) at any realistic host
    // sample rate.
    static constexpr int maxDelaySamples = 400000;
    juce::dsp::DelayLine<float> delayLeft { maxDelaySamples };
    juce::dsp::DelayLine<float> delayRight { maxDelaySamples };
};

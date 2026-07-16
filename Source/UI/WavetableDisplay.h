#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <memory>
#include "../DSP/Wavetable/WavetableGenerator.h"

// Live 2D outline of the currently-selected/morphed wavetable frame - the
// single most recognisable Serum-style visual. Click it to pick the base
// waveform from a popup menu (bound to the oscillator's Wave Select
// parameter); the Morph knob then blends from that wave toward the next one
// in the list. Repaints on a timer so it tracks knob/automation changes live.
//
// Scope note: this reflects the raw morph *parameter* value, not the
// per-voice value after mod-matrix modulation is applied (that's computed
// deep inside SynthVoice, per voice, on the audio thread) - so a mod slot
// sweeping morph during playback won't animate this display. Wiring that up
// would need exposing modulated state across the audio/UI thread boundary,
// which isn't done here.
class WavetableDisplay : public juce::Component,
                          private juce::Timer
{
public:
    WavetableDisplay (juce::AudioProcessorValueTreeState& stateToUse,
                       std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSetToUse,
                       juce::String waveSelectParamId, juce::String morphParamId);
    ~WavetableDisplay() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void showWaveMenu();

    juce::AudioProcessorValueTreeState& state;
    std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSet;
    juce::String waveSelectParamId, morphParamId;
    int lastDrawnWave = -1;
    float lastDrawnMorph = -1.0f;
};

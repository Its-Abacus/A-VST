#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "OscillatorSlot.h"
#include "../Filter/SynthFilter.h"
#include "../Modulation/LFO.h"
#include "../Modulation/ModulationMatrix.h"
#include "SynthSound.h"

class SynthVoice : public juce::SynthesiserVoice
{
public:
    SynthVoice (std::shared_ptr<const WavetableGenerator::MipmappedWavetable> waveTableSet,
                juce::AudioProcessorValueTreeState& stateToUse,
                const CustomLfoShape& customLfo1ShapeToUse, const CustomLfoShape& customLfo2ShapeToUse);

    bool canPlaySound (juce::SynthesiserSound* sound) override;

    void startNote (int midiNoteNumber, float velocity,
                     juce::SynthesiserSound* sound, int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;

    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int controllerNumber, int newControllerValue) override;

    void prepare (const juce::dsp::ProcessSpec& spec);

    // Pushed once per processBlock from PluginProcessor (reads the host
    // playhead, which only PluginProcessor has access to) - used for
    // tempo-synced LFO rates.
    void setHostBpm (double bpm) noexcept { hostBpm = bpm; }

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                           int startSample, int numSamples) override;

private:
    void updateParametersFromState (int numSamples);
    float getModulatedParam (const char* id, const std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots>& slots,
                              const ModulationMatrix::SourceValues& sources) const;
    double lfoFrequencyHz (bool sync, int syncDivisionIndex, float freeRateHz) const noexcept;

    OscillatorSlot oscA, oscB;
    SynthFilter filter;
    juce::ADSR adsr;
    juce::ADSR modEnv;
    LFO lfo1, lfo2;
    juce::AudioProcessorValueTreeState& state;

    double currentSampleRate = 44100.0;
    double hostBpm = 120.0;
    float noteGain = 0.0f;
};

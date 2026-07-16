#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include "DSP/Wavetable/WavetableGenerator.h"
#include "DSP/Distortion/Distortion.h"
#include "DSP/Effects/ChorusEffect.h"
#include "DSP/Effects/DelayEffect.h"
#include "DSP/Effects/ReverbEffect.h"
#include "DSP/Effects/BitcrushEffect.h"
#include "DSP/Modulation/CustomLfoShape.h"

class ClaudeVSTAudioProcessor : public juce::AudioProcessor
{
public:
    ClaudeVSTAudioProcessor();
    ~ClaudeVSTAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Shared with the editor's computer-keyboard-typing and on-screen piano
    // widgets: MidiKeyboardState is JUCE's standard tool for handing note
    // on/off events from the message thread (where key presses/clicks
    // happen) across to the audio thread safely - see processBlock.
    juce::MidiKeyboardState keyboardState;

    // Shared, user-drawable LFO shapes (see CustomLfoShape) - one per LFO
    // slot, read by every voice's LFO of that slot and written to directly
    // by the editor's LFO shape-drawing UI. Public for the same reason as
    // keyboardState: both the UI and the audio-thread voices need direct
    // access, and the data itself (atomics) is already thread-safe.
    CustomLfoShape customLfo1Shape, customLfo2Shape;

    // Read-only access for the editor's WavetableDisplay - the wavetable
    // data is generated once at construction and never mutated, so sharing
    // the same immutable buffers with the UI thread is safe without locks.
    std::shared_ptr<const WavetableGenerator::MipmappedWavetable> getWaveTableSet() const noexcept { return waveTableSet; }

    // User (custom) presets, layered on top of the fixed factory bank so
    // getNumPrograms/getProgramName/setCurrentProgram cover both - see
    // Presets::getFactoryPresets() for the factory half of the index range.
    static juce::File getUserPresetsDirectory();
    const std::vector<juce::String>& getUserPresetNames() const noexcept { return userPresetNames; }
    int getNumFactoryPresets() const noexcept;

    // Writes the current parameter state to a new .xml file in
    // getUserPresetsDirectory(), refreshes the user preset list, and selects
    // it as the current program.
    void savePresetAs (const juce::String& name);

    // Rolls a fresh random value for every parameter (oscillators, filter,
    // envelopes, LFOs, mod matrix, effects) - a "surprise me" action rather
    // than a static preset, so calling it again always gives a different
    // result. A few light, deliberate biases keep results generally usable
    // rather than literally uniform-random on every parameter - see the
    // .cpp for specifics (e.g. oscillator levels stay audible, LFOs never
    // land on the user's drawn Custom shape, effects aren't all on at once).
    void randomizeAllParameters();

private:
    static constexpr int numVoices = 16;

    std::shared_ptr<const WavetableGenerator::MipmappedWavetable> waveTableSet;
    juce::Synthesiser synth;

    // Master-bus stages, applied once after voices are summed, in order:
    // Distortion -> Chorus -> Delay -> Reverb -> Bitcrush.
    Distortion distortion;
    ChorusEffect chorus;
    DelayEffect delay;
    ReverbEffect reverb;
    BitcrushEffect bitcrush;

    int currentProgramIndex = 0;

    // Parallel to each other: userPresetFiles[i] is the .xml backing
    // userPresetNames[i]. Rebuilt by refreshUserPresets().
    std::vector<juce::File> userPresetFiles;
    std::vector<juce::String> userPresetNames;
    void refreshUserPresets();

    // The two CustomLfoShape tables aren't APVTS parameters (they're not
    // meaningful to automate point-by-point), so they ride along as two
    // extra properties on the APVTS state ValueTree instead - this is what
    // getStateInformation/setStateInformation and the user-preset save/load
    // path (savePresetAs/setCurrentProgram) all serialize, so writing the
    // properties there covers every save/load route through one place.
    void writeCustomLfoShapesToState (juce::ValueTree& stateToWrite) const;
    void readCustomLfoShapesFromState();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClaudeVSTAudioProcessor)
};

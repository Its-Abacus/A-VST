#include "SynthVoice.h"
#include "../../Parameters/ParameterIDs.h"
#include <cmath>

namespace
{
    // Beats-per-cycle for each LFO sync division choice, in the same order
    // as ParameterLayout's "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" list.
    constexpr float syncDivisionBeats[] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f };
}

SynthVoice::SynthVoice (std::shared_ptr<const WavetableGenerator::MipmappedWavetable> waveTableSet,
                         juce::AudioProcessorValueTreeState& stateToUse,
                         const CustomLfoShape& customLfo1ShapeToUse, const CustomLfoShape& customLfo2ShapeToUse)
    : oscA (waveTableSet), oscB (std::move (waveTableSet)), state (stateToUse)
{
    lfo1.setCustomShapeSource (&customLfo1ShapeToUse);
    lfo2.setCustomShapeSource (&customLfo2ShapeToUse);
}

bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*> (sound) != nullptr;
}

void SynthVoice::startNote (int midiNoteNumber, float velocity,
                             juce::SynthesiserSound*, int /*currentPitchWheelPosition*/)
{
    oscA.reset();
    oscB.reset();
    filter.reset();

    if (state.getRawParameterValue (ParameterIDs::lfo1Retrig)->load() > 0.5f)
        lfo1.reset();
    if (state.getRawParameterValue (ParameterIDs::lfo2Retrig)->load() > 0.5f)
        lfo2.reset();

    auto frequencyHz = (float) juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
    oscA.setBaseFrequency (frequencyHz, currentSampleRate);
    oscB.setBaseFrequency (frequencyHz, currentSampleRate);

    noteGain = velocity;

    updateParametersFromState (0);
    adsr.noteOn();
    modEnv.noteOn();
}

void SynthVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();
        modEnv.noteOff();
    }
    else
    {
        clearCurrentNote();
        adsr.reset();
        modEnv.reset();
    }
}

void SynthVoice::pitchWheelMoved (int /*newPitchWheelValue*/) {}
void SynthVoice::controllerMoved (int /*controllerNumber*/, int /*newControllerValue*/) {}

void SynthVoice::prepare (const juce::dsp::ProcessSpec& spec)
{
    currentSampleRate = spec.sampleRate;
    filter.prepare (spec);
    adsr.setSampleRate (spec.sampleRate);
    modEnv.setSampleRate (spec.sampleRate);
}

double SynthVoice::lfoFrequencyHz (bool sync, int syncDivisionIndex, float freeRateHz) const noexcept
{
    if (! sync)
        return (double) freeRateHz;

    auto index = juce::jlimit (0, (int) (sizeof (syncDivisionBeats) / sizeof (float)) - 1, syncDivisionIndex);
    auto beatsPerCycle = (double) syncDivisionBeats[index];
    return (hostBpm / 60.0) / beatsPerCycle;
}

float SynthVoice::getModulatedParam (const char* id, const std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots>& slots,
                                      const ModulationMatrix::SourceValues& sources) const
{
    auto raw = state.getRawParameterValue (id)->load();
    auto* param = state.getParameter (id);
    return ModulationMatrix::apply (id, param, raw, slots, sources);
}

void SynthVoice::updateParametersFromState (int numSamples)
{
    auto getParam = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };

    // --- Modulation sources ---------------------------------------------
    lfo1.setShape ((LfoShape) juce::jlimit (0, (int) LfoShape::count - 1, (int) std::lround (getParam (ParameterIDs::lfo1Shape))));
    auto lfo1Freq = lfoFrequencyHz (getParam (ParameterIDs::lfo1Sync) > 0.5f,
                                     (int) std::lround (getParam (ParameterIDs::lfo1SyncDivision)),
                                     getParam (ParameterIDs::lfo1Rate));
    auto lfo1Value = lfo1.advanceAndGetValue (numSamples, currentSampleRate, lfo1Freq);

    lfo2.setShape ((LfoShape) juce::jlimit (0, (int) LfoShape::count - 1, (int) std::lround (getParam (ParameterIDs::lfo2Shape))));
    auto lfo2Freq = lfoFrequencyHz (getParam (ParameterIDs::lfo2Sync) > 0.5f,
                                     (int) std::lround (getParam (ParameterIDs::lfo2SyncDivision)),
                                     getParam (ParameterIDs::lfo2Rate));
    auto lfo2Value = lfo2.advanceAndGetValue (numSamples, currentSampleRate, lfo2Freq);

    juce::ADSR::Parameters modEnvParams;
    modEnvParams.attack  = getParam (ParameterIDs::modEnvAttack);
    modEnvParams.decay   = getParam (ParameterIDs::modEnvDecay);
    modEnvParams.sustain = getParam (ParameterIDs::modEnvSustain);
    modEnvParams.release = getParam (ParameterIDs::modEnvRelease);
    modEnv.setParameters (modEnvParams);

    float modEnvValue = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        modEnvValue = modEnv.getNextSample();

    ModulationMatrix::SourceValues sources;
    sources.lfo1 = lfo1Value;
    sources.lfo2 = lfo2Value;
    sources.modEnv = modEnvValue;
    sources.macro1 = getParam (ParameterIDs::macro1);
    sources.macro2 = getParam (ParameterIDs::macro2);

    std::array<ModulationMatrix::Slot, ModulationMatrix::numSlots> slots;
    slots[0] = { (int) std::lround (getParam (ParameterIDs::modSlot1Source)), (int) std::lround (getParam (ParameterIDs::modSlot1Dest)), getParam (ParameterIDs::modSlot1Depth) };
    slots[1] = { (int) std::lround (getParam (ParameterIDs::modSlot2Source)), (int) std::lround (getParam (ParameterIDs::modSlot2Dest)), getParam (ParameterIDs::modSlot2Depth) };
    slots[2] = { (int) std::lround (getParam (ParameterIDs::modSlot3Source)), (int) std::lround (getParam (ParameterIDs::modSlot3Dest)), getParam (ParameterIDs::modSlot3Depth) };
    slots[3] = { (int) std::lround (getParam (ParameterIDs::modSlot4Source)), (int) std::lround (getParam (ParameterIDs::modSlot4Dest)), getParam (ParameterIDs::modSlot4Depth) };

    auto getModParam = [this, &slots, &sources] (const char* id) { return getModulatedParam (id, slots, sources); };

    // --- Oscillators, filter, amp envelope (all modulatable) ------------
    // Wave Select is a discrete choice like filter type - deliberately read
    // directly (getParam), not through the mod matrix; Morph (which *is*
    // modulatable) blends from whichever wave is selected toward the next.
    auto readOscParams = [&getParam, &getModParam] (const char* waveSelectId, const char* morphId, const char* levelId, const char* panId,
                                                      const char* octaveId, const char* semitoneId, const char* fineId,
                                                      const char* unisonVoicesId, const char* unisonDetuneId, const char* unisonWidthId)
    {
        OscillatorSlotParams p;
        p.waveSelect        = (int) std::lround (getParam (waveSelectId));
        p.morph             = getModParam (morphId);
        p.level             = getModParam (levelId);
        p.pan               = getModParam (panId);
        p.octave            = (int) std::lround (getModParam (octaveId));
        p.semitone          = (int) std::lround (getModParam (semitoneId));
        p.fineCents         = getModParam (fineId);
        p.unisonVoices      = (int) std::lround (getModParam (unisonVoicesId));
        p.unisonDetuneCents = getModParam (unisonDetuneId);
        p.unisonWidth       = getModParam (unisonWidthId);
        return p;
    };

    oscA.setParams (readOscParams (ParameterIDs::oscAWaveSelect, ParameterIDs::oscAMorph, ParameterIDs::oscALevel, ParameterIDs::oscAPan,
                                    ParameterIDs::oscAOctave, ParameterIDs::oscASemitone, ParameterIDs::oscAFine,
                                    ParameterIDs::oscAUnisonVoices, ParameterIDs::oscAUnisonDetune, ParameterIDs::oscAUnisonWidth));

    oscB.setParams (readOscParams (ParameterIDs::oscBWaveSelect, ParameterIDs::oscBMorph, ParameterIDs::oscBLevel, ParameterIDs::oscBPan,
                                    ParameterIDs::oscBOctave, ParameterIDs::oscBSemitone, ParameterIDs::oscBFine,
                                    ParameterIDs::oscBUnisonVoices, ParameterIDs::oscBUnisonDetune, ParameterIDs::oscBUnisonWidth));

    // Filter type is a discrete algorithm choice, not something meaningful
    // to sweep continuously - deliberately read directly (getParam), not
    // through the mod matrix.
    filter.setType ((FilterType) juce::jlimit (0, (int) FilterType::count - 1, (int) std::lround (getParam (ParameterIDs::filterType))));
    filter.setCutoffFrequency (getModParam (ParameterIDs::filterCutoff));
    filter.setResonance (getModParam (ParameterIDs::filterResonance));

    juce::ADSR::Parameters ampParams;
    ampParams.attack  = getModParam (ParameterIDs::ampAttack);
    ampParams.decay   = getModParam (ParameterIDs::ampDecay);
    ampParams.sustain = getModParam (ParameterIDs::ampSustain);
    ampParams.release = getModParam (ParameterIDs::ampRelease);
    adsr.setParameters (ampParams);
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (! isVoiceActive())
        return;

    updateParametersFromState (numSamples);

    auto numChannels = outputBuffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        float left = 0.0f, right = 0.0f;
        oscA.renderAdd (left, right);
        oscB.renderAdd (left, right);

        // The filter always keeps two independent internal channels of state
        // (prepared with numChannels=2 regardless of the output bus layout,
        // see PluginProcessor::prepareToPlay) - the output bus's channel
        // count only affects how left/right get written below.
        filter.processStereoSample (left, right);

        auto envelopeValue = adsr.getNextSample();
        left  *= envelopeValue * noteGain;
        right *= envelopeValue * noteGain;

        if (numChannels >= 2)
        {
            outputBuffer.addSample (0, startSample + i, left);
            outputBuffer.addSample (1, startSample + i, right);
        }
        else if (numChannels == 1)
        {
            outputBuffer.addSample (0, startSample + i, 0.5f * (left + right));
        }

        if (! adsr.isActive())
        {
            clearCurrentNote();
            break;
        }
    }
}

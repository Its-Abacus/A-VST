#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters/ParameterLayout.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/Presets.h"
#include "DSP/Voice/SynthSound.h"
#include "DSP/Voice/SynthVoice.h"
#include "DSP/Modulation/LFO.h"
#include <algorithm>
#include <cmath>

ClaudeVSTAudioProcessor::ClaudeVSTAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", ParameterLayout::create()),
      waveTableSet (WavetableGenerator::generateAll())
{
    synth.clearVoices();
    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new SynthVoice (waveTableSet, apvts, customLfo1Shape, customLfo2Shape));

    synth.clearSounds();
    synth.addSound (new SynthSound());

    refreshUserPresets();
    setCurrentProgram (0);
}

void ClaudeVSTAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    // numChannels=2: every voice's filter keeps independent left/right state
    // internally regardless of the actual output bus layout (see
    // SynthVoice::renderNextBlock).
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->prepare (spec);

    distortion.prepare (spec);
    chorus.prepare (spec);
    delay.prepare (spec);
    reverb.prepare (spec);
    bitcrush.prepare (spec);
    setLatencySamples ((int) std::ceil (distortion.getLatencySamples()));
}

void ClaudeVSTAudioProcessor::releaseResources() {}

bool ClaudeVSTAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ClaudeVSTAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Merges any pending note on/off events from the computer-keyboard-typing
    // and on-screen piano widgets (set from the message thread) into this
    // block's MIDI stream, alongside whatever the host/MIDI input sent.
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    // Host tempo for LFO sync - Standalone (and hosts that don't expose a
    // playhead/tempo) fall back to a sensible default of 120 BPM.
    double bpm = 120.0;
    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
            if (auto hostBpm = position->getBpm())
                bpm = *hostBpm;

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->setHostBpm (bpm);

    synth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());

    // Master-bus waveshaper, applied once to the summed signal - see
    // Distortion.h for why this isn't per-voice.
    distortion.setType ((DistortionType) juce::jlimit (0, (int) DistortionType::count - 1,
                         (int) std::lround (apvts.getRawParameterValue (ParameterIDs::distortionType)->load())));
    distortion.setDrive (apvts.getRawParameterValue (ParameterIDs::distortionDrive)->load());
    distortion.setMix (apvts.getRawParameterValue (ParameterIDs::distortionMix)->load());
    distortion.process (buffer);

    // Effects rack, applied in a fixed order: Chorus -> Delay -> Reverb ->
    // Bitcrush. Each stage no-ops internally when its own Enable toggle is
    // off, so reading/pushing all these parameters every block is cheap
    // regardless of how many are actually engaged.
    auto getParam = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    chorus.setEnabled (getParam (ParameterIDs::chorusEnable) > 0.5f);
    chorus.setRate (getParam (ParameterIDs::chorusRate));
    chorus.setDepth (getParam (ParameterIDs::chorusDepth));
    chorus.setFeedback (getParam (ParameterIDs::chorusFeedback));
    chorus.setMix (getParam (ParameterIDs::chorusMix));
    chorus.process (buffer);

    delay.setEnabled (getParam (ParameterIDs::delayEnable) > 0.5f);
    delay.setTimeMs (getParam (ParameterIDs::delayTime));
    delay.setSync (getParam (ParameterIDs::delaySync) > 0.5f);
    delay.setSyncDivisionIndex ((int) std::lround (getParam (ParameterIDs::delaySyncDivision)));
    delay.setHostBpm (bpm);
    delay.setFeedback (getParam (ParameterIDs::delayFeedback));
    delay.setPingPong (getParam (ParameterIDs::delayPingPong) > 0.5f);
    delay.setMix (getParam (ParameterIDs::delayMix));
    delay.process (buffer);

    reverb.setEnabled (getParam (ParameterIDs::reverbEnable) > 0.5f);
    reverb.setRoomSize (getParam (ParameterIDs::reverbRoomSize));
    reverb.setDamping (getParam (ParameterIDs::reverbDamping));
    reverb.setWidth (getParam (ParameterIDs::reverbWidth));
    reverb.setMix (getParam (ParameterIDs::reverbMix));
    reverb.process (buffer);

    bitcrush.setEnabled (getParam (ParameterIDs::bitcrushEnable) > 0.5f);
    bitcrush.setBitDepth (getParam (ParameterIDs::bitcrushDepth));
    bitcrush.setRateReduction ((int) std::lround (getParam (ParameterIDs::bitcrushRateReduction)));
    bitcrush.setMix (getParam (ParameterIDs::bitcrushMix));
    bitcrush.process (buffer);
}

juce::AudioProcessorEditor* ClaudeVSTAudioProcessor::createEditor()
{
    return new ClaudeVSTAudioProcessorEditor (*this);
}

bool ClaudeVSTAudioProcessor::hasEditor() const { return true; }

const juce::String ClaudeVSTAudioProcessor::getName() const { return JucePlugin_Name; }

bool ClaudeVSTAudioProcessor::acceptsMidi() const { return true; }
bool ClaudeVSTAudioProcessor::producesMidi() const { return false; }
bool ClaudeVSTAudioProcessor::isMidiEffect() const { return false; }
double ClaudeVSTAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int ClaudeVSTAudioProcessor::getNumPrograms() { return (int) Presets::getFactoryPresets().size() + (int) userPresetNames.size(); }
int ClaudeVSTAudioProcessor::getCurrentProgram() { return currentProgramIndex; }
int ClaudeVSTAudioProcessor::getNumFactoryPresets() const noexcept { return (int) Presets::getFactoryPresets().size(); }

void ClaudeVSTAudioProcessor::setCurrentProgram (int index)
{
    const auto& presets = Presets::getFactoryPresets();

    // Indices >= the factory count select a user preset instead: load its
    // saved XML state directly, the same mechanism setStateInformation uses.
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
    {
        auto userIndex = index - (int) presets.size();
        if (! juce::isPositiveAndBelow (userIndex, (int) userPresetFiles.size()))
            return;

        std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (userPresetFiles[(size_t) userIndex]));
        if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            readCustomLfoShapesFromState();
            currentProgramIndex = index;
        }
        return;
    }

    currentProgramIndex = index;
    const auto& preset = presets[(size_t) index];

    auto setParam = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    auto setOscParams = [&setParam] (const Presets::OscPreset& osc,
                                      const char* waveSelectId, const char* morphId, const char* levelId, const char* panId,
                                      const char* octaveId, const char* semitoneId, const char* fineId,
                                      const char* unisonVoicesId, const char* unisonDetuneId, const char* unisonWidthId)
    {
        setParam (waveSelectId,       (float) osc.waveSelect);
        setParam (morphId,            osc.morph);
        setParam (levelId,            osc.level);
        setParam (panId,              osc.pan);
        setParam (octaveId,           osc.octave);
        setParam (semitoneId,         osc.semitone);
        setParam (fineId,             osc.fineCents);
        setParam (unisonVoicesId,     osc.unisonVoices);
        setParam (unisonDetuneId,     osc.unisonDetuneCents);
        setParam (unisonWidthId,      osc.unisonWidth);
    };

    setOscParams (preset.oscA,
        ParameterIDs::oscAWaveSelect, ParameterIDs::oscAMorph, ParameterIDs::oscALevel, ParameterIDs::oscAPan,
        ParameterIDs::oscAOctave, ParameterIDs::oscASemitone, ParameterIDs::oscAFine,
        ParameterIDs::oscAUnisonVoices, ParameterIDs::oscAUnisonDetune, ParameterIDs::oscAUnisonWidth);

    setOscParams (preset.oscB,
        ParameterIDs::oscBWaveSelect, ParameterIDs::oscBMorph, ParameterIDs::oscBLevel, ParameterIDs::oscBPan,
        ParameterIDs::oscBOctave, ParameterIDs::oscBSemitone, ParameterIDs::oscBFine,
        ParameterIDs::oscBUnisonVoices, ParameterIDs::oscBUnisonDetune, ParameterIDs::oscBUnisonWidth);

    setParam (ParameterIDs::filterType,      (float) preset.filterType);
    setParam (ParameterIDs::filterCutoff,    preset.filterCutoff);
    setParam (ParameterIDs::filterResonance, preset.filterResonance);
    setParam (ParameterIDs::ampAttack,       preset.ampAttack);
    setParam (ParameterIDs::ampDecay,        preset.ampDecay);
    setParam (ParameterIDs::ampSustain,      preset.ampSustain);
    setParam (ParameterIDs::ampRelease,      preset.ampRelease);

    auto setLfoParams = [&setParam] (const Presets::LfoPreset& lfo,
                                      const char* rateId, const char* syncId, const char* syncDivisionId,
                                      const char* shapeId, const char* retrigId)
    {
        setParam (rateId,         lfo.rate);
        setParam (syncId,         lfo.sync ? 1.0f : 0.0f);
        setParam (syncDivisionId, (float) lfo.syncDivisionIndex);
        setParam (shapeId,        (float) lfo.shapeIndex);
        setParam (retrigId,       lfo.retrig ? 1.0f : 0.0f);
    };

    setLfoParams (preset.lfo1, ParameterIDs::lfo1Rate, ParameterIDs::lfo1Sync, ParameterIDs::lfo1SyncDivision,
                  ParameterIDs::lfo1Shape, ParameterIDs::lfo1Retrig);
    setLfoParams (preset.lfo2, ParameterIDs::lfo2Rate, ParameterIDs::lfo2Sync, ParameterIDs::lfo2SyncDivision,
                  ParameterIDs::lfo2Shape, ParameterIDs::lfo2Retrig);

    setParam (ParameterIDs::modEnvAttack,  preset.modEnv.attack);
    setParam (ParameterIDs::modEnvDecay,   preset.modEnv.decay);
    setParam (ParameterIDs::modEnvSustain, preset.modEnv.sustain);
    setParam (ParameterIDs::modEnvRelease, preset.modEnv.release);

    setParam (ParameterIDs::macro1, preset.macro1);
    setParam (ParameterIDs::macro2, preset.macro2);

    const char* slotSourceIds[] = { ParameterIDs::modSlot1Source, ParameterIDs::modSlot2Source, ParameterIDs::modSlot3Source, ParameterIDs::modSlot4Source };
    const char* slotDestIds[]   = { ParameterIDs::modSlot1Dest,   ParameterIDs::modSlot2Dest,   ParameterIDs::modSlot3Dest,   ParameterIDs::modSlot4Dest };
    const char* slotDepthIds[]  = { ParameterIDs::modSlot1Depth,  ParameterIDs::modSlot2Depth,  ParameterIDs::modSlot3Depth,  ParameterIDs::modSlot4Depth };

    for (size_t i = 0; i < preset.modSlots.size(); ++i)
    {
        setParam (slotSourceIds[i], (float) preset.modSlots[i].sourceIndex);
        setParam (slotDestIds[i],   (float) preset.modSlots[i].destIndex);
        setParam (slotDepthIds[i], preset.modSlots[i].depth);
    }

    setParam (ParameterIDs::distortionType,  (float) preset.distortionType);
    setParam (ParameterIDs::distortionDrive, preset.distortionDrive);
    setParam (ParameterIDs::distortionMix,   preset.distortionMix);

    setParam (ParameterIDs::chorusEnable,  preset.chorus.enable ? 1.0f : 0.0f);
    setParam (ParameterIDs::chorusRate,    preset.chorus.rate);
    setParam (ParameterIDs::chorusDepth,   preset.chorus.depth);
    setParam (ParameterIDs::chorusFeedback, preset.chorus.feedback);
    setParam (ParameterIDs::chorusMix,     preset.chorus.mix);

    setParam (ParameterIDs::delayEnable,       preset.delay.enable ? 1.0f : 0.0f);
    setParam (ParameterIDs::delayTime,         preset.delay.timeMs);
    setParam (ParameterIDs::delaySync,         preset.delay.sync ? 1.0f : 0.0f);
    setParam (ParameterIDs::delaySyncDivision, (float) preset.delay.syncDivisionIndex);
    setParam (ParameterIDs::delayFeedback,     preset.delay.feedback);
    setParam (ParameterIDs::delayPingPong,     preset.delay.pingPong ? 1.0f : 0.0f);
    setParam (ParameterIDs::delayMix,          preset.delay.mix);

    setParam (ParameterIDs::reverbEnable,   preset.reverb.enable ? 1.0f : 0.0f);
    setParam (ParameterIDs::reverbRoomSize, preset.reverb.roomSize);
    setParam (ParameterIDs::reverbDamping,  preset.reverb.damping);
    setParam (ParameterIDs::reverbWidth,    preset.reverb.width);
    setParam (ParameterIDs::reverbMix,      preset.reverb.mix);

    setParam (ParameterIDs::bitcrushEnable,       preset.bitcrush.enable ? 1.0f : 0.0f);
    setParam (ParameterIDs::bitcrushDepth,        preset.bitcrush.depth);
    setParam (ParameterIDs::bitcrushRateReduction, (float) preset.bitcrush.rateReduction);
    setParam (ParameterIDs::bitcrushMix,          preset.bitcrush.mix);
}

const juce::String ClaudeVSTAudioProcessor::getProgramName (int index)
{
    const auto& presets = Presets::getFactoryPresets();
    if (juce::isPositiveAndBelow (index, (int) presets.size()))
        return presets[(size_t) index].name;

    auto userIndex = index - (int) presets.size();
    if (juce::isPositiveAndBelow (userIndex, (int) userPresetNames.size()))
        return userPresetNames[(size_t) userIndex];

    return {};
}

void ClaudeVSTAudioProcessor::changeProgramName (int, const juce::String&) {}

juce::File ClaudeVSTAudioProcessor::getUserPresetsDirectory()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("ClaudeVST").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

void ClaudeVSTAudioProcessor::refreshUserPresets()
{
    userPresetFiles.clear();
    userPresetNames.clear();

    for (auto& file : getUserPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.xml"))
        userPresetFiles.push_back (file);

    // Alphabetical so the dropdown/prev-next order is predictable and stable
    // across rescans, rather than tracking directory-listing order.
    std::sort (userPresetFiles.begin(), userPresetFiles.end(),
               [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareIgnoreCase (b.getFileNameWithoutExtension()) < 0; });

    for (auto& file : userPresetFiles)
        userPresetNames.push_back (file.getFileNameWithoutExtension());
}

void ClaudeVSTAudioProcessor::savePresetAs (const juce::String& name)
{
    auto safeName = juce::File::createLegalFileName (name.isNotEmpty() ? name : "Untitled");
    auto file = getUserPresetsDirectory().getChildFile (safeName + ".xml");

    auto state = apvts.copyState();
    writeCustomLfoShapesToState (state);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
        xml->writeTo (file);

    refreshUserPresets();

    for (int i = 0; i < (int) userPresetFiles.size(); ++i)
    {
        if (userPresetFiles[(size_t) i] == file)
        {
            currentProgramIndex = (int) Presets::getFactoryPresets().size() + i;
            break;
        }
    }
}

void ClaudeVSTAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    writeCustomLfoShapesToState (state);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ClaudeVSTAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        readCustomLfoShapesFromState();
    }
}

void ClaudeVSTAudioProcessor::randomizeAllParameters()
{
    auto& rng = juce::Random::getSystemRandom();

    auto setRandom01 = [this, &rng] (const char* id, float minNorm = 0.0f, float maxNorm = 1.0f)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (juce::jmap (rng.nextFloat(), minNorm, maxNorm));
    };

    auto setRandomBool = [this, &rng] (const char* id, float probabilityTrue)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (rng.nextFloat() < probabilityTrue ? 1.0f : 0.0f);
    };

    // LFO shape index 5 ("Custom") plays back whatever the user last drew
    // (or the flat default sine if they never have) - landing on it by
    // chance isn't really "a random shape", so it's excluded here.
    auto setRandomLfoShape = [this, &rng] (const char* id)
    {
        if (auto* param = apvts.getParameter (id))
        {
            auto numNonCustomShapes = (int) LfoShape::count - 1;
            auto index = rng.nextInt (juce::jmax (1, numNonCustomShapes));
            param->setValueNotifyingHost (param->convertTo0to1 ((float) index));
        }
    };

    auto randomizeOsc = [&setRandom01] (const char* waveSelectId, const char* morphId, const char* levelId, const char* panId,
                                         const char* octaveId, const char* semitoneId, const char* fineId,
                                         const char* unisonVoicesId, const char* unisonDetuneId, const char* unisonWidthId)
    {
        setRandom01 (waveSelectId);
        setRandom01 (morphId);
        setRandom01 (levelId, 0.5f, 1.0f);   // keep both oscillators audibly present
        setRandom01 (panId);
        setRandom01 (octaveId);
        setRandom01 (semitoneId);
        setRandom01 (fineId);
        setRandom01 (unisonVoicesId);
        setRandom01 (unisonDetuneId);
        setRandom01 (unisonWidthId);
    };

    randomizeOsc (ParameterIDs::oscAWaveSelect, ParameterIDs::oscAMorph, ParameterIDs::oscALevel, ParameterIDs::oscAPan,
                  ParameterIDs::oscAOctave, ParameterIDs::oscASemitone, ParameterIDs::oscAFine,
                  ParameterIDs::oscAUnisonVoices, ParameterIDs::oscAUnisonDetune, ParameterIDs::oscAUnisonWidth);
    randomizeOsc (ParameterIDs::oscBWaveSelect, ParameterIDs::oscBMorph, ParameterIDs::oscBLevel, ParameterIDs::oscBPan,
                  ParameterIDs::oscBOctave, ParameterIDs::oscBSemitone, ParameterIDs::oscBFine,
                  ParameterIDs::oscBUnisonVoices, ParameterIDs::oscBUnisonDetune, ParameterIDs::oscBUnisonWidth);

    setRandom01 (ParameterIDs::filterType);
    setRandom01 (ParameterIDs::filterCutoff);
    setRandom01 (ParameterIDs::filterResonance, 0.0f, 0.85f);   // leave some headroom below guaranteed self-oscillation
    setRandom01 (ParameterIDs::ampAttack);
    setRandom01 (ParameterIDs::ampDecay);
    setRandom01 (ParameterIDs::ampSustain);
    setRandom01 (ParameterIDs::ampRelease);

    auto randomizeLfo = [&setRandom01, &setRandomBool, &setRandomLfoShape] (const char* rateId, const char* syncId, const char* syncDivisionId,
                                                                              const char* shapeId, const char* retrigId)
    {
        setRandom01 (rateId);
        setRandomBool (syncId, 0.4f);
        setRandom01 (syncDivisionId);
        setRandomLfoShape (shapeId);
        setRandomBool (retrigId, 0.6f);
    };

    randomizeLfo (ParameterIDs::lfo1Rate, ParameterIDs::lfo1Sync, ParameterIDs::lfo1SyncDivision, ParameterIDs::lfo1Shape, ParameterIDs::lfo1Retrig);
    randomizeLfo (ParameterIDs::lfo2Rate, ParameterIDs::lfo2Sync, ParameterIDs::lfo2SyncDivision, ParameterIDs::lfo2Shape, ParameterIDs::lfo2Retrig);

    setRandom01 (ParameterIDs::modEnvAttack);
    setRandom01 (ParameterIDs::modEnvDecay);
    setRandom01 (ParameterIDs::modEnvSustain);
    setRandom01 (ParameterIDs::modEnvRelease);

    setRandom01 (ParameterIDs::macro1);
    setRandom01 (ParameterIDs::macro2);

    const char* slotSourceIds[] = { ParameterIDs::modSlot1Source, ParameterIDs::modSlot2Source, ParameterIDs::modSlot3Source, ParameterIDs::modSlot4Source };
    const char* slotDestIds[]   = { ParameterIDs::modSlot1Dest,   ParameterIDs::modSlot2Dest,   ParameterIDs::modSlot3Dest,   ParameterIDs::modSlot4Dest };
    const char* slotDepthIds[]  = { ParameterIDs::modSlot1Depth,  ParameterIDs::modSlot2Depth,  ParameterIDs::modSlot3Depth,  ParameterIDs::modSlot4Depth };

    for (int i = 0; i < 4; ++i)
    {
        // Roughly half the slots start inactive (source = None) so the
        // whole patch isn't modulating every destination simultaneously.
        if (rng.nextFloat() < 0.5f)
        {
            if (auto* param = apvts.getParameter (slotSourceIds[i]))
                param->setValueNotifyingHost (0.0f);
        }
        else
        {
            setRandom01 (slotSourceIds[i]);
        }

        setRandom01 (slotDestIds[i]);
        setRandom01 (slotDepthIds[i]);
    }

    setRandom01 (ParameterIDs::distortionType);
    setRandom01 (ParameterIDs::distortionDrive);
    setRandom01 (ParameterIDs::distortionMix);

    auto randomizeEffect = [&setRandom01, &setRandomBool] (const char* enableId, float probabilityEnabled,
                                                             std::initializer_list<const char*> paramIds)
    {
        setRandomBool (enableId, probabilityEnabled);
        for (auto* id : paramIds)
            setRandom01 (id);
    };

    // Each effect only has a partial chance of being switched on - turning
    // all four on at once at random depths tends to bury the patch in mud
    // rather than produce an "unexpected but usable" sound.
    randomizeEffect (ParameterIDs::chorusEnable, 0.35f,
        { ParameterIDs::chorusRate, ParameterIDs::chorusDepth, ParameterIDs::chorusFeedback, ParameterIDs::chorusMix });
    randomizeEffect (ParameterIDs::delayEnable, 0.35f,
        { ParameterIDs::delayTime, ParameterIDs::delayFeedback, ParameterIDs::delayMix });
    setRandomBool (ParameterIDs::delaySync, 0.5f);
    setRandom01 (ParameterIDs::delaySyncDivision);
    setRandomBool (ParameterIDs::delayPingPong, 0.5f);
    randomizeEffect (ParameterIDs::reverbEnable, 0.35f,
        { ParameterIDs::reverbRoomSize, ParameterIDs::reverbDamping, ParameterIDs::reverbWidth, ParameterIDs::reverbMix });
    randomizeEffect (ParameterIDs::bitcrushEnable, 0.25f,
        { ParameterIDs::bitcrushDepth, ParameterIDs::bitcrushRateReduction, ParameterIDs::bitcrushMix });
}

void ClaudeVSTAudioProcessor::writeCustomLfoShapesToState (juce::ValueTree& stateToWrite) const
{
    stateToWrite.setProperty ("customLfo1Shape", customLfo1Shape.toCsv(), nullptr);
    stateToWrite.setProperty ("customLfo2Shape", customLfo2Shape.toCsv(), nullptr);
}

void ClaudeVSTAudioProcessor::readCustomLfoShapesFromState()
{
    customLfo1Shape.fromCsv (apvts.state.getProperty ("customLfo1Shape").toString());
    customLfo2Shape.fromCsv (apvts.state.getProperty ("customLfo2Shape").toString());
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ClaudeVSTAudioProcessor();
}

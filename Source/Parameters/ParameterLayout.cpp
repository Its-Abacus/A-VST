#include "ParameterLayout.h"
#include "ParameterIDs.h"
#include "../DSP/Voice/OscillatorSlot.h"
#include "../DSP/Modulation/ModulationDestinations.h"

namespace
{
    using ParamList = std::vector<std::unique_ptr<juce::RangedAudioParameter>>;

    void addLfoParams (ParamList& params, const char* prefix,
                        const char* rateId, const char* syncId, const char* syncDivisionId,
                        const char* shapeId, const char* retrigId)
    {
        auto name = [prefix] (const char* suffix) { return juce::String (prefix) + " " + suffix; };

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { rateId, 1 }, name ("Rate"),
            juce::NormalisableRange<float> (0.01f, 20.0f, 0.0f, 0.35f), 2.0f,
            juce::AudioParameterFloatAttributes().withLabel ("Hz")));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { syncId, 1 }, name ("Sync"), false));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { syncDivisionId, 1 }, name ("Sync Division"),
            juce::StringArray { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }, 2));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { shapeId, 1 }, name ("Shape"),
            juce::StringArray { "Sine", "Triangle", "Square", "Saw", "Random S&H", "Custom" }, 0));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { retrigId, 1 }, name ("Retrig"), true));
    }

    void addModSlotParams (ParamList& params, int slotNumber,
                            const char* sourceId, const char* destId, const char* depthId)
    {
        auto prefix = "Mod " + juce::String (slotNumber) + " ";

        juce::StringArray sourceChoices { "None", "LFO 1", "LFO 2", "Mod Env", "Macro 1", "Macro 2" };

        juce::StringArray destChoices { "None" };
        for (auto& dest : ModulationDestinations::getAll())
            destChoices.add (dest.label);

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { sourceId, 1 }, prefix + "Source", sourceChoices, 0));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { destId, 1 }, prefix + "Destination", destChoices, 0));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { depthId, 1 }, prefix + "Depth",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes()));
    }

    void addOscillatorParams (ParamList& params, const char* prefix,
                               const char* waveSelectId, const char* morphId, const char* levelId, const char* panId,
                               const char* octaveId, const char* semitoneId, const char* fineId,
                               const char* unisonVoicesId, const char* unisonDetuneId, const char* unisonWidthId,
                               float defaultLevel)
    {
        auto name = [prefix] (const char* suffix) { return juce::String (prefix) + " " + suffix; };

        // Explicit wave choice (clicking the wavetable display opens this
        // same list as a popup - see WavetableDisplay); Morph then blends
        // from whichever wave is selected here toward the *next* one, rather
        // than being the thing that picks the wave.
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { waveSelectId, 1 }, name ("Wave"),
            juce::StringArray { "Sine", "Triangle", "Saw", "Square", "Pulse", "Growl", "Chaos" }, 2));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { morphId, 1 }, name ("Morph"),
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes()));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { levelId, 1 }, name ("Level"),
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), defaultLevel,
            juce::AudioParameterFloatAttributes()));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { panId, 1 }, name ("Pan"),
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes()));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { octaveId, 1 }, name ("Octave"),
            juce::NormalisableRange<float> (-2.0f, 2.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes()));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { semitoneId, 1 }, name ("Semitone"),
            juce::NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes()));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { fineId, 1 }, name ("Fine"),
            juce::NormalisableRange<float> (-50.0f, 50.0f, 0.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("cents")));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { unisonVoicesId, 1 }, name ("Unison Voices"),
            juce::NormalisableRange<float> (1.0f, (float) OscillatorSlot::maxUnisonVoices, 1.0f), 1.0f,
            juce::AudioParameterFloatAttributes()));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { unisonDetuneId, 1 }, name ("Unison Detune"),
            juce::NormalisableRange<float> (0.0f, 50.0f, 0.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("cents")));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { unisonWidthId, 1 }, name ("Unison Width"),
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.0f,
            juce::AudioParameterFloatAttributes()));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout ParameterLayout::create()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    addOscillatorParams (params, "Osc A",
        ParameterIDs::oscAWaveSelect, ParameterIDs::oscAMorph, ParameterIDs::oscALevel, ParameterIDs::oscAPan,
        ParameterIDs::oscAOctave, ParameterIDs::oscASemitone, ParameterIDs::oscAFine,
        ParameterIDs::oscAUnisonVoices, ParameterIDs::oscAUnisonDetune, ParameterIDs::oscAUnisonWidth,
        1.0f);

    addOscillatorParams (params, "Osc B",
        ParameterIDs::oscBWaveSelect, ParameterIDs::oscBMorph, ParameterIDs::oscBLevel, ParameterIDs::oscBPan,
        ParameterIDs::oscBOctave, ParameterIDs::oscBSemitone, ParameterIDs::oscBFine,
        ParameterIDs::oscBUnisonVoices, ParameterIDs::oscBUnisonDetune, ParameterIDs::oscBUnisonWidth,
        0.0f);

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIDs::filterType, 1 }, "Filter Type",
        juce::StringArray { "SVF Low-pass", "SVF High-pass", "SVF Band-pass", "Ladder", "Comb", "Formant" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::filterCutoff, 1 },
        "Filter Cutoff",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f),
        2000.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::filterResonance, 1 },
        "Filter Resonance",
        juce::NormalisableRange<float> (0.1f, 20.0f, 0.0f, 0.4f),
        0.7f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::ampAttack, 1 },
        "Amp Attack",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.01f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::ampDecay, 1 },
        "Amp Decay",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.1f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::ampSustain, 1 },
        "Amp Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f),
        0.8f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::ampRelease, 1 },
        "Amp Release",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.2f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    addLfoParams (params, "LFO 1",
        ParameterIDs::lfo1Rate, ParameterIDs::lfo1Sync, ParameterIDs::lfo1SyncDivision,
        ParameterIDs::lfo1Shape, ParameterIDs::lfo1Retrig);

    addLfoParams (params, "LFO 2",
        ParameterIDs::lfo2Rate, ParameterIDs::lfo2Sync, ParameterIDs::lfo2SyncDivision,
        ParameterIDs::lfo2Shape, ParameterIDs::lfo2Retrig);

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::modEnvAttack, 1 },
        "Mod Env Attack",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.01f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::modEnvDecay, 1 },
        "Mod Env Decay",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.1f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::modEnvSustain, 1 },
        "Mod Env Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f),
        0.8f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::modEnvRelease, 1 },
        "Mod Env Release",
        juce::NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f),
        0.2f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::macro1, 1 }, "Macro 1",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::macro2, 1 }, "Macro 2",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes()));

    addModSlotParams (params, 1, ParameterIDs::modSlot1Source, ParameterIDs::modSlot1Dest, ParameterIDs::modSlot1Depth);
    addModSlotParams (params, 2, ParameterIDs::modSlot2Source, ParameterIDs::modSlot2Dest, ParameterIDs::modSlot2Depth);
    addModSlotParams (params, 3, ParameterIDs::modSlot3Source, ParameterIDs::modSlot3Dest, ParameterIDs::modSlot3Depth);
    addModSlotParams (params, 4, ParameterIDs::modSlot4Source, ParameterIDs::modSlot4Dest, ParameterIDs::modSlot4Depth);

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIDs::distortionType, 1 }, "Distortion Type",
        juce::StringArray { "Off", "Soft Clip", "Hard Clip", "Wavefold" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::distortionDrive, 1 }, "Distortion Drive",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.0f, 0.4f), 1.0f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::distortionMix, 1 }, "Distortion Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 1.0f,
        juce::AudioParameterFloatAttributes()));

    // --- Effects rack: Chorus -----------------------------------------
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIDs::chorusEnable, 1 }, "Chorus Enable", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::chorusRate, 1 }, "Chorus Rate",
        juce::NormalisableRange<float> (0.05f, 5.0f, 0.0f, 0.5f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::chorusDepth, 1 }, "Chorus Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.3f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::chorusFeedback, 1 }, "Chorus Feedback",
        juce::NormalisableRange<float> (0.0f, 0.95f, 0.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::chorusMix, 1 }, "Chorus Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.5f,
        juce::AudioParameterFloatAttributes()));

    // --- Effects rack: Delay -------------------------------------------
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIDs::delayEnable, 1 }, "Delay Enable", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::delayTime, 1 }, "Delay Time",
        juce::NormalisableRange<float> (1.0f, 2000.0f, 0.0f, 0.35f), 300.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIDs::delaySync, 1 }, "Delay Sync", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIDs::delaySyncDivision, 1 }, "Delay Sync Division",
        juce::StringArray { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::delayFeedback, 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 0.95f, 0.0f, 1.0f), 0.3f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIDs::delayPingPong, 1 }, "Delay Ping Pong", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::delayMix, 1 }, "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.3f,
        juce::AudioParameterFloatAttributes()));

    // --- Effects rack: Reverb -------------------------------------------
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIDs::reverbEnable, 1 }, "Reverb Enable", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::reverbRoomSize, 1 }, "Reverb Room Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.5f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::reverbDamping, 1 }, "Reverb Damping",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.5f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::reverbWidth, 1 }, "Reverb Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 1.0f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::reverbMix, 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 0.3f,
        juce::AudioParameterFloatAttributes()));

    // --- Effects rack: Bitcrush ------------------------------------------
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIDs::bitcrushEnable, 1 }, "Bitcrush Enable", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::bitcrushDepth, 1 }, "Bitcrush Depth",
        juce::NormalisableRange<float> (1.0f, 16.0f, 0.0f, 1.0f), 16.0f,
        juce::AudioParameterFloatAttributes().withLabel ("bits")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::bitcrushRateReduction, 1 }, "Bitcrush Rate Reduction",
        juce::NormalisableRange<float> (1.0f, 50.0f, 1.0f, 0.5f), 1.0f,
        juce::AudioParameterFloatAttributes()));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIDs::bitcrushMix, 1 }, "Bitcrush Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0f, 1.0f), 1.0f,
        juce::AudioParameterFloatAttributes()));

    return { params.begin(), params.end() };
}

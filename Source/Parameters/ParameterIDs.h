#pragma once

namespace ParameterIDs
{
    inline constexpr auto oscAWaveSelect    = "oscAWaveSelect";
    inline constexpr auto oscAMorph         = "oscAMorph";
    inline constexpr auto oscALevel         = "oscALevel";
    inline constexpr auto oscAPan           = "oscAPan";
    inline constexpr auto oscAOctave        = "oscAOctave";
    inline constexpr auto oscASemitone      = "oscASemitone";
    inline constexpr auto oscAFine          = "oscAFine";
    inline constexpr auto oscAUnisonVoices  = "oscAUnisonVoices";
    inline constexpr auto oscAUnisonDetune  = "oscAUnisonDetune";
    inline constexpr auto oscAUnisonWidth   = "oscAUnisonWidth";

    inline constexpr auto oscBWaveSelect    = "oscBWaveSelect";
    inline constexpr auto oscBMorph         = "oscBMorph";
    inline constexpr auto oscBLevel         = "oscBLevel";
    inline constexpr auto oscBPan           = "oscBPan";
    inline constexpr auto oscBOctave        = "oscBOctave";
    inline constexpr auto oscBSemitone      = "oscBSemitone";
    inline constexpr auto oscBFine          = "oscBFine";
    inline constexpr auto oscBUnisonVoices  = "oscBUnisonVoices";
    inline constexpr auto oscBUnisonDetune  = "oscBUnisonDetune";
    inline constexpr auto oscBUnisonWidth   = "oscBUnisonWidth";

    inline constexpr auto filterType      = "filterType";
    inline constexpr auto filterCutoff    = "filterCutoff";
    inline constexpr auto filterResonance = "filterResonance";
    inline constexpr auto ampAttack       = "ampAttack";
    inline constexpr auto ampDecay        = "ampDecay";
    inline constexpr auto ampSustain      = "ampSustain";
    inline constexpr auto ampRelease      = "ampRelease";

    inline constexpr auto lfo1Rate         = "lfo1Rate";
    inline constexpr auto lfo1Sync         = "lfo1Sync";
    inline constexpr auto lfo1SyncDivision = "lfo1SyncDivision";
    inline constexpr auto lfo1Shape        = "lfo1Shape";
    inline constexpr auto lfo1Retrig       = "lfo1Retrig";

    inline constexpr auto lfo2Rate         = "lfo2Rate";
    inline constexpr auto lfo2Sync         = "lfo2Sync";
    inline constexpr auto lfo2SyncDivision = "lfo2SyncDivision";
    inline constexpr auto lfo2Shape        = "lfo2Shape";
    inline constexpr auto lfo2Retrig       = "lfo2Retrig";

    inline constexpr auto modEnvAttack  = "modEnvAttack";
    inline constexpr auto modEnvDecay   = "modEnvDecay";
    inline constexpr auto modEnvSustain = "modEnvSustain";
    inline constexpr auto modEnvRelease = "modEnvRelease";

    inline constexpr auto macro1 = "macro1";
    inline constexpr auto macro2 = "macro2";

    inline constexpr auto modSlot1Source = "modSlot1Source";
    inline constexpr auto modSlot1Dest   = "modSlot1Dest";
    inline constexpr auto modSlot1Depth  = "modSlot1Depth";

    inline constexpr auto modSlot2Source = "modSlot2Source";
    inline constexpr auto modSlot2Dest   = "modSlot2Dest";
    inline constexpr auto modSlot2Depth  = "modSlot2Depth";

    inline constexpr auto modSlot3Source = "modSlot3Source";
    inline constexpr auto modSlot3Dest   = "modSlot3Dest";
    inline constexpr auto modSlot3Depth  = "modSlot3Depth";

    inline constexpr auto modSlot4Source = "modSlot4Source";
    inline constexpr auto modSlot4Dest   = "modSlot4Dest";
    inline constexpr auto modSlot4Depth  = "modSlot4Depth";

    inline constexpr auto distortionType  = "distortionType";
    inline constexpr auto distortionDrive = "distortionDrive";
    inline constexpr auto distortionMix   = "distortionMix";

    inline constexpr auto chorusEnable   = "chorusEnable";
    inline constexpr auto chorusRate     = "chorusRate";
    inline constexpr auto chorusDepth    = "chorusDepth";
    inline constexpr auto chorusFeedback = "chorusFeedback";
    inline constexpr auto chorusMix      = "chorusMix";

    inline constexpr auto delayEnable       = "delayEnable";
    inline constexpr auto delayTime         = "delayTime";
    inline constexpr auto delaySync         = "delaySync";
    inline constexpr auto delaySyncDivision = "delaySyncDivision";
    inline constexpr auto delayFeedback     = "delayFeedback";
    inline constexpr auto delayPingPong     = "delayPingPong";
    inline constexpr auto delayMix          = "delayMix";

    inline constexpr auto reverbEnable   = "reverbEnable";
    inline constexpr auto reverbRoomSize = "reverbRoomSize";
    inline constexpr auto reverbDamping  = "reverbDamping";
    inline constexpr auto reverbWidth    = "reverbWidth";
    inline constexpr auto reverbMix      = "reverbMix";

    inline constexpr auto bitcrushEnable       = "bitcrushEnable";
    inline constexpr auto bitcrushDepth        = "bitcrushDepth";
    inline constexpr auto bitcrushRateReduction = "bitcrushRateReduction";
    inline constexpr auto bitcrushMix          = "bitcrushMix";
}

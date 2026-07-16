#include "Presets.h"

namespace
{
    // Matches ParameterLayout's LFO/mod-env parameter defaults.
    constexpr Presets::LfoPreset defaultLfo { 2.0f, false, 2, 0, true };
    constexpr Presets::ModEnvPreset defaultModEnv { 0.01f, 0.10f, 0.80f, 0.20f };
    constexpr Presets::ModSlotPreset noSlot { 0, 0, 0.0f };
    constexpr std::array<Presets::ModSlotPreset, 4> noMod { noSlot, noSlot, noSlot, noSlot };

    // Destination indices, matching ModulationDestinations::getAll() order
    // (1-based; 0 = "None"): 1 oscAMorph, 2 oscALevel, 3 oscAPan,
    // 4 oscAOctave, 5 oscASemitone, 6 oscAFine, 7 oscAUnisonVoices,
    // 8 oscAUnisonDetune, 9 oscAUnisonWidth, 10-18 same for Osc B,
    // 19 filterCutoff, 20 filterResonance, 21-24 amp ADSR.
    constexpr int destOscAMorph = 1;
    constexpr int destOscAPan = 3;
    constexpr int destOscAFine = 6;
    constexpr int destOscBPan = 12;
    constexpr int destOscBFine = 15;
    constexpr int destFilterCutoff = 19;
    constexpr int destFilterResonance = 20;

    // Matches ParameterLayout's filterType choice order.
    constexpr int filterSvfLowPass = 0;
    constexpr int filterSvfHighPass = 1;
    constexpr int filterSvfBandPass = 2;
    constexpr int filterLadder = 3;
    constexpr int filterComb = 4;
    constexpr int filterFormant = 5;

    // Matches ParameterLayout's distortionType choice order.
    constexpr int distortionOff = 0;
    constexpr int distortionSoftClip = 1;
    constexpr int distortionHardClip = 2;
    constexpr int distortionWavefold = 3;

    constexpr int noDistortion = distortionOff;
    constexpr float noDrive = 1.0f;
    constexpr float noMix = 1.0f;

    // Matches ParameterLayout's effects-rack parameter defaults.
    constexpr Presets::ChorusPreset noChorus { false, 1.0f, 0.3f, 0.0f, 0.5f };
    constexpr Presets::DelayPreset noDelayFx { false, 300.0f, false, 2, 0.3f, false, 0.3f };
    constexpr Presets::ReverbPreset noReverb { false, 0.5f, 0.5f, 1.0f, 0.3f };
    constexpr Presets::BitcrushPreset noBitcrush { false, 16.0f, 1, 1.0f };

    // Matches ParameterLayout's oscAWaveSelect/oscBWaveSelect choice order.
    constexpr int waveSine = 0, waveTriangle = 1, waveSaw = 2, waveSquare = 3, wavePulse = 4, waveGrowl = 5, waveChaos = 6;
}

const std::array<Presets::Category, 6>& Presets::getAllCategories()
{
    static const std::array<Category, 6> categories {
        Category::bass, Category::lead, Category::pad, Category::pluck, Category::synth, Category::fx
    };
    return categories;
}

juce::String Presets::getCategoryName (Category category)
{
    switch (category)
    {
        case Category::bass:   return "Bass";
        case Category::lead:   return "Lead";
        case Category::pad:    return "Pad";
        case Category::pluck:  return "Pluck";
        case Category::synth:  return "Synth";
        case Category::fx:     return "FX";
    }
    return {};
}

const std::vector<Presets::Preset>& Presets::getFactoryPresets()
{
    static const std::vector<Preset> presets = {
        {
            "Init",
            Category::synth,
            { waveSaw, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSaw, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            4000.0f, 0.7f, 0.010f, 0.10f, 0.80f, 0.20f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        {
            "Sub Sine",
            Category::bass,
            { waveSine, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSine, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            12000.0f, 0.5f, 0.005f, 0.05f, 1.00f, 0.15f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        // Classic detuned-saw-stack "Reese" bass, now with a slow, free-running
        // LFO2 gently pulling Osc A/B pan in opposite directions for a subtle
        // stereo swirl - retrig is off so notes started at different times
        // land at different LFO phases, like a natural chorus. A touch of
        // soft-clip glue (blended in at 60% mix) rounds off the transients
        // without losing the detuned width.
        {
            "Reese Saw",
            Category::bass,
            { waveSaw, 0.0f, 1.0f, -0.15f, 0.0f, 0.0f, -6.0f, 3.0f, 15.0f, 0.6f },
            { waveSaw, 0.0f, 0.9f,  0.15f, 0.0f, 0.0f,  7.0f, 3.0f, 15.0f, 0.6f },
            filterSvfLowPass,
            2200.0f, 3.0f, 0.080f, 0.30f, 0.90f, 0.40f,
            defaultLfo,
            { 0.25f, false, 2, 0, false },   // LFO2: 0.25Hz free-running sine, no retrig
            defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 2, destOscAPan, 0.3f },
              Presets::ModSlotPreset { 2, destOscBPan, -0.3f },
              noSlot, noSlot },
            distortionSoftClip, 3.5f, 0.6f,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        {
            "Square Pluck",
            Category::pluck,
            { waveSquare, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSquare, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            5000.0f, 2.0f, 0.001f, 0.15f, 0.00f, 0.08f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        {
            "Pulse Stab",
            Category::pluck,
            { wavePulse, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 8.0f, 0.3f },
            { wavePulse, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            3500.0f, 4.0f, 0.001f, 0.10f, 0.30f, 0.05f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        // Osc A is the growl wave with a little unison thickness; Osc B
        // layers a sub-octave Chaos texture underneath. Now on the Ladder
        // filter for a warmer, rounder growl. LFO1, synced to a 1/8 note and
        // retriggered per note, sweeps the cutoff for the dubstep "wub" motion.
        // A little hard-clip bite on top adds edge without burying the growl.
        {
            "Growl Bass",
            Category::bass,
            { waveGrowl, 0.0f, 1.00f, 0.0f,  0.0f, 0.0f, 0.0f, 2.0f, 10.0f, 0.25f },
            { waveChaos, 0.0f, 0.35f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f,  0.0f, 0.00f },
            filterLadder,
            900.0f, 9.0f, 0.005f, 0.20f, 0.85f, 0.12f,
            { 0.0f, true, 3, 0, true },   // LFO1: synced 1/8, sine, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.5f }, noSlot, noSlot, noSlot },
            distortionHardClip, 3.0f, 0.4f,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        // Slow mod-envelope-driven filter swell instead of an LFO - the
        // filter opens gradually over ~2 seconds as the chaos texture holds,
        // an evolving pad rather than a rhythmic wobble. A spacious reverb
        // (large room, moderate damping, full width) sells the "evolving
        // pad" character.
        {
            "Chaos Pad",
            Category::pad,
            { waveChaos, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 25.0f, 0.8f },
            { waveChaos, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,  0.0f, 0.0f },
            filterSvfLowPass,
            1200.0f, 1.5f, 0.600f, 0.80f, 0.70f, 1.50f,
            defaultLfo, defaultLfo,
            { 2.0f, 1.0f, 0.6f, 1.5f },
            0.0f, 0.0f,
            { Presets::ModSlotPreset { 3, destFilterCutoff, 0.5f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx,
            { true, 0.7f, 0.4f, 1.0f, 0.4f },   // Reverb: big room, moderate damping, full width
            noBitcrush,
        },
        // The signature dubstep wobble bass: a saw+growl dual-oscillator
        // base through the Ladder filter for analog-style warmth, with LFO1
        // (synced 1/8, triangle, retriggered per note) hard-sweeping the
        // cutoff for the rhythmic "wub-wub" gate, plus a slow free-running
        // LFO2 adding subtle pan movement. Just a light touch of hard-clip
        // drive - enough for a bit of edge, restrained enough that clipping
        // doesn't flatten the wobble's own dynamic swing (that's the whole
        // point of the preset).
        {
            "Wobble Bass",
            Category::bass,
            { waveSaw,   0.0f, 1.0f, 0.0f, -1.0f, 0.0f, -5.0f, 3.0f, 12.0f, 0.5f },
            { waveGrowl, 0.0f, 0.6f, 0.0f, -1.0f, 0.0f,  5.0f, 2.0f, 12.0f, 0.5f },
            filterLadder,
            1200.0f, 6.0f, 0.005f, 0.15f, 0.90f, 0.10f,
            { 0.0f, true, 3, 1, true },     // LFO1: synced 1/8, triangle, retrig
            { 0.5f, false, 2, 0, false },   // LFO2: 0.5Hz free-running sine, no retrig
            defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.75f },
              Presets::ModSlotPreset { 2, destOscAPan, 0.2f },
              noSlot, noSlot },
            distortionHardClip, 2.0f, 0.25f,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        // Short, bright square pluck through a high-feedback Comb filter -
        // the comb's own ringing at the cutoff frequency gives a metallic,
        // bell-like resonance that carries on into the release tail. A touch
        // of bitcrush (8-bit, 4x rate reduction) adds extra lo-fi grit on
        // top of the comb's own metallic character.
        {
            "Metallic Pluck",
            Category::pluck,
            { waveSquare, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSquare, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterComb,
            1500.0f, 16.0f, 0.001f, 0.25f, 0.00f, 0.40f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb,
            { true, 8.0f, 4, 0.5f },   // Bitcrush: 8-bit, 4x rate reduction, 50% mix
        },
        // A bright detuned saw through the Formant filter for a vocal/vowel
        // quality, with a slow free-running LFO sweeping the cutoff (and so
        // the whole formant structure) up and down - a "talking" bass wah.
        // A synced 1/8 delay adds rhythmic echoes of the wah motion.
        {
            "Talking Bass",
            Category::bass,
            { waveSaw, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 2.0f, 8.0f, 0.3f },
            { waveSaw, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterFormant,
            800.0f, 10.0f, 0.020f, 0.15f, 0.85f, 0.30f,
            { 1.5f, false, 2, 0, true },   // LFO1: 1.5Hz free-running sine, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.5f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus,
            { true, 300.0f, true, 3, 0.35f, false, 0.25f },   // Delay: synced 1/8, moderate feedback
            noReverb, noBitcrush,
        },
        // Heavy wavefolder showcase: a growl+saw dual-oscillator bass driven
        // hard into the folder for the aggressive, almost-broken-sounding
        // harmonic complexity that's become a signature of modern riddim/
        // dubstep bass design - the "unexpected" character the whole project
        // is aiming for. LFO1 still sweeps the (Ladder) filter cutoff so the
        // fold's harmonic content itself moves over time, not just the tone.
        // A subtle chorus widens the fold's dense harmonics into the stereo
        // field without smearing the low end (unison already provides most
        // of the width down low).
        {
            "Fold Bass",
            Category::bass,
            { waveGrowl, 0.0f, 1.0f, -0.1f, -1.0f, 0.0f, -4.0f, 2.0f, 10.0f, 0.3f },
            { waveSaw,   0.0f, 0.7f,  0.1f, -1.0f, 0.0f,  4.0f, 2.0f, 10.0f, 0.3f },
            filterLadder,
            1500.0f, 5.0f, 0.005f, 0.15f, 0.85f, 0.15f,
            { 0.0f, true, 3, 0, true },   // LFO1: synced 1/8, sine, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.6f }, noSlot, noSlot, noSlot },
            distortionWavefold, 10.0f, 0.85f,
            { true, 0.8f, 0.4f, 0.1f, 0.3f },   // Chorus: moderate rate/depth, subtle feedback
            noDelayFx, noReverb, noBitcrush,
        },

        // ---- Bass -----------------------------------------------------
        // Modern riddim-style chop: a heavily unisoned Growl carries the
        // body, a sub-octave Chaos layer thickens the bottom, and a square-
        // shaped LFO1 synced to 1/16 gates the (Ladder) filter cutoff for
        // the stuttering rhythmic chop riddim is known for.
        {
            "Riddim Growl",
            Category::bass,
            { waveGrowl, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, -8.0f, 4.0f, 20.0f, 0.7f },
            { waveChaos, 0.0f, 0.5f, 0.0f, -2.0f, 0.0f,  8.0f, 2.0f, 10.0f, 0.3f },
            filterLadder,
            700.0f, 10.0f, 0.002f, 0.10f, 0.90f, 0.08f,
            { 0.0f, true, 4, 2, true },   // LFO1: synced 1/16, square, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.8f }, noSlot, noSlot, noSlot },
            distortionHardClip, 4.0f, 0.5f,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        // Clean sine sub with a "reverse drop": the mod envelope starts high
        // and decays fast, pushing Osc A's pitch an octave above the written
        // note at the instant of the hit before it falls back to settle on
        // the true pitch - a classic sub-drop hit without needing a
        // dedicated pitch envelope.
        {
            "Sub Drop",
            Category::bass,
            { waveSine, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSine, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            6000.0f, 0.3f, 0.001f, 0.30f, 1.00f, 0.50f,
            defaultLfo, defaultLfo,
            { 0.001f, 0.30f, 0.0f, 0.30f },
            0.0f, 0.0f,
            { Presets::ModSlotPreset { 3, 5, 0.5f }, noSlot, noSlot, noSlot },   // ModEnv -> Osc A Semitone
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },
        // Dissonant growl+chaos stab (Osc B a fifth above Osc A) through the
        // Formant filter for a vowel-ish neurofunk texture, pushed hard into
        // the wavefolder with a little bitcrush grit on top.
        {
            "Neuro Stab",
            Category::bass,
            { waveGrowl, 0.0f, 1.0f, -0.1f, 0.0f, 0.0f, -10.0f, 3.0f, 25.0f, 0.6f },
            { waveChaos, 0.0f, 0.8f,  0.1f, 0.0f, 7.0f,  10.0f, 3.0f, 25.0f, 0.6f },
            filterFormant,
            1000.0f, 6.0f, 0.001f, 0.15f, 0.20f, 0.10f,
            { 5.0f, false, 2, 0, true },   // LFO1: 5Hz free-running sine, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterResonance, 0.3f }, noSlot, noSlot, noSlot },
            distortionWavefold, 8.0f, 0.7f,
            noChorus, noDelayFx, noReverb,
            { true, 6.0f, 3, 0.3f },
        },

        // ---- Lead -------------------------------------------------------
        // Classic wide supersaw lead: two detuned unison saw layers an
        // octave apart, gentle vibrato from LFO1 into fine-tune, and a
        // chorus+ping-pong-delay+reverb send chain for width and space.
        {
            "Supersaw Lead",
            Category::lead,
            { waveSaw, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 8.0f, 25.0f, 1.0f },
            { waveSaw, 0.0f, 0.6f, 0.0f, 1.0f, 0.0f, 0.0f, 4.0f, 15.0f, 0.8f },
            filterSvfLowPass,
            9000.0f, 0.5f, 0.010f, 0.20f, 0.80f, 0.30f,
            { 5.0f, false, 2, 0, true },   // LFO1: 5Hz free-running sine, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destOscAFine, 0.15f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            { true, 0.8f, 0.4f, 0.1f, 0.4f },
            { true, 300.0f, true, 2, 0.25f, true, 0.2f },
            { true, 0.4f, 0.5f, 1.0f, 0.2f },
            noBitcrush,
        },
        // Aggressive Skrillex-style distorted lead: a Chaos+Square pair
        // (a fifth apart) through a high-resonance Ladder filter, chopped by
        // a free-running square LFO on the cutoff, then driven hard into
        // hard-clip with a touch of bitcrush for extra bite.
        {
            "Screech Lead",
            Category::lead,
            { waveChaos, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 3.0f, 30.0f, 0.7f },
            { waveSquare, 0.0f, 0.5f, 0.0f, 1.0f, 7.0f, 0.0f, 2.0f, 10.0f, 0.5f },
            filterLadder,
            5000.0f, 12.0f, 0.005f, 0.10f, 0.90f, 0.15f,
            { 7.0f, false, 2, 2, true },   // LFO1: 7Hz free-running square, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.4f }, noSlot, noSlot, noSlot },
            distortionHardClip, 10.0f, 0.8f,
            noChorus, noDelayFx, noReverb,
            { true, 5.0f, 2, 0.25f },
        },
        // Short, bright arp-friendly pluck lead: the mod envelope sweeps a
        // high-resonance bandpass for a "ping" attack, with a synced ping-
        // pong delay to fill out single-note arp lines.
        {
            "Pluck Lead",
            Category::lead,
            { waveTriangle, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 8.0f, 0.4f },
            { waveSaw, 0.0f, 0.4f, 0.0f, 1.0f, 0.0f, 0.0f, 2.0f, 8.0f, 0.4f },
            filterSvfBandPass,
            3000.0f, 8.0f, 0.001f, 0.25f, 0.00f, 0.15f,
            defaultLfo, defaultLfo,
            { 0.001f, 0.30f, 0.0f, 0.20f },
            0.0f, 0.0f,
            { Presets::ModSlotPreset { 3, destFilterCutoff, 0.6f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus,
            { true, 250.0f, true, 3, 0.35f, true, 0.3f },
            noReverb, noBitcrush,
        },
        // Formant-filtered "talking" lead: a detuned saw carries the note
        // while a slow free-running LFO1 sweeps the formant cutoff for a
        // vowel-like movement, glued together with a light chorus.
        {
            "Vocal Lead",
            Category::lead,
            { waveSaw, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 12.0f, 0.5f },
            { waveSquare, 0.0f, 0.3f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterFormant,
            1200.0f, 7.0f, 0.030f, 0.20f, 0.85f, 0.40f,
            { 0.6f, false, 2, 0, true },   // LFO1: 0.6Hz free-running sine, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.7f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            { true, 0.5f, 0.3f, 0.0f, 0.35f },
            noDelayFx, noReverb, noBitcrush,
        },

        // ---- Pad ----------------------------------------------------------
        // Soft, slow-attack warm pad: detuned triangle unison under a sine
        // octave-up layer, gentle chorus and a spacious reverb tail.
        {
            "Warm Pad",
            Category::pad,
            { waveTriangle, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 10.0f, 0.6f },
            { waveSine, 0.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            2500.0f, 0.4f, 1.200f, 0.80f, 0.80f, 1.50f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            { true, 0.6f, 0.5f, 0.1f, 0.5f },
            noDelayFx,
            { true, 0.6f, 0.4f, 1.0f, 0.4f },
            noBitcrush,
        },
        // Bright, slowly evolving pad: a slow free-running LFO1 drifts Osc
        // A's Morph for a gently shifting timbre, with a long reverb tail
        // and a free (unsynced) delay for extra motion.
        {
            "Shimmer Pad",
            Category::pad,
            { waveChaos, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 20.0f, 0.7f },
            { waveTriangle, 0.0f, 0.5f, 0.0f, 2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            4000.0f, 0.3f, 2.000f, 1.00f, 0.75f, 2.50f,
            { 0.15f, false, 2, 0, false },   // LFO1: 0.15Hz free-running sine, no retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destOscAMorph, 0.5f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus,
            { true, 600.0f, false, 2, 0.4f, true, 0.25f },
            { true, 0.85f, 0.3f, 1.0f, 0.55f },
            noBitcrush,
        },
        // Ominous slow-moving drone for tension builds: growl+chaos through
        // a high-feedback Comb filter, with the mod envelope's slow attack
        // gradually opening the cutoff over several seconds.
        {
            "Dark Drone",
            Category::pad,
            { waveGrowl, 0.0f, 0.8f, 0.0f, -1.0f, 0.0f, 0.0f, 3.0f, 15.0f, 0.5f },
            { waveChaos, 0.0f, 0.6f, 0.0f, -1.0f, 7.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterComb,
            400.0f, 14.0f, 2.500f, 1.50f, 0.90f, 3.00f,
            defaultLfo, defaultLfo,
            { 1.0f, 2.0f, 0.6f, 2.0f },
            0.0f, 0.0f,
            { Presets::ModSlotPreset { 3, destFilterCutoff, 0.4f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx,
            { true, 0.9f, 0.2f, 1.0f, 0.5f },
            noBitcrush,
        },

        // ---- Pluck ----------------------------------------------------
        // Crisp glass/bell pluck: a sine fundamental with a fifth-up
        // triangle overtone through a resonant bandpass, finished with a
        // touch of reverb for shimmer.
        {
            "Glass Pluck",
            Category::pluck,
            { waveSine, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveTriangle, 0.0f, 0.5f, 0.0f, 2.0f, 7.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfBandPass,
            4500.0f, 5.0f, 0.001f, 0.40f, 0.00f, 0.30f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx,
            { true, 0.5f, 0.6f, 1.0f, 0.3f },
            noBitcrush,
        },
        // Inharmonic FM-style bell: the Chaos wave's non-integer partials
        // stand in for FM bell overtones, layered with a sine third above,
        // finished with a synced slap-delay and a touch of reverb.
        {
            "FM Bell",
            Category::pluck,
            { waveChaos, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSine, 0.0f, 0.4f, 0.0f, 2.0f, 3.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            6000.0f, 1.0f, 0.001f, 0.60f, 0.00f, 0.50f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus,
            { true, 350.0f, true, 2, 0.3f, false, 0.25f },
            { true, 0.6f, 0.5f, 1.0f, 0.3f },
            noBitcrush,
        },

        // ---- Synth ------------------------------------------------------
        // General-purpose warm polysynth: a lightly detuned saw over a
        // sub-octave square, mild resonance, subtle chorus.
        {
            "Classic Poly",
            Category::synth,
            { waveSaw, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 6.0f, 0.3f },
            { waveSquare, 0.0f, 0.6f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            5000.0f, 1.0f, 0.020f, 0.30f, 0.70f, 0.50f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            { true, 0.7f, 0.3f, 0.0f, 0.3f },
            noDelayFx, noReverb, noBitcrush,
        },
        // Retro 8-bit-style square synth (fifth-up layer) with a light
        // bitcrush for that classic lo-fi chip-tune grit.
        {
            "Retro Square",
            Category::synth,
            { waveSquare, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            { waveSquare, 0.0f, 0.5f, 0.0f, 1.0f, 7.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            7000.0f, 0.5f, 0.001f, 0.15f, 0.60f, 0.10f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb,
            { true, 6.0f, 8, 0.6f },
        },
        // Detuned analog-style synth with organic instability: a free-
        // running Random S&H LFO1 nudges both oscillators' fine-tune in
        // opposite directions for a slow, unpredictable drift.
        {
            "Analog Drift",
            Category::synth,
            { waveSaw, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 18.0f, 0.5f },
            { waveSaw, 0.0f, 0.7f, 0.0f, 0.0f, 0.0f, 12.0f, 1.0f, 0.0f, 0.0f },
            filterSvfLowPass,
            3500.0f, 2.0f, 0.050f, 0.40f, 0.75f, 0.60f,
            { 0.8f, false, 2, 4, false },   // LFO1: 0.8Hz free-running Random S&H, no retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destOscAFine, 0.25f },
              Presets::ModSlotPreset { 1, destOscBFine, -0.2f },
              noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb, noBitcrush,
        },

        // ---- FX -----------------------------------------------------------
        // Classic build-up riser: a wide, highly detuned Chaos unison stack
        // through a highpass filter, its cutoff dragged upward over a long
        // mod-envelope attack for the archetypal rising sweep.
        {
            "Riser Sweep",
            Category::fx,
            { waveChaos, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 5.0f, 35.0f, 0.9f },
            { waveSaw, 0.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterSvfHighPass,
            200.0f, 3.0f, 3.000f, 0.50f, 1.00f, 1.00f,
            defaultLfo, defaultLfo,
            { 3.0f, 0.1f, 1.0f, 0.5f },
            0.0f, 0.0f,
            { Presets::ModSlotPreset { 3, destFilterCutoff, 0.9f }, noSlot, noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx,
            { true, 0.7f, 0.3f, 1.0f, 0.4f },
            noBitcrush,
        },
        // Big cinematic drop impact: a sub-octave Chaos+Growl stack driven
        // into hard-clip, with a long decay and a large reverb tail for
        // scale.
        {
            "Impact Hit",
            Category::fx,
            { waveChaos, 0.0f, 1.0f, 0.0f, -2.0f, 0.0f, 0.0f, 4.0f, 40.0f, 1.0f },
            { waveGrowl, 0.0f, 0.8f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterLadder,
            1200.0f, 4.0f, 0.001f, 1.50f, 0.00f, 0.80f,
            defaultLfo, defaultLfo, defaultModEnv, 0.0f, 0.0f, noMod,
            distortionHardClip, 6.0f, 0.6f,
            noChorus, noDelayFx,
            { true, 0.8f, 0.3f, 1.0f, 0.45f },
            noBitcrush,
        },
        // Chaotic glitch texture: a fast free-running Random S&H LFO1
        // simultaneously stutters the (Comb) filter cutoff and yanks Osc A's
        // pan around, finished with heavy bitcrush for digital grit.
        {
            "Glitch Noise",
            Category::fx,
            { waveChaos, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 45.0f, 1.0f },
            { waveSquare, 0.0f, 0.4f, 0.0f, 2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f },
            filterComb,
            900.0f, 16.0f, 0.001f, 0.50f, 0.40f, 0.30f,
            { 9.0f, false, 2, 4, true },   // LFO1: 9Hz free-running Random S&H, retrig
            defaultLfo, defaultModEnv, 0.0f, 0.0f,
            { Presets::ModSlotPreset { 1, destFilterCutoff, 0.8f },
              Presets::ModSlotPreset { 1, destOscAPan, 0.6f },
              noSlot, noSlot },
            noDistortion, noDrive, noMix,
            noChorus, noDelayFx, noReverb,
            { true, 4.0f, 10, 0.5f },
        },
    };

    return presets;
}

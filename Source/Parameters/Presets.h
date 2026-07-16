#pragma once

#include <array>
#include <juce_core/juce_core.h>
#include <vector>

// Factory presets exposed via the standard AudioProcessor "programs" API
// (getNumPrograms/setCurrentProgram/getProgramName). Most hosts, including
// FL Studio, show a preset next/prev control for plugins that declare more
// than one program, so this works without needing a custom preset browser UI
// (that's a later, Serum-style UI milestone).
namespace Presets
{
    // Broad sound-design category, used purely to group the preset browser
    // dropdown (PresetBar) into sections - has no effect on the sound
    // itself. Order here is display order.
    enum class Category
    {
        bass,
        lead,
        pad,
        pluck,
        synth,
        fx
    };

    const std::array<Category, 6>& getAllCategories();
    juce::String getCategoryName (Category category);

    struct OscPreset
    {
        int waveSelect;   // 0=Sine,1=Triangle,2=Saw,3=Square,4=Pulse,5=Growl,6=Chaos
        float morph;      // 0..1, blends from waveSelect toward the next wave
        float level;
        float pan;
        float octave;
        float semitone;
        float fineCents;
        float unisonVoices;
        float unisonDetuneCents;
        float unisonWidth;
    };

    struct LfoPreset
    {
        float rate;
        bool sync;
        int syncDivisionIndex;   // matches "1/1","1/2","1/4","1/8","1/16","1/32"
        int shapeIndex;          // matches "Sine","Triangle","Square","Saw","Random S&H"
        bool retrig;
    };

    struct ModEnvPreset
    {
        float attack, decay, sustain, release;
    };

    // sourceIndex: 0=None, 1=LFO1, 2=LFO2, 3=ModEnv, 4=Macro1, 5=Macro2
    // destIndex:   0=None, 1..24 -> ModulationDestinations::getAll()[destIndex - 1]
    struct ModSlotPreset
    {
        int sourceIndex;
        int destIndex;
        float depth;
    };

    struct ChorusPreset
    {
        bool enable;
        float rate, depth, feedback, mix;
    };

    struct DelayPreset
    {
        bool enable;
        float timeMs;
        bool sync;
        int syncDivisionIndex;   // matches "1/1","1/2","1/4","1/8","1/16","1/32"
        float feedback;
        bool pingPong;
        float mix;
    };

    struct ReverbPreset
    {
        bool enable;
        float roomSize, damping, width, mix;
    };

    struct BitcrushPreset
    {
        bool enable;
        float depth;
        int rateReduction;
        float mix;
    };

    struct Preset
    {
        juce::String name;
        Category category;
        OscPreset oscA;
        OscPreset oscB;
        int filterType;   // matches "SVF Low-pass","SVF High-pass","SVF Band-pass","Ladder","Comb","Formant"
        float filterCutoff;
        float filterResonance;
        float ampAttack;
        float ampDecay;
        float ampSustain;
        float ampRelease;
        LfoPreset lfo1;
        LfoPreset lfo2;
        ModEnvPreset modEnv;
        float macro1;
        float macro2;
        std::array<ModSlotPreset, 4> modSlots;
        int distortionType;   // matches "Off","Soft Clip","Hard Clip","Wavefold"
        float distortionDrive;
        float distortionMix;
        ChorusPreset chorus;
        DelayPreset delay;
        ReverbPreset reverb;
        BitcrushPreset bitcrush;
    };

    const std::vector<Preset>& getFactoryPresets();
}

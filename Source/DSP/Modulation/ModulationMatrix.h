#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include "ModulationDestinations.h"

// Applies a flat list of modulation connections: each slot routes one
// source (an LFO, the mod envelope, or a macro) to one destination
// parameter, scaled by a depth in [-1, 1]. Multiple slots targeting the same
// destination sum together.
//
// Modulation is applied in normalised [0, 1] parameter space (depth = 1
// means "sweep the full range of the parameter"), then converted back to
// the parameter's real units - the only way a single depth knob makes sense
// uniformly across parameters as different as filter cutoff (20-20000 Hz)
// and pan (-1..1).
namespace ModulationMatrix
{
    // Matches the "Source" choice parameter's index order.
    enum SourceIndex
    {
        sourceNone = 0,
        sourceLfo1 = 1,
        sourceLfo2 = 2,
        sourceModEnv = 3,
        sourceMacro1 = 4,
        sourceMacro2 = 5,
    };

    constexpr int numSlots = 4;

    struct Slot
    {
        int sourceIndex = sourceNone;
        int destIndex = 0;   // 0 = none; 1..N maps to ModulationDestinations::getAll()[destIndex - 1]
        float depth = 0.0f;  // -1..1
    };

    struct SourceValues
    {
        float lfo1 = 0.0f;
        float lfo2 = 0.0f;
        float modEnv = 0.0f;
        float macro1 = 0.0f;
        float macro2 = 0.0f;
    };

    // Returns the modulated real-unit value for paramId given its current
    // unmodulated (base) real value. If no active slot targets paramId,
    // returns baseRawValue unchanged.
    float apply (const char* paramId, juce::RangedAudioParameter* param, float baseRawValue,
                 const std::array<Slot, numSlots>& slots, const SourceValues& sources) noexcept;
}

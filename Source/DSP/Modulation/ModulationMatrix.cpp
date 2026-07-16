#include "ModulationMatrix.h"
#include <cstring>

float ModulationMatrix::apply (const char* paramId, juce::RangedAudioParameter* param, float baseRawValue,
                                const std::array<Slot, numSlots>& slots, const SourceValues& sources) noexcept
{
    const auto& destinations = ModulationDestinations::getAll();

    float offset = 0.0f;
    bool anyActive = false;

    for (auto& slot : slots)
    {
        if (slot.sourceIndex == sourceNone || slot.destIndex <= 0)
            continue;

        auto destIndex = slot.destIndex - 1;
        if (destIndex < 0 || destIndex >= (int) destinations.size())
            continue;

        if (std::strcmp (destinations[(size_t) destIndex].id, paramId) != 0)
            continue;

        float sourceValue = 0.0f;
        switch (slot.sourceIndex)
        {
            case sourceLfo1:   sourceValue = sources.lfo1;   break;
            case sourceLfo2:   sourceValue = sources.lfo2;   break;
            case sourceModEnv: sourceValue = sources.modEnv; break;
            case sourceMacro1: sourceValue = sources.macro1; break;
            case sourceMacro2: sourceValue = sources.macro2; break;
            case sourceNone:   break;
        }

        offset += sourceValue * slot.depth;
        anyActive = true;
    }

    if (! anyActive)
        return baseRawValue;

    auto baseNormalized = param->convertTo0to1 (baseRawValue);
    auto modulatedNormalized = juce::jlimit (0.0f, 1.0f, baseNormalized + offset);
    return param->convertFrom0to1 (modulatedNormalized);
}

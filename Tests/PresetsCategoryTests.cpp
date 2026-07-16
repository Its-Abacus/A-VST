#include "Parameters/Presets.h"
#include <algorithm>
#include <array>

class PresetsCategoryTests : public juce::UnitTest
{
public:
    PresetsCategoryTests() : juce::UnitTest ("Preset categories") {}

    void runTest() override
    {
        beginTest ("Every category has a non-empty display name");
        {
            for (auto category : Presets::getAllCategories())
                expect (Presets::getCategoryName (category).isNotEmpty());
        }

        beginTest ("Every factory preset belongs to a known category, and every category has at least one preset");
        {
            const auto& presets = Presets::getFactoryPresets();
            const auto& categories = Presets::getAllCategories();
            std::array<int, 6> countPerCategory {};

            for (auto& preset : presets)
            {
                auto it = std::find (categories.begin(), categories.end(), preset.category);
                expect (it != categories.end(), "Preset \"" + preset.name + "\" has an unrecognised category");
                if (it != categories.end())
                    ++countPerCategory[(size_t) std::distance (categories.begin(), it)];
            }

            for (size_t i = 0; i < countPerCategory.size(); ++i)
                expect (countPerCategory[i] > 0,
                        "Category \"" + Presets::getCategoryName (categories[i]) + "\" has no presets");
        }

        beginTest ("The original 11 hand-tuned presets are all still present, unrenamed");
        {
            const auto& presets = Presets::getFactoryPresets();
            const char* originalNames[] = {
                "Init", "Sub Sine", "Reese Saw", "Square Pluck", "Pulse Stab", "Growl Bass",
                "Chaos Pad", "Wobble Bass", "Metallic Pluck", "Talking Bass", "Fold Bass"
            };

            for (auto* name : originalNames)
            {
                auto found = std::any_of (presets.begin(), presets.end(),
                                           [name] (const Presets::Preset& p) { return p.name == juce::String (name); });
                expect (found, juce::String ("Missing original preset: ") + name);
            }
        }

        beginTest ("A substantial preset library exists beyond the original 11");
        {
            expect (Presets::getFactoryPresets().size() >= 20);
        }
    }
};

static PresetsCategoryTests presetsCategoryTests;

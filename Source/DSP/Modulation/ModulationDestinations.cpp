#include "ModulationDestinations.h"
#include "../../Parameters/ParameterIDs.h"

const std::vector<ModulationDestinations::Destination>& ModulationDestinations::getAll()
{
    static const std::vector<Destination> destinations = {
        { ParameterIDs::oscAMorph,        "Osc A Morph" },
        { ParameterIDs::oscALevel,        "Osc A Level" },
        { ParameterIDs::oscAPan,          "Osc A Pan" },
        { ParameterIDs::oscAOctave,       "Osc A Octave" },
        { ParameterIDs::oscASemitone,     "Osc A Semitone" },
        { ParameterIDs::oscAFine,         "Osc A Fine" },
        { ParameterIDs::oscAUnisonVoices, "Osc A Uni Voices" },
        { ParameterIDs::oscAUnisonDetune, "Osc A Uni Detune" },
        { ParameterIDs::oscAUnisonWidth,  "Osc A Uni Width" },

        { ParameterIDs::oscBMorph,        "Osc B Morph" },
        { ParameterIDs::oscBLevel,        "Osc B Level" },
        { ParameterIDs::oscBPan,          "Osc B Pan" },
        { ParameterIDs::oscBOctave,       "Osc B Octave" },
        { ParameterIDs::oscBSemitone,     "Osc B Semitone" },
        { ParameterIDs::oscBFine,         "Osc B Fine" },
        { ParameterIDs::oscBUnisonVoices, "Osc B Uni Voices" },
        { ParameterIDs::oscBUnisonDetune, "Osc B Uni Detune" },
        { ParameterIDs::oscBUnisonWidth,  "Osc B Uni Width" },

        { ParameterIDs::filterCutoff,    "Filter Cutoff" },
        { ParameterIDs::filterResonance, "Filter Resonance" },

        { ParameterIDs::ampAttack,  "Amp Attack" },
        { ParameterIDs::ampDecay,   "Amp Decay" },
        { ParameterIDs::ampSustain, "Amp Sustain" },
        { ParameterIDs::ampRelease, "Amp Release" },
    };

    return destinations;
}

#pragma once

#include <vector>

// The fixed, ordered list of every parameter a modulation slot can target.
// Order matters: a mod slot's "destination" parameter stores an index into
// this list (see ParameterLayout's modSlotNDest choice parameter), so the
// order here must match the choice list built from it.
//
// Deliberately scoped to the "musical" oscillator/filter/envelope
// parameters - LFO/mod-envelope/macro/mod-slot parameters themselves are
// excluded to avoid self-modulation edge cases in this milestone.
namespace ModulationDestinations
{
    struct Destination
    {
        const char* id;
        const char* label;
    };

    const std::vector<Destination>& getAll();
}

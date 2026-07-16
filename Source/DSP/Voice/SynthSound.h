#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// Single global patch for Milestone 1 - applies to every note/channel.
// Per-note/channel routing (e.g. keyboard splits) is a later concern.
class SynthSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int /*midiNoteNumber*/) override    { return true; }
    bool appliesToChannel (int /*midiChannel*/) override     { return true; }
};

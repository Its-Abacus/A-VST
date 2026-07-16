#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <array>
#include "PluginProcessor.h"

// Lets the computer's own keyboard play notes as one continuous span (not
// FL Studio's overlapping-two-octave layout - see getKeyMap() for why):
//
//   white keys (low -> high): Z X C V B N M , . / Q W E R T Y U I O P
//   black keys:                S D   G H   K L   2 3   5 6 7   9 0
//
// Q lands exactly on middle C (MIDI 60); everything else follows from real
// piano semitone spacing around it. The black-key row(s) leave a gap
// wherever the physical key would sit between two white keys with no black
// key between them on a real piano (E-F, B-C) - A, F, J, 1, 4, and 8 are
// deliberately unmapped so the keys that *are* used line up above the
// correct white-key gap rather than being packed in with no spacing.
//
// Key state can only be *polled* in JUCE (there's no "key released" event
// tied to a specific key), so a Timer compares each mapped key's current
// down/up state against last tick to synthesise note on/off transitions.
// Polling is unconditional (not gated on this component - or even the
// plugin window - having focus): the keyboard plays notes as soon as the
// plugin is loaded, no click required first.
class ComputerKeyboardBar : public juce::Component,
                             private juce::Timer
{
public:
    explicit ComputerKeyboardBar (ClaudeVSTAudioProcessor& processorToUse);
    ~ComputerKeyboardBar() override;

    void paint (juce::Graphics& g) override;

private:
    struct KeyMapping { int keyCode; int semitoneOffset; };
    static const std::array<KeyMapping, 33>& getKeyMap();

    void timerCallback() override;
    void shiftOctave (int direction) noexcept;
    void allNotesOff() noexcept;

    ClaudeVSTAudioProcessor& processorRef;
    int baseNote = 43;   // 'Z' key - chosen so 'Q' (offset 17) lands on MIDI 60, middle C
    std::array<bool, 33> keyWasDown {};
    bool pageUpWasDown = false, pageDownWasDown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ComputerKeyboardBar)
};

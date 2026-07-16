#include "ComputerKeyboardBar.h"
#include "UI/ClaudeVSTLookAndFeel.h"

const std::array<ComputerKeyboardBar::KeyMapping, 33>& ComputerKeyboardBar::getKeyMap()
{
    // 20 white keys (Z lowest -> P highest) at consecutive real white-key
    // semitone offsets (the C-D-E-F-G-A-B pattern repeated upward, not
    // wrapped back to two overlapping octaves), then 13 black keys filling
    // only the gaps that have a real black key on a piano - E-F and B-C
    // never get one, and those physical key positions (F, J on the home
    // row; 4, 8 on the number row) are left out of the map entirely, along
    // with A and 1 (nothing sits to the left of Z/Q for them to fill in
    // for), so every mapped black key lines up above the correct gap
    // between two white keys instead of being packed in with no spacing.
    static const std::array<KeyMapping, 33> map { {
        { 'Z', 0 }, { 'X', 2 }, { 'C', 4 }, { 'V', 5 }, { 'B', 7 }, { 'N', 9 }, { 'M', 10 },
        { ',', 12 }, { '.', 14 }, { '/', 16 },
        { 'Q', 17 }, { 'W', 19 }, { 'E', 21 }, { 'R', 22 },
        { 'T', 24 }, { 'Y', 26 }, { 'U', 28 },
        { 'I', 29 }, { 'O', 31 }, { 'P', 33 },

        { 'S', 1 }, { 'D', 3 }, { 'G', 6 }, { 'H', 8 }, { 'K', 11 }, { 'L', 13 },
        { '2', 18 }, { '3', 20 }, { '5', 23 }, { '6', 25 }, { '7', 27 }, { '9', 30 }, { '0', 32 },
    } };

    return map;
}

ComputerKeyboardBar::ComputerKeyboardBar (ClaudeVSTAudioProcessor& processorToUse)
    : processorRef (processorToUse)
{
    startTimerHz (100);
}

ComputerKeyboardBar::~ComputerKeyboardBar()
{
    allNotesOff();
}

void ComputerKeyboardBar::paint (juce::Graphics& g)
{
    g.fillAll (ClaudeVSTLookAndFeel::panelColour);

    auto middleCNote = baseNote + 17;   // 'Q' key
    auto octaveNumber = middleCNote / 12 - 1;   // MIDI 60 -> octave 4, standard convention
    juce::String status = "Computer keyboard: ON - white Z..P, black S D G H K L / 2 3 5 6 7 9 0 - "
                           "Q = middle C, Octave " + juce::String (octaveNumber) + " (Page Up/Down)";

    g.setColour (ClaudeVSTLookAndFeel::accentColour);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText (status, getLocalBounds().reduced (8, 0), juce::Justification::centredLeft);
}

void ComputerKeyboardBar::shiftOctave (int direction) noexcept
{
    allNotesOff();

    auto newBase = baseNote + direction * 12;
    if (newBase >= 0 && newBase + 33 <= 127)
        baseNote = newBase;

    repaint();
}

void ComputerKeyboardBar::allNotesOff() noexcept
{
    auto& map = getKeyMap();
    for (size_t i = 0; i < map.size(); ++i)
    {
        if (keyWasDown[i])
        {
            processorRef.keyboardState.noteOff (1, juce::jlimit (0, 127, baseNote + map[i].semitoneOffset), 0.0f);
            keyWasDown[i] = false;
        }
    }
}

void ComputerKeyboardBar::timerCallback()
{
    auto pageUpIsDown = juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::pageUpKey);
    if (pageUpIsDown && ! pageUpWasDown)
        shiftOctave (1);
    pageUpWasDown = pageUpIsDown;

    auto pageDownIsDown = juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::pageDownKey);
    if (pageDownIsDown && ! pageDownWasDown)
        shiftOctave (-1);
    pageDownWasDown = pageDownIsDown;

    auto& map = getKeyMap();
    for (size_t i = 0; i < map.size(); ++i)
    {
        auto isDown = juce::KeyPress::isKeyCurrentlyDown (map[i].keyCode);
        auto note = juce::jlimit (0, 127, baseNote + map[i].semitoneOffset);

        if (isDown && ! keyWasDown[i])
            processorRef.keyboardState.noteOn (1, note, 0.85f);
        else if (! isDown && keyWasDown[i])
            processorRef.keyboardState.noteOff (1, note, 0.0f);

        keyWasDown[i] = isDown;
    }
}

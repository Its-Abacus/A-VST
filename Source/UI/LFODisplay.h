#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "../DSP/Modulation/LFO.h"
#include "../DSP/Modulation/CustomLfoShape.h"

// Preview of an LFO's waveform shape (Sine/Triangle/Square/Saw/Random S&H),
// redrawn when the Shape parameter changes - shows 2 cycles for context and
// recomputes the shape's formula directly rather than driving an actual LFO
// instance, since a preview doesn't need (or want) real phase/random state.
//
// When Shape is set to Custom, this becomes an editor instead of a preview:
// click-and-drag paints a new curve directly into the shared CustomLfoShape
// table (one cycle only, for precision - see drawSegment()), and every
// voice's LFO for this slot picks up the change on its next block. Double-
// click resets the curve back to a plain sine.
class LFODisplay : public juce::Component,
                    private juce::Timer
{
public:
    LFODisplay (juce::AudioProcessorValueTreeState& stateToUse, juce::String shapeParamId, CustomLfoShape& customShapeToUse);
    ~LFODisplay() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    bool isCustomShapeActive() const;
    void drawSegment (juce::Point<float> from, juce::Point<float> to);

    juce::AudioProcessorValueTreeState& state;
    juce::String shapeId;
    CustomLfoShape& customShape;
    int lastShapeIndex = -1;
    juce::Point<float> lastDragPosition;
};

#include "DSP/Modulation/CustomLfoShape.h"
#include "DSP/Modulation/LFO.h"
#include <juce_core/juce_core.h>
#include <cmath>

class CustomLfoShapeTests : public juce::UnitTest
{
public:
    CustomLfoShapeTests() : juce::UnitTest ("Custom LFO shape") {}

    void runTest() override
    {
        beginTest ("Default shape is a sine, within bounds");
        {
            CustomLfoShape shape;
            for (int i = 0; i < CustomLfoShape::numPoints; ++i)
                expect (shape.getPoint (i) >= -1.0f && shape.getPoint (i) <= 1.0f);
            expectWithinAbsoluteError (shape.getPoint (0), 0.0f, 0.001f);
        }

        beginTest ("setPoint/getPoint round-trip, clamped to [-1, 1]");
        {
            CustomLfoShape shape;
            shape.setPoint (5, 0.5f);
            expectWithinAbsoluteError (shape.getPoint (5), 0.5f, 0.0001f);
            shape.setPoint (10, 3.0f);
            expectWithinAbsoluteError (shape.getPoint (10), 1.0f, 0.0001f);
            shape.setPoint (10, -3.0f);
            expectWithinAbsoluteError (shape.getPoint (10), -1.0f, 0.0001f);
        }

        beginTest ("getInterpolated linearly blends between adjacent points and wraps");
        {
            CustomLfoShape shape;
            for (int i = 0; i < CustomLfoShape::numPoints; ++i)
                shape.setPoint (i, 0.0f);
            shape.setPoint (0, 0.0f);
            shape.setPoint (1, 1.0f);

            auto halfway = 0.5f / (float) CustomLfoShape::numPoints;
            expectWithinAbsoluteError (shape.getInterpolated (halfway), 0.5f, 0.01f);
            expectWithinAbsoluteError (shape.getInterpolated (1.0f), shape.getInterpolated (0.0f), 0.0001f);
        }

        beginTest ("reset() restores the default sine");
        {
            CustomLfoShape shape;
            shape.setPoint (0, 0.9f);
            shape.reset();
            expectWithinAbsoluteError (shape.getPoint (0), 0.0f, 0.001f);
        }

        beginTest ("toCsv/fromCsv round-trips exactly");
        {
            CustomLfoShape shape;
            for (int i = 0; i < CustomLfoShape::numPoints; ++i)
                shape.setPoint (i, std::sin ((float) i));

            auto csv = shape.toCsv();

            CustomLfoShape restored;
            restored.fromCsv (csv);

            for (int i = 0; i < CustomLfoShape::numPoints; ++i)
                expectWithinAbsoluteError (restored.getPoint (i), shape.getPoint (i), 0.0001f);
        }

        beginTest ("fromCsv ignores malformed input, leaving the shape untouched");
        {
            CustomLfoShape shape;
            shape.setPoint (0, 0.42f);
            shape.fromCsv ("not,the,right,number,of,points");
            expectWithinAbsoluteError (shape.getPoint (0), 0.42f, 0.0001f);
            shape.fromCsv ({});
            expectWithinAbsoluteError (shape.getPoint (0), 0.42f, 0.0001f);
        }

        beginTest ("LFO reads from its custom shape source when shape == custom");
        {
            CustomLfoShape shape;
            for (int i = 0; i < CustomLfoShape::numPoints; ++i)
                shape.setPoint (i, i < CustomLfoShape::numPoints / 2 ? 1.0f : -1.0f);

            LFO lfo;
            lfo.setCustomShapeSource (&shape);
            lfo.setShape (LfoShape::custom);

            auto value = lfo.advanceAndGetValue (1, 44100.0, 1.0);
            expect (value > 0.9f, "Expected a value close to the custom shape's first point");
        }
    }
};

static CustomLfoShapeTests customLfoShapeTests;

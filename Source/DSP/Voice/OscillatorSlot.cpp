#include "OscillatorSlot.h"
#include <cmath>

OscillatorSlot::OscillatorSlot (std::shared_ptr<const WavetableGenerator::MipmappedWavetable> tableSet)
{
    oscillators.reserve ((size_t) maxUnisonVoices);
    for (int i = 0; i < maxUnisonVoices; ++i)
        oscillators.emplace_back (tableSet);
}

void OscillatorSlot::reset() noexcept
{
    for (auto& osc : oscillators)
        osc.reset();
}

void OscillatorSlot::setBaseFrequency (float noteFrequencyHz, double sampleRate) noexcept
{
    baseFrequencyHz = noteFrequencyHz;
    currentSampleRate = sampleRate;
}

void OscillatorSlot::setParams (const OscillatorSlotParams& p) noexcept
{
    activeVoices = juce::jlimit (1, maxUnisonVoices, p.unisonVoices);

    auto transposeSemitones = (float) (p.octave * 12 + p.semitone) + p.fineCents / 100.0f;
    auto transposeRatio = std::pow (2.0f, transposeSemitones / 12.0f);
    auto levelScale = p.level / std::sqrt ((float) activeVoices);

    for (int i = 0; i < activeVoices; ++i)
    {
        auto normalizedPos = (activeVoices == 1) ? 0.0f
                                                   : ((float) i / (float) (activeVoices - 1)) * 2.0f - 1.0f;

        auto detuneCents = normalizedPos * p.unisonDetuneCents;
        auto detuneRatio = std::pow (2.0f, detuneCents / 1200.0f);
        auto freq = baseFrequencyHz * transposeRatio * detuneRatio;

        auto& osc = oscillators[(size_t) i];
        osc.setFrequency (freq, currentSampleRate);
        osc.setMorphPosition (p.waveSelect, p.morph);

        auto voicePan = juce::jlimit (-1.0f, 1.0f, p.pan + normalizedPos * p.unisonWidth);
        auto angle = (voicePan + 1.0f) * juce::MathConstants<float>::pi / 4.0f;
        voiceGainLeft[(size_t) i]  = levelScale * std::cos (angle);
        voiceGainRight[(size_t) i] = levelScale * std::sin (angle);
    }
}

void OscillatorSlot::renderAdd (float& outLeft, float& outRight) noexcept
{
    for (int i = 0; i < activeVoices; ++i)
    {
        auto sample = oscillators[(size_t) i].getNextSample();
        outLeft  += sample * voiceGainLeft[(size_t) i];
        outRight += sample * voiceGainRight[(size_t) i];
    }
}

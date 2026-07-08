#pragma once

#include <JuceHeader.h>
#include "BiquadShelves.h"

/**
 * ToneStack — 3-band EQ (Bass shelf -> Mid peak -> Treble shelf).
 * Bass/Treble shelves are delegated to BiquadShelves; the variable mid peak
 * filter (250–6000 Hz, Q=0.9, ±12 dB) lives here since it isn't a shelf.
 */
class ToneStack
{
public:
    ToneStack() = default;

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        shelves.prepare (spec);
        for (auto& f : midFilters)
            f.reset();
        updateMidFilter();
    }

    void reset()
    {
        shelves.reset();
        for (auto& f : midFilters)
            f.reset();
    }

    /**
     * bassVal / trebleVal / midGainVal: normalised in [-1, +1] (mapped to ±12 dB).
     * midFreqVal: normalised in [0, 1] (mapped to 250–6000 Hz by the caller's plumbing).
     */
    void setParameters (float bassVal, float trebleVal, float midGainVal, float midFreqVal)
    {
        shelves.setBassGain   (bassVal);
        shelves.setTrebleGain (trebleVal);
        if (midGainVal != midGain || midFreqVal != midFreq)
        {
            midGain = midGainVal;
            midFreq = midFreqVal;
            updateMidFilter();
        }
    }

    float processSample (float input, int channel) noexcept
    {
        jassert (channel >= 0 && channel < 2);

        // Order matches the original implementation: Bass -> Mid -> Treble.
        float s = shelves.processBass (input, channel);
        s = midFilters[channel].processSingleSampleRaw (s);
        s = shelves.processTreble (s, channel);
        return s;
    }

private:
    void updateMidFilter()
    {
        const float midGainDb = midGain * 12.0f;
        const float midFreqHz = 250.0f + (midFreq * 5750.0f); // Map 0-1 to 250–6000 Hz
        const double safeFreqHz = juce::jmin ((double) midFreqHz, sampleRate * 0.45);

        auto coeffs = juce::IIRCoefficients::makePeakFilter (
            sampleRate, safeFreqHz, 0.9, juce::Decibels::decibelsToGain (midGainDb));

        for (auto& f : midFilters)
            f.setCoefficients (coeffs);
    }

    double sampleRate = 44100.0;
    float  midGain    = 0.0f;
    float  midFreq    = 0.5f;

    BiquadShelves shelves;
    std::array<juce::IIRFilter, 2> midFilters;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToneStack)
};

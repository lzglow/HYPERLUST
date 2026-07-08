#pragma once

#include <JuceHeader.h>

/**
 * BiquadShelves — stereo low-shelf + high-shelf pair (juce::IIRFilter).
 *
 * Spec: bass shelf ±12 dB pivoting at 100 Hz, treble shelf ±12 dB pivoting at
 * 6 kHz, both Q≈0.707. Bass and treble are exposed as separate process steps
 * so callers can sandwich a mid peak filter between them (preserving the
 * original Bass → Mid → Treble signal ordering).
 *
 * Gains are accepted as normalised floats in [-1, +1] mapping linearly to ±12 dB.
 */
class BiquadShelves
{
public:
    static constexpr double bassPivotHz   = 100.0;
    static constexpr double treblePivotHz = 6000.0;

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        reset();
        updateBass();
        updateTreble();
    }

    void reset()
    {
        for (auto& f : bassFilters)   f.reset();
        for (auto& f : trebleFilters) f.reset();
    }

    void setBassGain   (float norm) { if (norm != bassGain)   { bassGain   = norm; updateBass();   } }
    void setTrebleGain (float norm) { if (norm != trebleGain) { trebleGain = norm; updateTreble(); } }

    float processBass   (float input, int channel) noexcept
    {
        jassert (channel >= 0 && channel < 2);
        return bassFilters[channel].processSingleSampleRaw (input);
    }

    float processTreble (float input, int channel) noexcept
    {
        jassert (channel >= 0 && channel < 2);
        return trebleFilters[channel].processSingleSampleRaw (input);
    }

private:
    void updateBass()
    {
        double freq = std::min (bassPivotHz, sampleRate * 0.45);
        auto coeffs = juce::IIRCoefficients::makeLowShelf (
            sampleRate, freq, 0.707,
            juce::Decibels::decibelsToGain (bassGain * 12.0f));

        for (auto& f : bassFilters)
            f.setCoefficients (coeffs);
    }

    void updateTreble()
    {
        double freq = std::min (treblePivotHz, sampleRate * 0.45);
        auto coeffs = juce::IIRCoefficients::makeHighShelf (
            sampleRate, freq, 0.707,
            juce::Decibels::decibelsToGain (trebleGain * 12.0f));

        for (auto& f : trebleFilters)
            f.setCoefficients (coeffs);
    }

    double sampleRate = 44100.0;
    float  bassGain   = 0.0f;
    float  trebleGain = 0.0f;

    std::array<juce::IIRFilter, 2> bassFilters;
    std::array<juce::IIRFilter, 2> trebleFilters;
};

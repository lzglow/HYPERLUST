#pragma once

#include <JuceHeader.h>

/**
 * MSEncoder — mid/side stereo width.
 * Spec §5: encode L/R → M/S, scale side by width factor (0–2.0), decode back.
 *   width=0%   → side=0  → mono sum
 *   width=100% → unity   → unchanged
 *   width=200% → side×2  → wide+
 * Mono buffers pass through untouched. Width is per-sample smoothed.
 */
class MSEncoder
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        smoothedWidth.reset (spec.sampleRate, 0.02); // 20 ms smoothing
        smoothedWidth.setCurrentAndTargetValue (1.0f);
    }

    void reset()
    {
        smoothedWidth.setCurrentAndTargetValue (smoothedWidth.getTargetValue());
    }

    /** Set width as a percentage (0–200). 100 = neutral. */
    void setWidth (float widthPercent)
    {
        smoothedWidth.setTargetValue (juce::jlimit (0.0f, 200.0f, widthPercent) / 100.0f);
    }

    /** In-place process. Stereo only; mono buffers are left alone. */
    void process (juce::AudioBuffer<float>& buffer)
    {
        if (buffer.getNumChannels() < 2)
        {
            // Still advance smoothing so a later layout change doesn't snap.
            const int numSamples = buffer.getNumSamples();
            for (int n = 0; n < numSamples; ++n)
                smoothedWidth.getNextValue();
            return;
        }

        auto* left  = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);
        const int numSamples = buffer.getNumSamples();

        for (int n = 0; n < numSamples; ++n)
        {
            const float w   = smoothedWidth.getNextValue();
            const float mid  = (left[n] + right[n]) * 0.5f;
            const float side = (left[n] - right[n]) * 0.5f * w;

            left[n]  = mid + side;
            right[n] = mid - side;
        }
    }

private:
    juce::LinearSmoothedValue<float> smoothedWidth;
};

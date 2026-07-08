#pragma once

#include <JuceHeader.h>

/**
 * MicroDelay — sub-millisecond fractional delay used by the Phase Dial.
 * Maps 0–360° to 0–1 ms (one period at ~1 kHz), per spec §5 / signal flow.
 * Linear interpolation; per-sample smoothed delay length to avoid zipper noise
 * during parameter sweeps. Reports zero added latency to the host.
 */
class MicroDelay
{
public:
    static constexpr float maxDelayMs = 1.0f; // 360° ≈ 1 ms (1 kHz period)

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;

        const int maxSamples = static_cast<int> (std::ceil (maxDelayMs * 0.001 * sampleRate)) + 4;
        delayLine.setMaximumDelayInSamples (maxSamples);
        delayLine.prepare (spec);
        delayLine.reset();

        smoothedDelay.reset (sampleRate, 0.02); // 20 ms smoothing
        smoothedDelay.setCurrentAndTargetValue (0.0f);
    }

    void reset()
    {
        delayLine.reset();
        smoothedDelay.setCurrentAndTargetValue (0.0f);
    }

    /** Set delay from phase degrees (0–360). */
    void setDegrees (float degrees)
    {
        const float clamped = juce::jlimit (0.0f, 360.0f, degrees);
        const float ms      = (clamped / 360.0f) * maxDelayMs;
        const float samples = ms * 0.001f * static_cast<float> (sampleRate);
        smoothedDelay.setTargetValue (samples);
    }

    /** In-place process across all channels. Smoothed delay advances per sample. */
    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples  = buffer.getNumSamples();

        for (int n = 0; n < numSamples; ++n)
        {
            const float d = smoothedDelay.getNextValue();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);
                delayLine.pushSample (ch, data[n]);
                data[n] = delayLine.popSample (ch, d, true);
            }
        }
    }

private:
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    juce::LinearSmoothedValue<float> smoothedDelay;
    double sampleRate = 44100.0;
};

#pragma once

#include <JuceHeader.h>

/**
 * SafetyLimiter — transparent soft-ceiling output limiter.
 *
 * Spec §5: zero look-ahead, transparent at nominal levels, fast release,
 * bypassed when off. Wraps juce::dsp::Limiter with our chosen ceiling and
 * release time so the processor only deals with on/off + process().
 */
class SafetyLimiter
{
public:
    static constexpr float thresholdDb = -0.3f; // Soft ceiling at -0.3 dBFS
    static constexpr float releaseMs   = 50.0f; // Fast release; transparent on transients

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        limiter.prepare (spec);
        limiter.setThreshold (thresholdDb);
        limiter.setRelease (releaseMs);
    }

    void reset() { limiter.reset(); }

    void setEnabled (bool e) noexcept { enabled = e; }
    bool isEnabled() const noexcept   { return enabled; }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (! enabled)
            return;

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        limiter.process (ctx);
    }

private:
    juce::dsp::Limiter<float> limiter;
    bool enabled = false;
};

#pragma once
#include <JuceHeader.h>

/**
 * Guitar noise gate: fast envelope follower → hysteresis → attack / hold /
 * release state machine → smoothed gain reduction.
 *
 * Linked stereo: mono sidechain (L+R) through optional HPF/LPF for frequency-
 * selective detection; gain applied uniformly to all channels.
 * Zero latency. All allocation in prepare(); processBlock() is lock-free.
 */
class NoiseGate
{
public:
    enum class GateMode { Hard, Soft, Expander };

    NoiseGate() noexcept = default;

    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    void setEnabled      (bool on)  noexcept { enabled      = on; }
    void setThresholdDb  (float db) noexcept { thresholdDb  = db; }
    void setReductionDb  (float db) noexcept { reductionDb  = db; }
    void setAttackMs     (float ms) noexcept;
    void setHoldMs       (float ms) noexcept { holdMs       = ms; }
    void setReleaseMs    (float ms) noexcept;
    void setHysteresisDb (float db) noexcept { hysteresisDb = db; }
    void setGateMode     (GateMode m) noexcept { gateMode = m; }

    void setOutputDb (float db) noexcept
    {
        outputGainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (db));
    }

    void setSidechainHPF (float hz) noexcept
    {
        if (hz == scHPFHz) return;
        scHPFHz = hz;
        scHPFFilter.setCoefficients (
            juce::IIRCoefficients::makeHighPass (sampleRate, safeSidechainHz (hz), 0.707));
    }

    void setSidechainLPF (float hz) noexcept
    {
        if (hz == scLPFHz) return;
        scLPFHz = hz;
        scLPFFilter.setCoefficients (
            juce::IIRCoefficients::makeLowPass (sampleRate, safeSidechainHz (hz), 0.707));
    }

    /** Called once per block from the processor with fresh host transport info. */
    void setHostTempo (double bpm, bool syncOn, int divisionIndex) noexcept;

    void processBlock (juce::AudioBuffer<float>& buffer);

private:
    enum class State { Closed, Attack, Hold, Release };

    float gainFloor() const noexcept
    {
        return juce::Decibels::decibelsToGain (-std::abs (reductionDb));
    }

    static float msToCoeff (float ms, double sr) noexcept
    {
        return 1.0f - std::exp (-1.0f / std::max (1.0f, ms * 0.001f * static_cast<float> (sr)));
    }

    // Sidechain HPF/LPF cutoffs (20-400Hz, 1000-12000Hz) can exceed Nyquist at low
    // project sample rates (e.g. 8000/11025Hz), producing invalid IIR coefficients.
    // Clamp with headroom below the exact Nyquist point.
    double safeSidechainHz (float hz) const noexcept
    {
        return juce::jmin ((double)hz, sampleRate * 0.45);
    }

    bool  enabled      = false;
    float thresholdDb  = -40.0f;
    float reductionDb  = 40.0f;
    float attackMs     = 5.0f;
    float holdMs       = 100.0f;
    float releaseMs    = 250.0f;
    float hysteresisDb = 3.0f;
    GateMode gateMode  = GateMode::Soft;

    bool   syncOn     = false;
    int    divIndex   = 1;        // 0=1/4  1=1/8  2=1/16  3=1/32
    double currentBpm = 120.0;

    double sampleRate = 44100.0;

    float gateAttackCoeff  = 0.0f;
    float gateReleaseCoeff = 0.0f;
    float envAttackCoeff   = 0.0f;
    float envReleaseCoeff  = 0.0f;

    float envelopeL = 0.0f;
    float envelopeR = 0.0f;

    State state           = State::Closed;
    float currentGain     = 0.0f;
    int   holdSamplesLeft = 0;

    // Sidechain filters — mono sum of L+R for frequency-selective detection
    juce::IIRFilter scHPFFilter;
    juce::IIRFilter scLPFFilter;
    float scHPFHz = 80.0f;
    float scLPFHz = 8000.0f;

    // Post-gate output trim — makeup gain, smoothed to prevent automation clicks
    juce::SmoothedValue<float> outputGainSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoiseGate)
};

#include "NoiseGate.h"

void NoiseGate::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    // Envelope follower: 0.5 ms attack, 30 ms release.
    envAttackCoeff  = msToCoeff (0.5f,  sampleRate);
    envReleaseCoeff = msToCoeff (30.0f, sampleRate);

    gateAttackCoeff  = msToCoeff (attackMs,  sampleRate);
    gateReleaseCoeff = msToCoeff (releaseMs, sampleRate);

    // Sidechain filters — defaults: 80 Hz HPF, 8 kHz LPF
    scHPFFilter.setCoefficients (
        juce::IIRCoefficients::makeHighPass (sampleRate, safeSidechainHz (scHPFHz), 0.707));
    scLPFFilter.setCoefficients (
        juce::IIRCoefficients::makeLowPass  (sampleRate, safeSidechainHz (scLPFHz), 0.707));

    // Output trim smoother — 20 ms ramp, initialised to unity gain
    outputGainSmoothed.reset (sampleRate, 0.02);
    outputGainSmoothed.setCurrentAndTargetValue (1.0f);

    reset();
}

void NoiseGate::reset()
{
    envelopeL     = 0.0f;
    envelopeR     = 0.0f;
    state         = State::Closed;
    currentGain   = 1.0f;   // start open — state machine closes naturally on first block
    holdSamplesLeft = 0;
    scHPFFilter.reset();
    scLPFFilter.reset();
}

void NoiseGate::setAttackMs (float ms) noexcept
{
    attackMs        = ms;
    gateAttackCoeff = msToCoeff (ms, sampleRate);
}

void NoiseGate::setReleaseMs (float ms) noexcept
{
    releaseMs        = ms;
    gateReleaseCoeff = msToCoeff (ms, sampleRate);
}

void NoiseGate::setHostTempo (double bpm, bool syncOn_, int divisionIndex) noexcept
{
    currentBpm = (bpm > 20.0) ? bpm : 120.0;
    syncOn     = syncOn_;
    divIndex   = juce::jlimit (0, 3, divisionIndex);
}

void NoiseGate::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (! enabled)
        return;

    const int numCh  = buffer.getNumChannels();
    const int numSmp = buffer.getNumSamples();
    if (numCh == 0 || numSmp == 0)
        return;

    // ── Derive effective hold / release timing ────────────────────────────────
    float effectiveHoldMs    = holdMs;
    float effectiveReleaseMs = releaseMs;

    if (syncOn)
    {
        // Division index → beats per note (1/4=1.0, 1/8=0.5, 1/16=0.25, 1/32=0.125)
        constexpr double kDivMult[] = { 1.0, 0.5, 0.25, 0.125 };
        double quarterMs     = 60000.0 / currentBpm;
        double noteMs        = quarterMs * kDivMult[divIndex];
        effectiveHoldMs      = static_cast<float> (noteMs);
        effectiveReleaseMs   = static_cast<float> (noteMs * 2.0);
    }

    const int holdTotal = std::max (1, juce::roundToInt (
        effectiveHoldMs * 0.001f * static_cast<float> (sampleRate)));

    // Release coeff may be re-derived when sync is on (tempo may change)
    const float relCoeff = syncOn ? msToCoeff (effectiveReleaseMs, sampleRate)
                                  : gateReleaseCoeff;

    const float openThr = juce::Decibels::decibelsToGain (thresholdDb + hysteresisDb);
    const float floor   = gainFloor();

    const float threshLin = juce::Decibels::decibelsToGain (thresholdDb);

    // ── Per-sample processing ─────────────────────────────────────────────────
    for (int s = 0; s < numSmp; ++s)
    {
        // Sidechain: mono sum → HPF → LPF for frequency-selective detection
        float scSample = buffer.getSample (0, s);
        if (numCh > 1) scSample = (scSample + buffer.getSample (1, s)) * 0.5f;
        scSample = scHPFFilter.processSingleSampleRaw (scSample);
        scSample = scLPFFilter.processSingleSampleRaw (scSample);
        const float absEnv = std::abs (scSample);

        // Envelope follower on sidechain signal
        envelopeL = (absEnv > envelopeL)
                    ? envelopeL + envAttackCoeff  * (absEnv - envelopeL)
                    : envelopeL - envReleaseCoeff * envelopeL;
        envelopeR = envelopeL;   // mono sidechain — linked stereo

        const float env = envelopeL;

        // ── Gate mode selection ───────────────────────────────────────────────
        if (gateMode == GateMode::Expander)
        {
            // Continuous downward expansion: no state machine.
            // Gain scales linearly from floor (at silence) to 1.0 (at threshold).
            if (env >= threshLin)
                currentGain = 1.0f;
            else
                currentGain = juce::jlimit (floor, 1.0f,
                    floor + (1.0f - floor) * (threshLin > 0.0f ? env / threshLin : 1.0f));
        }
        else
        {
            // State machine (Hard or Soft)
            float targetGain = floor;

            switch (state)
            {
                case State::Closed:
                    targetGain = floor;
                    if (env >= openThr)
                        state = State::Attack;
                    break;

                case State::Attack:
                    targetGain = 1.0f;
                    if (currentGain >= 0.999f)
                    {
                        currentGain     = 1.0f;
                        state           = State::Hold;
                        holdSamplesLeft = holdTotal;
                    }
                    break;

                case State::Hold:
                    targetGain = 1.0f;
                    if (env >= openThr)
                        holdSamplesLeft = holdTotal;
                    else if (--holdSamplesLeft <= 0)
                        state = State::Release;
                    break;

                case State::Release:
                    targetGain = floor;
                    if (env >= openThr)
                    {
                        state      = State::Attack;
                        targetGain = 1.0f;
                    }
                    else if (currentGain <= floor + 1e-4f)
                    {
                        currentGain = floor;
                        state       = State::Closed;
                    }
                    break;
            }

            if (gateMode == GateMode::Hard)
                currentGain = targetGain;   // instant snap — no smoothing
            else
            {
                const float coeff = (targetGain > currentGain) ? gateAttackCoeff : relCoeff;
                currentGain += coeff * (targetGain - currentGain);
            }
        }

        // Apply gain to every channel
        for (int ch = 0; ch < numCh; ++ch)
            buffer.setSample (ch, s, buffer.getSample (ch, s) * currentGain);
    }

    // Post-gate output trim — makeup gain, smoothed across block
    {
        const float startG = outputGainSmoothed.getCurrentValue();
        const float endG   = outputGainSmoothed.skip (numSmp);
        for (int ch = 0; ch < numCh; ++ch)
            buffer.applyGainRamp (ch, 0, numSmp, startG, endG);
    }
}

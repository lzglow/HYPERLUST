#include "SpectralGranularGate.h"

SpectralGranularGate::SpectralGranularGate()
{
    // Build Hann analysis window
    for (int k = 0; k < kFFTSize; ++k)
        hannWin[k] = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi
                                               * static_cast<float> (k)
                                               / static_cast<float> (kFFTSize)));
}

void SpectralGranularGate::prepare (const juce::dsp::ProcessSpec& ps)
{
    sampleRate = ps.sampleRate;
    reset();
}

void SpectralGranularGate::reset()
{
    for (auto& s : spec)
        s.reset();

    granHopCtr   = 0;
    granEnvPos   = 0;
    granGrainDur = 0;
    granRate     = static_cast<int> (sampleRate * 0.1);
    granGateOpen = false;
}

// ── helpers ──────────────────────────────────────────────────────────────────

int SpectralGranularGate::rateInSamples() const noexcept
{
    if (syncOn)
    {
        // divisions: 0=1/4  1=1/8  2=1/16  3=1/32
        static constexpr double divBeats[] = { 1.0, 0.5, 0.25, 0.125 };
        const double idx  = juce::jlimit (0, 3, syncDivIndex);
        const double beat = divBeats[static_cast<int> (idx)];
        const double bps  = currentBpm / 60.0;
        return juce::jmax (64, static_cast<int> (sampleRate * beat / bps));
    }
    return juce::jmax (64, static_cast<int> (sampleRate * rateMs * 0.001));
}

int SpectralGranularGate::grainSizeInSamples() const noexcept
{
    const int rate = rateInSamples();
    const int gsz  = static_cast<int> (sampleRate * grainSizeMs * 0.001);
    return juce::jlimit (64, rate, gsz);
}

// ── main process ─────────────────────────────────────────────────────────────

void SpectralGranularGate::processBlock (juce::AudioBuffer<float>& buffer)
{
    if (mode == Off)
        return;

    if (mode == Spectral)
        processSpectral (buffer);
    else
        processGranular (buffer);
}

// ── spectral gate (STFT overlap-add) ─────────────────────────────────────────

void SpectralGranularGate::processSpectral (juce::AudioBuffer<float>& buffer)
{
    const int numCh      = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    const float thresh   = juce::Decibels::decibelsToGain (thresholdDb);

    // Normalization for Hann^2 OLA at 75% overlap with unnormalised JUCE FFT.
    // sum_m hann^2[n - m*kHop] = 1.5 for all n  →  scale = 1 / (kFFTSize * 1.5)
    static constexpr float kScale = 1.0f / (static_cast<float> (kFFTSize) * 1.5f);

    // Temporal smoothing coefficient — applied per FFT frame to each bin's gate gain.
    // Prevents zipper noise when bins rapidly switch between gated/ungated state.
    // coeff = 0: no smoothing (hard gate). coeff → 1: infinite smoothing (gate frozen).
    const float frameRate   = static_cast<float> (sampleRate) / static_cast<float> (kHop);
    const float smoothCoeff = (smoothingMs > 0.0f)
        ? std::exp (-1.0f / (smoothingMs * 0.001f * frameRate))
        : 0.0f;

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto& s    = spec[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float inSample = data[i];

            // 1. Push into circular input FIFO
            s.fifo[s.fifoPos] = inSample;
            s.fifoPos = (s.fifoPos + 1) & (kFFTSize - 1);

            // 2. Read from circular OLA output, clear the slot
            const float outSample = s.outWin[s.outPos];
            s.outWin[s.outPos] = 0.0f;
            s.outPos = (s.outPos + 1) & (kFFTSize - 1);

            // 3. Process a new FFT frame every kHop samples
            if (++s.hopCtr >= kHop)
            {
                s.hopCtr = 0;

                // 3a. Gather last kFFTSize samples (with Hann window)
                for (int k = 0; k < kFFTSize; ++k)
                {
                    const int idx       = (s.fifoPos + k) & (kFFTSize - 1);
                    s.fftBuf[k]           = s.fifo[idx] * hannWin[k];
                    s.fftBuf[k + kFFTSize] = 0.0f;
                }

                // 3b. Forward FFT (unnormalised)
                fft.performRealOnlyForwardTransform (s.fftBuf.data(), false);

                // 3c. Magnitude-threshold gate with temporal smoothing.
                // Each bin computes a target gain (linear ramp below thresh), then
                // blends it with the previous frame's gain via smoothCoeff. This removes
                // zipper artifacts on sustained notes near the threshold.
                for (int k = 0; k <= kFFTSize; k += 2)
                {
                    const int   binIdx = k / 2;
                    const float re     = s.fftBuf[k];
                    const float im     = s.fftBuf[k + 1];
                    const float mag    = std::sqrt (re * re + im * im);

                    // Target gain: 1 if above threshold, linear ramp if below
                    const float target = (mag > 0.0f && mag < thresh)
                                         ? mag / thresh
                                         : 1.0f;

                    // Smooth toward target
                    const float g = smoothCoeff * s.prevGains[binIdx]
                                  + (1.0f - smoothCoeff) * target;
                    s.prevGains[binIdx] = g;

                    s.fftBuf[k]     = re * g;
                    s.fftBuf[k + 1] = im * g;
                }

                // 3d. Inverse FFT (unnormalised)
                fft.performRealOnlyInverseTransform (s.fftBuf.data());

                // 3e. Overlap-add with synthesis Hann window
                for (int k = 0; k < kFFTSize; ++k)
                {
                    const int idx = (s.outPos + k) & (kFFTSize - 1);
                    s.outWin[idx] += s.fftBuf[k] * hannWin[k] * kScale;
                }
            }

            // 4. Wet/dry blend
            data[i] = inSample * (1.0f - mixAmount) + outSample * mixAmount;
        }
    }
}

// ── granular gate (rhythmic open/close with Hann envelope) ───────────────────

void SpectralGranularGate::processGranular (juce::AudioBuffer<float>& buffer)
{
    const int numCh      = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    // Cache rate and grain size once per block (avoids per-sample division)
    const int rateSamples  = rateInSamples();
    const int grainSamples = grainSizeInSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        // Open gate at start of each period
        if (granHopCtr == 0)
        {
            granGateOpen = true;
            granEnvPos   = 0;
            granGrainDur = grainSamples;
            granRate     = rateSamples;
        }

        // Hann envelope within the open grain
        float envelope = 0.0f;
        if (granGateOpen && granEnvPos < granGrainDur)
        {
            envelope = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi
                                                  * static_cast<float> (granEnvPos)
                                                  / static_cast<float> (granGrainDur)));
            ++granEnvPos;
            if (granEnvPos >= granGrainDur)
                granGateOpen = false;
        }

        // Apply envelope to all channels
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const float dry = data[i];
            const float wet = dry * envelope;
            data[i] = dry * (1.0f - mixAmount) + wet * mixAmount;
        }

        // Advance period counter
        granHopCtr = (granHopCtr + 1) % rateSamples;
    }
}

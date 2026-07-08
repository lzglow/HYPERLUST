#pragma once
#include <JuceHeader.h>

/**
 * SpectralGranularGate — dual-engine creative gate:
 *
 *  Spectral mode  — STFT-based per-bin magnitude thresholding.
 *                   1024-point FFT / 256-sample hop (75% overlap).
 *                   Reported latency: 256 samples (~5.8 ms @ 44.1 kHz).
 *
 *  Granular mode  — Rhythmic open/close gate with Hann envelope.
 *                   Rate can be free (ms) or locked to host BPM divisions.
 *
 *  Both modes blend wet with dry via the Mix parameter.
 */
class SpectralGranularGate
{
public:
    enum Mode { Off = 0, Spectral = 1, Granular = 2 };

    SpectralGranularGate();

    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    void setMode         (int m)    noexcept { mode        = static_cast<Mode> (m); }
    void setThresholdDb  (float db) noexcept { thresholdDb = db; }
    void setMix          (float pct) noexcept { mixAmount  = juce::jlimit (0.0f, 1.0f, pct * 0.01f); }
    void setSmoothing    (float ms)  noexcept { smoothingMs = juce::jlimit (0.0f, 50.0f, ms); }
    void setSync         (bool on)  noexcept { syncOn      = on; }
    void setRateMs       (float ms) noexcept { rateMs      = ms; }
    void setSyncDiv      (int div)  noexcept { syncDivIndex = div; }
    void setGrainSizeMs  (float ms) noexcept { grainSizeMs = ms; }
    void setHostTempo    (double bpm) noexcept { currentBpm = bpm; }

    int  getLatencySamples() const noexcept { return (mode == Spectral) ? kHop : 0; }

    void processBlock (juce::AudioBuffer<float>& buffer);

private:
    void processSpectral (juce::AudioBuffer<float>& buffer);
    void processGranular (juce::AudioBuffer<float>& buffer);

    int rateInSamples()      const noexcept;
    int grainSizeInSamples() const noexcept;

    // ── Common ────────────────────────────────────────────────────────────────
    Mode   mode         = Off;
    float  thresholdDb  = -40.0f;
    float  mixAmount    = 0.5f;
    float  smoothingMs  = 10.0f;
    bool   syncOn       = false;
    float  rateMs       = 100.0f;
    int    syncDivIndex = 2;      // 0=1/4  1=1/8  2=1/16  3=1/32
    float  grainSizeMs  = 50.0f;
    double currentBpm   = 120.0;
    double sampleRate   = 44100.0;

    // ── Spectral (STFT overlap-add) ───────────────────────────────────────────
    static constexpr int kOrder   = 10;             // 2^10 = 1024
    static constexpr int kFFTSize = 1 << kOrder;    // 1024
    static constexpr int kHop     = kFFTSize / 4;   // 256 (75% overlap)

    juce::dsp::FFT fft { kOrder };

    struct SpectralChannel
    {
        // Use = vector<float>(N, 0.0f) — braces would make a 2-element init-list
        std::vector<float> fifo      = std::vector<float> (kFFTSize,         0.0f);
        std::vector<float> outWin    = std::vector<float> (kFFTSize,         0.0f);
        std::vector<float> fftBuf    = std::vector<float> (kFFTSize * 2,     0.0f);
        // Per-bin gate gain from the previous frame — used for temporal smoothing
        // to prevent zippering when bins rapidly switch between gated/ungated.
        std::vector<float> prevGains = std::vector<float> (kFFTSize / 2 + 1, 1.0f);
        int fifoPos = 0;
        int outPos  = 0;
        int hopCtr  = 0;

        void reset()
        {
            std::fill (fifo.begin(),      fifo.end(),      0.0f);
            std::fill (outWin.begin(),    outWin.end(),    0.0f);
            std::fill (prevGains.begin(), prevGains.end(), 1.0f);
            fifoPos = outPos = hopCtr = 0;
        }
    };

    std::array<SpectralChannel, 2> spec;
    std::vector<float> hannWin = std::vector<float> (kFFTSize, 0.0f);

    // ── Granular (rhythmic open/close gate) ───────────────────────────────────
    int   granHopCtr     = 0;    // counts samples within current rate period
    int   granEnvPos     = 0;    // position within open grain (0..grainDur)
    int   granGrainDur   = 0;    // grain duration in samples (cached)
    int   granRate       = 4410; // period in samples (cached)
    bool  granGateOpen   = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectralGranularGate)
};

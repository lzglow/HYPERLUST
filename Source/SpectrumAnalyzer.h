#pragma once
#include <JuceHeader.h>

class HYPERLUSTAudioProcessor;

class SpectrumAnalyzer : public juce::Component,
                         private juce::Timer
{
public:
    static constexpr int kFftOrder = 12;
    static constexpr int kFftSize  = 1 << kFftOrder;   // 4096
    static constexpr int kNumBars  = 60;

    explicit SpectrumAnalyzer (HYPERLUSTAudioProcessor& p);
    ~SpectrumAnalyzer() override;

    void paint (juce::Graphics& g) override;
    void parentHierarchyChanged() override;

private:
    void timerCallback() override;
    void drawSpectrum (juce::Graphics& g, juce::Rectangle<float> area, float intensity);
    void drawGrid     (juce::Graphics& g, juce::Rectangle<float> area);

    HYPERLUSTAudioProcessor& proc;

    juce::dsp::FFT                       fft { kFftOrder };
    juce::dsp::WindowingFunction<float>  window {
        static_cast<size_t> (kFftSize),
        juce::dsp::WindowingFunction<float>::hann };

    std::array<float, kFftSize * 2> fftWorkBuf {};
    std::array<float, kFftSize / 2> smoothed   {};

    // Per-bar data (computed from smoothed bins, updated in timer)
    std::array<float, kNumBars> barLevels  {};
    std::array<float, kNumBars> peakLevels {};
    std::array<int,   kNumBars> peakHold   {};   // countdown in timer ticks

    std::vector<float> accumBuf;
    int                accumFill     = 0;
    bool               isHostPlaying = true;
    int                minimalTick   = 0;  // per-instance counter for minimal-mode throttle


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumAnalyzer)
};

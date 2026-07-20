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

    // SPECTRUM style dispatch (Ht::currentSpectrumStyle(): 0=Full,1=Minimal,2=Peak Hold,3=Waterfall)
    void drawSpectrum        (juce::Graphics& g, juce::Rectangle<float> area, float intensity);
    void drawSpectrumMinimal (juce::Graphics& g, juce::Rectangle<float> area, float intensity);
    void drawSpectrumPeakHold(juce::Graphics& g, juce::Rectangle<float> area, float intensity);
    void drawWaterfall       (juce::Graphics& g, juce::Rectangle<float> area, float intensity);
    void drawGrid            (juce::Graphics& g, juce::Rectangle<float> area);

    // Waterfall mode's scrolling history buffer — built lazily on first use
    // since it's sized to the component's current bounds.
    juce::Image waterfallImg;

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

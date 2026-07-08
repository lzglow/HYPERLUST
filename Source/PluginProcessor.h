#pragma once

#include <JuceHeader.h>
#include "Parameters.h"
#include "FuzzCore.h"
#include "ToneStack.h"
#include "OctaveShifter.h"
#include "MicroDelay.h"
#include "MSEncoder.h"
#include "SafetyLimiter.h"
#include "NoiseGate.h"
#include "SpectralGranularGate.h"
#include "PresetManager.h"

/**
 * HYPERLUST Audio Processor
 * Phase 1 MVP: Mode II Fuzz + 3-band EQ + 2x Oversampling
 */
class HYPERLUSTAudioProcessor : public juce::AudioProcessor
{
public:
    HYPERLUSTAudioProcessor();
    ~HYPERLUSTAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Public access to APVTS for editor
    juce::AudioProcessorValueTreeState apvts;

    // Preset / A/B / factory-reset coordinator (constructed after apvts).
    PresetManager presetManager;

    // Lock-free FIFO for feeding the spectrum analyzer on the GUI thread.
    // Producer: processBlock (audio thread).  Consumer: SpectrumAnalyzer timer (GUI thread).
    static constexpr int kSpecFifoSize = 1 << 12;  // 4096 samples

    juce::AbstractFifo               specFifo { kSpecFifoSize };
    std::array<float, kSpecFifoSize> specFifoData {};
    double                           specSampleRate = 44100.0;

    // Output RMS (linear, 0..1) — written on audio thread, read on GUI thread for underglow.
    std::atomic<float> outputRmsLinear { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    // DSP modules
    NoiseGate noiseGate;
    SpectralGranularGate sgGate;
    FuzzCore fuzzCore;
    ToneStack toneStack;
    OctaveShifter octaveShifter;
    MicroDelay phaseDelay;
    MSEncoder msEncoder;
    
    // DC Blocking Filter (20Hz highpass, per-channel)
    juce::dsp::IIR::Filter<float> dcBlockL;
    juce::dsp::IIR::Filter<float> dcBlockR;
    
    // Oversampling (supports 1x, 2x, 4x)
    juce::dsp::Oversampling<float> oversampler2x {2, 1, 
        juce::dsp::Oversampling<float>::FilterType::filterHalfBandPolyphaseIIR, true, false};
    juce::dsp::Oversampling<float> oversampler4x {2, 2, 
        juce::dsp::Oversampling<float>::FilterType::filterHalfBandPolyphaseIIR, true, false};
    
    // Wet/Dry mix buffers
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> octaveBuffer; // For parallel octave mix
    
    // Output safety limiter (-0.3 dBFS soft ceiling, OFF by default)
    SafetyLimiter safetyLimiter;
    
    // Current processing spec for dynamic updates
    juce::dsp::ProcessSpec currentSpec;
    int lastOversampleMode = -1; // Track oversample changes

    juce::SmoothedValue<float> levelSmoothed;
    juce::SmoothedValue<float> inputGainSmoothed;
    // EQ param smoothing — prevents coefficient-change clicks on automation
    juce::SmoothedValue<float> bassSmoothed;
    juce::SmoothedValue<float> trebleSmoothed;
    juce::SmoothedValue<float> midGainSmoothed;
    juce::SmoothedValue<float> midFreqSmoothed;
    juce::SmoothedValue<float> wetDrySmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HYPERLUSTAudioProcessor)
};

#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout HYPERLUSTAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    
    // Mode (Choice: 5 positions - 4 fuzz voices + Gain Boost). Default = Gain Boost.
    // Fuzz 3 (bias-sag/vintage-transistor) restored 2026-07-19 — PROTOTYPE pending
    // Priya/Lauren sign-off, see Notion Action Items.
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::mode, "Mode",
        juce::StringArray{"Fuzz 1", "Fuzz 2", "Fuzz 3", "Fuzz 4", "Gain Boost"}, 4));
    
    // Gain (0-60 dB, logarithmic)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::gain, "Gain",
        juce::NormalisableRange<float>(0.0f, 60.0f, 0.1f, 0.3f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    
    // Input Gain (-12 to +12 dB, for stage control)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::inputGain, "Input Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    
    // Level (-24 to +24 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::level, "Level",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    
    // DC Blocking (always on, no user toggle - transparent highpass)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::dcBlock, "DC Block", true));
    
    // Bass (-12 to +12 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::bass, "Bass",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    
    // Treble (-12 to +12 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::treble, "Treble",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    
    // Mid Gain (-12 to +12 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::midGain, "Mid Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    
    // Mid Freq (200-2800 Hz per spec). Default 800 Hz.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::midFreq, "Mid Freq",
        juce::NormalisableRange<float>(200.0f, 2800.0f, 1.0f, 0.3f), 800.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    
    // Octave (Choice: Off, +1, +2, +3, -1, -2, -3)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::octave, "Octave",
        juce::StringArray{"Off", "+1", "+2", "+3", "-1", "-2", "-3"}, 0));
    
    // Octave Placement (Choice: Serial, Parallel)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::octPlace, "Oct Place",
        juce::StringArray{"Serial", "Parallel"}, 0));
    
    // Octave Mix (0-100%, only for Parallel mode)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::octMix, "Oct Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Transpose (-24 to +24 semitones). Combined with octave in OctaveShifter
    // into a single RubberBand pass — no double-processing latency.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::transpose, "Transpose",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("st")));
    
    // Phase On (Boolean)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::phaseOn, "Phase On", false));
    
    // Phase Invert (Boolean, conditional on Phase On)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::phaseInvert, "Phase Invert", false));

    // Phase Delay — continuous dial 0–360°, mapped to 0–1 ms (one period at ~1 kHz).
    // 0° = transparent, 180° = classic half-period phase trick, 360° = 1 ms pure delay.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::phaseDelay, "Phase Delay",
        juce::NormalisableRange<float>(0.0f, 360.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("°")));

    // Oversampling (Choice: 1x, 2x, 4x) - default 1x per spec
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::oversample, "Oversample",
        juce::StringArray{"1x", "2x", "4x"}, 0));

    // Input Mode (Choice: -10dBV, +4dBu)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::inputMode, "Input Mode",
        juce::StringArray{"-10 dBV", "+4 dBu"}, 0));

    // Mono input — sums L+R to mono before all processing (guitar DI use case)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::monoInput, "Mono Input", false));

    // Width (0-200%, stereo width) - default 100 = neutral (12 o'clock, untouched stereo image)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::width, "Width",
        juce::NormalisableRange<float>(0.0f, 200.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Wet/Dry Mix (0-100%) - default 50 per spec
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::wetDry, "Wet/Dry",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Safety Limiter (Boolean)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::limiterOn, "Limiter", false));

    // Visuals: Mode (Off, Auto, Manual) - default Auto
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::visMode, "Visuals",
        juce::StringArray{"Off", "Auto", "Manual"}, 1));

    // Visuals: Intensity (0-1, only used in Manual mode)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::visIntensity, "Vis Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));

    // Visuals: Minimal Animations (reduces motion / update rate)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::visMinimal, "Minimal Anim", false));

    // Spectrum Analyzer enabled (host-aware auto-disable handled at draw time)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::anEnabled, "Spectrum", true));

    // Bypass (pass audio through unprocessed)
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::bypass, "Bypass", false));

    // ── Noise Gate ────────────────────────────────────────────────────────────
    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::ngEnabled, "Gate", false));

    // Threshold: -80 to -20 dB per spec (sweet spot -55 to -40 dB, default -50 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngThreshold, "Gate Threshold",
        juce::NormalisableRange<float>(-80.0f, -20.0f, 0.1f), -50.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngReduction, "Gate Floor",
        juce::NormalisableRange<float>(0.0f, 60.0f, 0.1f), 40.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // Attack 2ms default — fast enough to pass pick transients intact
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngAttack, "Gate Attack",
        juce::NormalisableRange<float>(0.1f, 20.0f, 0.1f, 0.4f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    // Hold 40ms default — prevents chatter on borderline signals
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngHold, "Gate Hold",
        juce::NormalisableRange<float>(0.0f, 500.0f, 1.0f, 0.5f), 40.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    // Release 120ms default — smooth close without chopping sustain
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngRelease, "Gate Release",
        juce::NormalisableRange<float>(10.0f, 500.0f, 1.0f, 0.4f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngHysteresis, "Gate Hysteresis",
        juce::NormalisableRange<float>(0.0f, 12.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::ngSync, "Gate Sync", false));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::ngSyncDiv, "Gate Div",
        juce::StringArray{"1/4", "1/8", "1/16", "1/32"}, 1));   // default 1/8

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::ngMode, "Gate Mode",
        juce::StringArray{"Hard", "Soft", "Expander"}, 1));      // default Soft

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngScHPF, "Gate SC HPF",
        juce::NormalisableRange<float>(20.0f, 400.0f, 1.0f, 0.35f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngScLPF, "Gate SC LPF",
        juce::NormalisableRange<float>(1000.0f, 12000.0f, 1.0f, 0.35f), 8000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ngOutputDb, "Gate Output",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // ── Spectral / Granular Gate ───────────────────────────────────────────────
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::sgMode, "SG Mode",
        juce::StringArray{"Off", "Spectral", "Granular"}, 0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::sgThreshold, "SG Threshold",
        juce::NormalisableRange<float>(-80.0f, 0.0f, 0.1f), -40.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::sgMix, "SG Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        ParamIDs::sgSync, "SG Sync", false));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::sgRate, "SG Rate",
        juce::NormalisableRange<float>(10.0f, 500.0f, 1.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        ParamIDs::sgSyncDiv, "SG Div",
        juce::StringArray{"1/4", "1/8", "1/16", "1/32"}, 2));   // default 1/16

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::sgGrainSize, "SG Grain",
        juce::NormalisableRange<float>(5.0f, 100.0f, 1.0f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    // Spectral gate bin smoothing — reduces zipper artifacts on transients near threshold
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::sgSmoothing, "SG Smooth",
        juce::NormalisableRange<float>(0.0f, 50.0f, 0.1f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    return layout;
}

HYPERLUSTAudioProcessor::HYPERLUSTAudioProcessor()
    : AudioProcessor(BusesProperties()
                    .withInput("Input", juce::AudioChannelSet::stereo(), true)
                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      presetManager(apvts)
{
    // visColor is not host-automatable; persist it as a property on the APVTS state.
    // Default = HYPERLUST brand pink. setStateInformation will overwrite on session load.
    if (! apvts.state.hasProperty(ParamIDs::visColorProp))
        apvts.state.setProperty(ParamIDs::visColorProp,
                                juce::Colour::fromRGB(255, 20, 147).toString(),
                                nullptr);

    // Page-2 VISUALS card selections (STYLE/SPECTRUM/COLOR) — same
    // non-automatable, persisted-as-property pattern as visColorProp above.
    // Defaults are 0 in every case, matching today's look/behavior exactly.
    if (! apvts.state.hasProperty(ParamIDs::visStyleProp))
        apvts.state.setProperty(ParamIDs::visStyleProp, 0, nullptr);
    if (! apvts.state.hasProperty(ParamIDs::visSpectrumStyleProp))
        apvts.state.setProperty(ParamIDs::visSpectrumStyleProp, 0, nullptr);
    if (! apvts.state.hasProperty(ParamIDs::visColorThemeProp))
        apvts.state.setProperty(ParamIDs::visColorThemeProp, 0, nullptr);

    // If the user has saved a "set as default" preset, apply it on instantiation.
    // No-op if absent or malformed; declared param defaults remain.
    presetManager.loadUserDefaultIfExists();
}

HYPERLUSTAudioProcessor::~HYPERLUSTAudioProcessor()
{
}

const juce::String HYPERLUSTAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool HYPERLUSTAudioProcessor::acceptsMidi() const
{
    return false;
}

bool HYPERLUSTAudioProcessor::producesMidi() const
{
    return false;
}

bool HYPERLUSTAudioProcessor::isMidiEffect() const
{
    return false;
}

double HYPERLUSTAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int HYPERLUSTAudioProcessor::getNumPrograms()
{
    return 1;
}

int HYPERLUSTAudioProcessor::getCurrentProgram()
{
    return 0;
}

void HYPERLUSTAudioProcessor::setCurrentProgram(int)
{
}

const juce::String HYPERLUSTAudioProcessor::getProgramName(int)
{
    return {};
}

void HYPERLUSTAudioProcessor::changeProgramName(int, const juce::String&)
{
}

void HYPERLUSTAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    
    // Prepare DC Blocking Filters (20Hz highpass)
    auto dcBlockCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 20.0f);
    dcBlockL.prepare(spec);
    dcBlockL.coefficients = dcBlockCoeffs;
    dcBlockR.prepare(spec);
    dcBlockR.coefficients = dcBlockCoeffs;
    
    // Prepare oversamplers
    oversampler2x.initProcessing(static_cast<size_t>(samplesPerBlock));
    oversampler4x.initProcessing(static_cast<size_t>(samplesPerBlock));
    
    // Prepare DSP modules at BASE sample rate
    // FuzzCore will be re-prepared dynamically based on oversample mode
    noiseGate.prepare(spec);
    sgGate.prepare(spec);
    fuzzCore.prepare(spec);
    toneStack.prepare(spec);
    octaveShifter.prepare(sampleRate, samplesPerBlock);
    phaseDelay.prepare(spec);
    msEncoder.prepare(spec);
    
    // Store base spec for dynamic re-preparation
    currentSpec = spec;

    levelSmoothed.reset (sampleRate, 0.02);
    levelSmoothed.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (
            apvts.getRawParameterValue (ParamIDs::level.getParamID())->load()));
    inputGainSmoothed.reset (sampleRate, 0.02);
    inputGainSmoothed.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (
            apvts.getRawParameterValue (ParamIDs::inputGain.getParamID())->load()));

    // EQ smoothers — 20 ms ramp prevents clicks when parameters are automated
    bassSmoothed.reset (sampleRate, 0.02);
    bassSmoothed.setCurrentAndTargetValue (
        apvts.getRawParameterValue (ParamIDs::bass.getParamID())->load() / 12.0f);
    trebleSmoothed.reset (sampleRate, 0.02);
    trebleSmoothed.setCurrentAndTargetValue (
        apvts.getRawParameterValue (ParamIDs::treble.getParamID())->load() / 12.0f);
    midGainSmoothed.reset (sampleRate, 0.02);
    midGainSmoothed.setCurrentAndTargetValue (
        apvts.getRawParameterValue (ParamIDs::midGain.getParamID())->load() / 12.0f);
    midFreqSmoothed.reset (sampleRate, 0.02);
    midFreqSmoothed.setCurrentAndTargetValue (
        (apvts.getRawParameterValue (ParamIDs::midFreq.getParamID())->load() - 250.0f) / 5750.0f);

    wetDrySmoothed.reset (sampleRate, 0.02);
    wetDrySmoothed.setCurrentAndTargetValue (
        apvts.getRawParameterValue (ParamIDs::wetDry.getParamID())->load() / 100.0f);

    // Output safety limiter (threshold/release encapsulated in SafetyLimiter).
    safetyLimiter.prepare(spec);
    
    // Allocate dry buffer for wet/dry mix
    dryBuffer.setSize(spec.numChannels, samplesPerBlock);
    octaveBuffer.setSize(spec.numChannels, samplesPerBlock);

    // Update spectrum analyzer sample rate
    specSampleRate = sampleRate;

    // Initialise lastOversampleMode from the current param so the first processBlock
    // does not enter the re-prepare branch (which would call prepare() on the audio thread).
    lastOversampleMode = static_cast<int>(
        apvts.getRawParameterValue(ParamIDs::oversample.getParamID())->load());

    // Set latency once here. setLatencySamples() must NOT be called from processBlock()
    // because AAX (Pro Tools) crashes if latency changes during the process callback.
    // Latency reflects max possible: octave (if active) + spectral gate hop.
    {
        const int octaveParam    = static_cast<int>(
            apvts.getRawParameterValue(ParamIDs::octave.getParamID())->load());
        const int transposeParam = static_cast<int>(
            apvts.getRawParameterValue(ParamIDs::transpose.getParamID())->load());
        const int sgModeParam    = static_cast<int>(
            apvts.getRawParameterValue(ParamIDs::sgMode.getParamID())->load());
        const bool pitchActive = (octaveParam > 0 || transposeParam != 0);
        const int octLat = pitchActive ? octaveShifter.getLatency() : 0;
        const int sgLat  = (sgModeParam == 1) ? sgGate.getLatencySamples() : 0;
        setLatencySamples(octLat + sgLat);
    }
}

void HYPERLUSTAudioProcessor::releaseResources()
{
    oversampler2x.reset();
    oversampler4x.reset();
    noiseGate.reset();
    sgGate.reset();
    fuzzCore.reset();
    toneStack.reset();
    octaveShifter.reset();
    phaseDelay.reset();
    msEncoder.reset();
    safetyLimiter.reset();
}

bool HYPERLUSTAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Support mono {1,1} and stereo {2,2} only
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
    
    auto numChannels = layouts.getMainOutputChannelSet().size();
    return numChannels == 1 || numChannels == 2;
}

void HYPERLUSTAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numSamples == 0) return;   // some hosts probe with zero-length blocks

    // Bypass: pass audio through unchanged
    if (apvts.getRawParameterValue(ParamIDs::bypass.getParamID())->load() > 0.5f)
        return;

    // Host BPM — used by tempo-sync features. Falls back to 120 if unavailable.
    double currentBpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                currentBpm = *bpm;

    // Get all parameters
    int mode = static_cast<int>(apvts.getRawParameterValue(ParamIDs::mode.getParamID())->load());
    float gain = apvts.getRawParameterValue(ParamIDs::gain.getParamID())->load();
    float inputGain = apvts.getRawParameterValue(ParamIDs::inputGain.getParamID())->load();
    float level = apvts.getRawParameterValue(ParamIDs::level.getParamID())->load();
    float bass = apvts.getRawParameterValue(ParamIDs::bass.getParamID())->load();
    float treble = apvts.getRawParameterValue(ParamIDs::treble.getParamID())->load();
    float midGain = apvts.getRawParameterValue(ParamIDs::midGain.getParamID())->load();
    float midFreq = apvts.getRawParameterValue(ParamIDs::midFreq.getParamID())->load();
    int octave = static_cast<int>(apvts.getRawParameterValue(ParamIDs::octave.getParamID())->load());
    int octPlace = static_cast<int>(apvts.getRawParameterValue(ParamIDs::octPlace.getParamID())->load());
    float octMix = apvts.getRawParameterValue(ParamIDs::octMix.getParamID())->load();
    int transpose = static_cast<int>(apvts.getRawParameterValue(ParamIDs::transpose.getParamID())->load());
    int oversampleChoice = static_cast<int>(apvts.getRawParameterValue(ParamIDs::oversample.getParamID())->load());
    int inputMode = static_cast<int>(apvts.getRawParameterValue(ParamIDs::inputMode.getParamID())->load());
    bool monoInput = apvts.getRawParameterValue(ParamIDs::monoInput.getParamID())->load() > 0.5f;
    float width = apvts.getRawParameterValue(ParamIDs::width.getParamID())->load();
    float wetDry = apvts.getRawParameterValue(ParamIDs::wetDry.getParamID())->load();
    bool phaseOn = apvts.getRawParameterValue(ParamIDs::phaseOn.getParamID())->load() > 0.5f;
    bool phaseInvert = apvts.getRawParameterValue(ParamIDs::phaseInvert.getParamID())->load() > 0.5f;
    float phaseDelayDeg = apvts.getRawParameterValue(ParamIDs::phaseDelay.getParamID())->load();
    bool limiterOn   = apvts.getRawParameterValue(ParamIDs::limiterOn.getParamID())->load() > 0.5f;
    bool dcBlockOn   = apvts.getRawParameterValue(ParamIDs::dcBlock.getParamID())->load()   > 0.5f;

    // 1. INPUT STAGE: DC Blocking Filter (20 Hz highpass, gated by dcBlock param).
    if (dcBlockOn)
    {
        juce::dsp::AudioBlock<float> fullBlock(buffer);
        if (numChannels >= 1)
        {
            auto blockL = fullBlock.getSubsetChannelBlock(0, 1);
            juce::dsp::ProcessContextReplacing<float> contextL(blockL);
            dcBlockL.process(contextL);
        }
        if (numChannels >= 2)
        {
            auto blockR = fullBlock.getSubsetChannelBlock(1, 1);
            juce::dsp::ProcessContextReplacing<float> contextR(blockR);
            dcBlockR.process(contextR);
        }
    }
    
    // 1b. MONO SUM — guitar is a mono instrument; sum L+R before all processing
    //     so every stage sees a single coherent signal on both channels.
    if (monoInput && numChannels >= 2)
    {
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getWritePointer (1);
        for (int i = 0; i < numSamples; ++i)
        {
            const float m = (L[i] + R[i]) * 0.5f;
            L[i] = R[i] = m;
        }
    }

    // 2. INPUT GAIN (user-controlled, -12 to +12dB)
    {
        inputGainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (inputGain));
        float startG = inputGainSmoothed.getCurrentValue();
        float endG   = inputGainSmoothed.skip (numSamples);
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.applyGainRamp (ch, 0, numSamples, startG, endG);
    }
    
    // 3. INPUT MODE: Additional gain compensation if needed
    float modeGain = (inputMode == 1) ? juce::Decibels::decibelsToGain(14.0f) : 1.0f; // +4dBu is ~14dB hotter
    if (modeGain != 1.0f)
        buffer.applyGain(modeGain);

    // 4. NOISE GATE — pre-fuzz, post input normalisation. Cleans raw guitar
    //    noise before saturation would amplify it. Zero latency.
    {
        const bool ngOn = apvts.getRawParameterValue (ParamIDs::ngEnabled.getParamID())->load() > 0.5f;
        noiseGate.setEnabled (ngOn);
        if (ngOn)
        {
            noiseGate.setThresholdDb  (apvts.getRawParameterValue (ParamIDs::ngThreshold .getParamID())->load());
            noiseGate.setReductionDb  (apvts.getRawParameterValue (ParamIDs::ngReduction .getParamID())->load());
            noiseGate.setAttackMs     (apvts.getRawParameterValue (ParamIDs::ngAttack    .getParamID())->load());
            noiseGate.setHoldMs       (apvts.getRawParameterValue (ParamIDs::ngHold      .getParamID())->load());
            noiseGate.setReleaseMs    (apvts.getRawParameterValue (ParamIDs::ngRelease   .getParamID())->load());
            noiseGate.setHysteresisDb (apvts.getRawParameterValue (ParamIDs::ngHysteresis.getParamID())->load());
            const bool ngSyncOn  = apvts.getRawParameterValue (ParamIDs::ngSync   .getParamID())->load() > 0.5f;
            const int  ngSyncDiv = static_cast<int> (apvts.getRawParameterValue (ParamIDs::ngSyncDiv.getParamID())->load());
            noiseGate.setHostTempo (currentBpm, ngSyncOn, ngSyncDiv);
            noiseGate.setGateMode (static_cast<NoiseGate::GateMode> (
                static_cast<int> (apvts.getRawParameterValue (ParamIDs::ngMode.getParamID())->load())));
            noiseGate.setSidechainHPF (apvts.getRawParameterValue (ParamIDs::ngScHPF.getParamID())->load());
            noiseGate.setSidechainLPF (apvts.getRawParameterValue (ParamIDs::ngScLPF.getParamID())->load());
            noiseGate.setOutputDb     (apvts.getRawParameterValue (ParamIDs::ngOutputDb.getParamID())->load());
        }
        noiseGate.processBlock (buffer);
    }

    // 5. WET/DRY: Snapshot the dry signal for equal-power crossfade at step 8.
    dryBuffer.makeCopyOf(buffer, true);
    
    // 6a. OCTAVE SHIFTER + TRANSPOSE — SERIAL placement (pre-fuzz, pitch then saturate)
    // Transpose semitones are combined inside OctaveShifter into a single pitch scale,
    // so there is only one RubberBand pass regardless of whether octave or transpose is used.
    octaveShifter.setShift(octave);
    octaveShifter.setTransposeSemitones(transpose);
    if (octaveShifter.isActive() && octPlace == 0)
        octaveShifter.processBlock(buffer);

    // 6b. FUZZ PROCESSING with oversampling
    // Re-prepare FuzzCore if oversample mode changed
    if (oversampleChoice != lastOversampleMode)
    {
        juce::dsp::ProcessSpec spec = currentSpec;
        if (oversampleChoice == 1) // 2x
        {
            spec.sampleRate *= 2.0;
            spec.maximumBlockSize *= 2;
        }
        else if (oversampleChoice == 2) // 4x
        {
            spec.sampleRate *= 4.0;
            spec.maximumBlockSize *= 4;
        }
        fuzzCore.prepare(spec);
        lastOversampleMode = oversampleChoice;
    }
    
    fuzzCore.setMode(mode);
    fuzzCore.setGain(gain);
    
    // 6c. TONE STACK
    juce::dsp::AudioBlock<float> block(buffer);
    
    if (oversampleChoice == 0) // 1x - no oversampling
    {
        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* channelData = buffer.getWritePointer(channel);
            for (int sample = 0; sample < numSamples; ++sample)
            {
                channelData[sample] = fuzzCore.processSample(channelData[sample]);
            }
        }
    }
    else if (oversampleChoice == 1) // 2x oversampling
    {
        auto oversampledBlock = oversampler2x.processSamplesUp(block);
        for (size_t channel = 0; channel < oversampledBlock.getNumChannels(); ++channel)
        {
            auto* channelData = oversampledBlock.getChannelPointer(channel);
            for (size_t sample = 0; sample < oversampledBlock.getNumSamples(); ++sample)
            {
                channelData[sample] = fuzzCore.processSample(channelData[sample]);
            }
        }
        oversampler2x.processSamplesDown(block);
    }
    else // 4x oversampling
    {
        auto oversampledBlock = oversampler4x.processSamplesUp(block);
        for (size_t channel = 0; channel < oversampledBlock.getNumChannels(); ++channel)
        {
            auto* channelData = oversampledBlock.getChannelPointer(channel);
            for (size_t sample = 0; sample < oversampledBlock.getNumSamples(); ++sample)
            {
                channelData[sample] = fuzzCore.processSample(channelData[sample]);
            }
        }
        oversampler4x.processSamplesDown(block);
    }
    
    // 6. TONE STACK — drive smoothers each block; coefficients only update when value changes
    bassSmoothed   .setTargetValue (bass   / 12.0f);
    trebleSmoothed .setTargetValue (treble / 12.0f);
    midGainSmoothed.setTargetValue (midGain / 12.0f);
    midFreqSmoothed.setTargetValue ((midFreq - 250.0f) / 5750.0f);
    toneStack.setParameters (bassSmoothed   .skip (numSamples),
                              trebleSmoothed .skip (numSamples),
                              midGainSmoothed.skip (numSamples),
                              midFreqSmoothed.skip (numSamples));
    
    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        for (int sample = 0; sample < numSamples; ++sample)
        {
            channelData[sample] = toneStack.processSample(channelData[sample], channel);
        }
    }
    
    // 7. OCTAVE SHIFTER + TRANSPOSE — PARALLEL placement
    if (octaveShifter.isActive() && octPlace == 1)
    {
        // setShift/setTransposeSemitones already called in step 6a above

        // Pitch-shift a copy of the pre-fuzz signal
        octaveBuffer.makeCopyOf(dryBuffer, true);
        octaveShifter.processBlock(octaveBuffer);

        float mix = octMix / 100.0f;
        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* main = buffer.getWritePointer(channel);
            auto* oct  = octaveBuffer.getReadPointer(channel);
            for (int sample = 0; sample < numSamples; ++sample)
                main[sample] = main[sample] * (1.0f - mix) + oct[sample] * mix;
        }
    }
    
    // 7b. PHASE TOOLS — 180° invert + fixed micro-delay toggle, gated by Phase On.
    // Spec: post tone/octave, pre M/S width. Smoothed delay; zero reported latency.
    // Delay engages at 180° (≈0.5 ms at 1 kHz) when toggled on, smooth ramp 0↔delay.
    if (phaseOn)
    {
        if (phaseInvert)
            buffer.applyGain(-1.0f);

        phaseDelay.setDegrees(phaseDelayDeg);
        phaseDelay.process(buffer);
    }
    else
    {
        // Keep the smoothed delay parked at 0 so toggling Phase On doesn't snap.
        phaseDelay.setDegrees(0.0f);
    }

    // 8. WET/DRY MIX — equal-power crossfade, smoothed to prevent automation zipper.
    //   0% = dry only, 100% = wet only.  cos/sin ensures constant perceived loudness.
    {
        wetDrySmoothed.setTargetValue (wetDry / 100.0f);
        const float mix0 = wetDrySmoothed.getCurrentValue();
        const float mix1 = wetDrySmoothed.skip (numSamples);
        const float dryG0 = std::cos (mix0 * juce::MathConstants<float>::halfPi);
        const float wetG0 = std::sin (mix0 * juce::MathConstants<float>::halfPi);
        const float dryG1 = std::cos (mix1 * juce::MathConstants<float>::halfPi);
        const float wetG1 = std::sin (mix1 * juce::MathConstants<float>::halfPi);
        const float invN  = (numSamples > 1) ? 1.0f / static_cast<float>(numSamples) : 1.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* wetPtr = buffer.getWritePointer (ch);
            auto* dryPtr = dryBuffer.getReadPointer (ch);
            for (int s = 0; s < numSamples; ++s)
            {
                const float t  = static_cast<float>(s) * invN;
                const float dg = dryG0 + t * (dryG1 - dryG0);
                const float wg = wetG0 + t * (wetG1 - wetG0);
                wetPtr[s] = dryPtr[s] * dg + wetPtr[s] * wg;
            }
        }
    }
    
    // 8b. SPECTRAL / GRANULAR GATE — creative rhythmic/frequency gate, post wet/dry blend.
    {
        const int sgModeVal = static_cast<int> (apvts.getRawParameterValue (ParamIDs::sgMode.getParamID())->load());
        sgGate.setMode (sgModeVal);
        if (sgModeVal != 0)
        {
            sgGate.setThresholdDb (apvts.getRawParameterValue (ParamIDs::sgThreshold.getParamID())->load());
            sgGate.setMix         (apvts.getRawParameterValue (ParamIDs::sgMix      .getParamID())->load());
            sgGate.setSync        (apvts.getRawParameterValue (ParamIDs::sgSync     .getParamID())->load() > 0.5f);
            sgGate.setRateMs      (apvts.getRawParameterValue (ParamIDs::sgRate     .getParamID())->load());
            sgGate.setSyncDiv     (static_cast<int> (apvts.getRawParameterValue (ParamIDs::sgSyncDiv  .getParamID())->load()));
            sgGate.setGrainSizeMs (apvts.getRawParameterValue (ParamIDs::sgGrainSize.getParamID())->load());
            sgGate.setSmoothing   (apvts.getRawParameterValue (ParamIDs::sgSmoothing .getParamID())->load());
            sgGate.setHostTempo   (currentBpm);
        }
        sgGate.processBlock (buffer);
    }

    // 8c. STEREO WIDTH (M/S processing) — smoothed; mono buffers pass through.
    msEncoder.setWidth(width);
    msEncoder.process(buffer);
    
    // 9. OUTPUT LEVEL
    {
        levelSmoothed.setTargetValue (juce::Decibels::decibelsToGain (level));
        float startG = levelSmoothed.getCurrentValue();
        float endG   = levelSmoothed.skip (numSamples);
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.applyGainRamp (ch, 0, numSamples, startG, endG);
    }
    
    // 10. NaN/Inf guard — IIR filters in FuzzCore can produce non-finite values at
    //     extreme gain settings. Flush them to zero before the limiter and spectrum
    //     feed; some hosts validate the buffer and crash on non-finite samples.
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            if (! std::isfinite (data[i])) data[i] = 0.0f;
    }

    // 11. SAFETY LIMITER (transparent soft ceiling, gated by limiterOn).
    safetyLimiter.setEnabled(limiterOn);
    safetyLimiter.process(buffer);

    // 11b. OUTPUT RMS — drives the underglow animation on the GUI thread (lock-free).
    {
        float sumSq = 0.0f;
        const int nc = juce::jmin (buffer.getNumChannels(), 2);
        for (int ch = 0; ch < nc; ++ch)
        {
            auto* d = buffer.getReadPointer (ch);
            for (int i = 0; i < numSamples; ++i)
                sumSq += d[i] * d[i];
        }
        const float rms  = (nc * numSamples > 0)
                               ? std::sqrt (sumSq / static_cast<float> (nc * numSamples))
                               : 0.0f;
        const float prev = outputRmsLinear.load (std::memory_order_relaxed);
        outputRmsLinear.store (prev * 0.85f + rms * 0.15f, std::memory_order_relaxed);
    }

    // 12. SPECTRUM ANALYZER FEED — post-limiter left channel, lock-free.
    {
        const auto* src     = buffer.getReadPointer (0);
        const int   toWrite = juce::jmin (numSamples, specFifo.getFreeSpace());
        if (toWrite > 0)
        {
            int s1, n1, s2, n2;
            specFifo.prepareToWrite (toWrite, s1, n1, s2, n2);
            if (n1 > 0) std::copy_n (src,      n1, specFifoData.data() + s1);
            if (n2 > 0) std::copy_n (src + n1, n2, specFifoData.data() + s2);
            specFifo.finishedWrite (n1 + n2);
        }
    }
}

bool HYPERLUSTAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* HYPERLUSTAudioProcessor::createEditor()
{
    return new HYPERLUSTAudioProcessorEditor(*this);
}

void HYPERLUSTAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void HYPERLUSTAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// This creates new instances of the plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HYPERLUSTAudioProcessor();
}

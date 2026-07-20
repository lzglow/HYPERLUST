#pragma once

#include <JuceHeader.h>

/**
 * FuzzCore - Multi-mode fuzz distortion engine
 * 5 modes: FZ-2 Fuzz I, FZ-2 Fuzz II, vintage-transistor/bias-sag Fuzz III
 * (PROTOTYPE — restored 2026-07-19, pending Priya/Lauren sign-off, see
 * Notion Action Items "Decide: restore the dropped bias-sag mode"),
 * Big Muff-style Fuzz IV, Gain Boost.
 */
class FuzzCore
{
public:
    FuzzCore() = default;

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;

        // DC blocking filter at 20Hz (all modes)
        dcBlocker.setCoefficients(juce::IIRCoefficients::makeHighPass(sampleRate, 20.0, 0.707));

        updateModeFilters();
        reset();
    }

    void reset()
    {
        preEmphasisMode1.reset();
        midPushMode1.reset();
        preEmphasisMode2.reset();
        midScoopMode2.reset();
        lowBloomMode2.reset();
        biasSagMode3.reset();
        interStageMode4.reset();
        midBoostGB.reset();
        dcBlocker.reset();
    }

    void setMode(int modeIndex)
    {
        int newMode = juce::jlimit(0, 4, modeIndex); // 0=Fuzz I, 1=Fuzz II, 2=Fuzz III (bias-sag), 3=Fuzz IV (Muff-style), 4=Gain Boost
        if (newMode != currentMode)
        {
            currentMode = newMode;
            updateModeFilters(); // Update filters when mode changes
        }
    }

    void setGain(float gainDb)
    {
        currentGain = juce::Decibels::decibelsToGain(gainDb);
    }

    float processSample(float input) noexcept
    {
        float sample = input;

        switch (currentMode)
        {
            case 0: // Fuzz I: Aggressive hard-edge
                sample = processModeI(sample);
                break;

            case 1: // Fuzz II: Soft asymmetric
                sample = processModeII(sample);
                break;

            case 2: // Fuzz III: Vintage transistor with bias sag
                sample = processModeIII(sample);
                break;

            case 3: // Fuzz IV: Multi-stage Muff-style
                sample = processModeIV(sample);
                break;

            case 4: // Gain Boost: dirty preamp — transistor grit + mid push
                sample = midBoostGB.processSingleSampleRaw(sample);
                sample *= currentGain * 0.35f;
                // Asymmetric atan saturation: softer positive (cleaner dynamics),
                // slightly harder negative (transistor diode character).
                // At low gain: near-overdrive. At high gain: proto-distortion.
                if (sample >= 0.0f)
                    sample = std::atan(sample * 1.6f) * (2.0f / juce::MathConstants<float>::pi) * 0.92f;
                else
                    sample = std::atan(sample * 2.3f) * (2.0f / juce::MathConstants<float>::pi) * 0.88f;
                break;

            default:
                sample = processModeII(sample);
        }

        // DC blocking (all modes)
        sample = dcBlocker.processSingleSampleRaw(sample);

        return sample;
    }

private:
    void updateModeFilters()
    {
        dcBlocker.setCoefficients(juce::IIRCoefficients::makeHighPass(sampleRate, 20.0, 0.707));

        // Fuzz 1: high-shelf snarl at 2.4kHz — sharper and hotter than before
        preEmphasisMode1.setCoefficients(juce::IIRCoefficients::makeHighShelf(sampleRate, 2400.0, 0.5, 4.5f));

        // Fuzz 1: mid push at 1kHz — reference demos describe Fuzz I as "mid focused"/"mid pushed"
        midPushMode1.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, 1000.0, 0.8, 2.5f));

        // Fuzz 2: low-shelf pre-emphasis — feeds bass hard into the clipper for bloom
        preEmphasisMode2.setCoefficients(juce::IIRCoefficients::makeLowShelf(sampleRate, 180.0, 0.707, 1.8f));

        // Fuzz 2: deep mid scoop at 650Hz, broad Q — the scooped doom character.
        // NOTE: legacy spec tree independently proposed ~1.2kHz for this same slot —
        // unresolved, see Notion Action Items "Resolve Mode II mid-scoop frequency."
        midScoopMode2.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, 650.0, 0.55, 0.20f));

        // Fuzz 2: post-saturation bass bloom (~220Hz low shelf)
        lowBloomMode2.setCoefficients(juce::IIRCoefficients::makeLowShelf(sampleRate, 220.0, 0.707, 1.5f));

        // Fuzz III: bias sag simulation (low-pass at 3.5kHz for vintage warmth) —
        // restored from pre-collapse implementation; both spec trees expect this mode.
        biasSagMode3.setCoefficients(juce::IIRCoefficients::makeLowPass(sampleRate, 3500.0, 0.5));

        // Fuzz IV: mid scoop at 700Hz — stock Big Muff character (scooped, not boosted;
        // the Deluxe's switchable +10dB mid boost is a deliberate deviation, not the default voice)
        interStageMode4.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, 700.0, 0.6, -3.5f));

        // Gain Boost: mid-push at 900Hz — preamp punch character
        midBoostGB.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, 900.0, 1.2, 2.2f));
    }

    // Fuzz 1: chainsaw — tight low end, snarl, silicon hard clip, octave artifact
    float processModeI(float input) noexcept
    {
        float sample = preEmphasisMode1.processSingleSampleRaw(input);
        sample = midPushMode1.processSingleSampleRaw(sample);
        sample *= currentGain;

        // Hard asymmetric silicon clip — tighter positive knee, even harder negative
        // Transient survives better than a symmetrical clipper
        if (sample >= 0.0f)
            sample = (sample < 0.55f) ? sample : (0.55f + std::tanh((sample - 0.55f) * 5.0f) * 0.16f);
        else
            sample = (sample > -0.35f) ? sample : (-0.35f + std::tanh((sample + 0.35f) * 7.0f) * 0.10f);

        // Super Fuzz-style octave artifact: mix in a small amount of full-wave
        // rectified signal. Rectification creates 2x-frequency content (octave up),
        // producing ghost tones and metallic shimmer on higher notes and intervals.
        sample = sample * 0.87f + std::abs(sample) * 0.13f;

        return sample * 0.82f;
    }

    // Fuzz 2: doom wall — huge bass, scooped mids, collapsing amp texture
    float processModeII(float input) noexcept
    {
        // Bass-fed pre-emphasis drives low end hard into the clipper
        float sample = preEmphasisMode2.processSingleSampleRaw(input);
        sample *= currentGain * 1.4f; // extra drive for density and compression

        // Two-stage symmetric saturation: "collapsing amp" character.
        // Symmetric (unlike Fuzz 1) = less transient survival, more wall.
        sample = std::tanh(sample * 0.75f);
        sample *= 1.5f;
        sample = std::tanh(sample);

        // Deep mid scoop: pulls the 650Hz region back, widens the low/high spread
        sample = midScoopMode2.processSingleSampleRaw(sample);

        // Post-saturation bass bloom: adds the loose, seismic low-end weight
        sample = lowBloomMode2.processSingleSampleRaw(sample);

        return sample * 0.68f;
    }

    // Fuzz III: Transistor-like asymmetric clip with bias sag (restored 2026-07-19,
    // faithful reconstruction of the pre-collapse implementation)
    float processModeIII(float input) noexcept
    {
        float sample = input * currentGain;

        // Asymmetric clipping: positive rail +0.55, negative -0.75.
        // Uneven knee simulates collector-voltage bias sag / battery droop —
        // the characteristic crunch of a starved NPN transistor fuzz.
        if (sample > 0.55f)
            sample = 0.55f + std::atan((sample - 0.55f) * 3.0f) * 0.18f;
        else if (sample < -0.75f)
            sample = -0.75f + std::atan((sample + 0.75f) * 2.0f) * 0.22f;

        // Bias sag (bandwidth limiting for vintage warmth)
        sample = biasSagMode3.processSingleSampleRaw(sample);

        return sample * 0.90f;
    }

    // Fuzz IV: Multi-stage soft-clip with inter-stage EQ (Muff-style)
    float processModeIV(float input) noexcept
    {
        float sample = input;

        // Stage 1: Light drive
        sample *= currentGain * 0.5f;
        sample = std::tanh(sample * 1.2f);

        // Inter-stage EQ scoop
        sample = interStageMode4.processSingleSampleRaw(sample);

        // Stage 2: Medium drive
        sample *= 1.5f;
        sample = std::tanh(sample * 1.5f);

        // Stage 3: Final saturation
        sample *= 1.2f;
        sample = std::tanh(sample * 1.8f) * 0.7f;

        return sample;
    }

    int currentMode = 4; // Default to Gain Boost (matches APVTS parameter default)
    double sampleRate = 44100.0;
    float currentGain = 1.0f;

    // Mode-specific filters
    juce::IIRFilter preEmphasisMode1;  // Fuzz 1: 2.4kHz high-shelf snarl
    juce::IIRFilter midPushMode1;      // Fuzz 1: 1kHz mid push
    juce::IIRFilter preEmphasisMode2;  // Fuzz 2: 180Hz low-shelf (bass into clipper)
    juce::IIRFilter midScoopMode2;     // Fuzz 2: 650Hz deep mid cut
    juce::IIRFilter lowBloomMode2;     // Fuzz 2: 220Hz post-saturation bass bloom
    juce::IIRFilter biasSagMode3;      // Fuzz 3: 3.5kHz low-pass vintage warmth
    juce::IIRFilter interStageMode4;   // Fuzz 4: 700Hz mid scoop (Muff-style)
    juce::IIRFilter midBoostGB;        // Gain Boost: 900Hz preamp punch
    juce::IIRFilter dcBlocker;         // All modes: 20Hz HPF

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FuzzCore)
};

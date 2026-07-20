#pragma once

#include <JuceHeader.h>

// Centralized parameter IDs and ranges for HYPERLUST plugin
// Phase 3.5: Full feature set with effects and mix controls
namespace ParamIDs
{
    // Core Fuzz
    inline const juce::ParameterID mode      {"mode", 1};      // Choice: Fuzz1,Fuzz2,Fuzz3,GainBoost - default GainBoost
    inline const juce::ParameterID gain      {"gain", 1};      // 0-60 dB, default 0
    inline const juce::ParameterID level     {"level", 1};     // -24 to +24 dB, default 0
    inline const juce::ParameterID inputGain {"inputGain", 1}; // -12 to +12 dB, default 0
    inline const juce::ParameterID dcBlock   {"dcBlock", 1};   // Boolean: true (always on)
    
    // Tone Stack (Bass/Treble/Mid EQ)
    inline const juce::ParameterID bass      {"bass", 1};      // -12 to +12 dB, default 0
    inline const juce::ParameterID treble    {"treble", 1};    // -12 to +12 dB, default 0
    inline const juce::ParameterID midGain   {"midGain", 1};   // -12 to +12 dB, default 0
    inline const juce::ParameterID midFreq   {"midFreq", 1};   // 200-2800 Hz, default 800
    
    // Octave Shifter + Transpose
    inline const juce::ParameterID octave    {"octave", 1};    // Choice: Off,+1,+2,+3,-1,-2,-3 - default Off
    inline const juce::ParameterID octPlace  {"octPlace", 1};  // Choice: Serial,Parallel - default Serial
    inline const juce::ParameterID octMix    {"octMix", 1};    // 0-100%, default 50
    inline const juce::ParameterID transpose {"transpose", 1}; // -24 to +24 semitones, default 0
    
    // Phase Tools
    inline const juce::ParameterID phaseOn   {"phaseOn", 1};   // Boolean: false
    inline const juce::ParameterID phaseInvert{"phaseInvert",1}; // Boolean: false
    inline const juce::ParameterID phaseDelay  {"phaseDelay",  1}; // 0–360°, continuous dial, default 0

    // Quality & Mix
    inline const juce::ParameterID oversample{"oversample", 1}; // Choice: 1x,2x,4x - default 1x
    inline const juce::ParameterID inputMode {"inputMode", 1};  // Choice: -10dBV,+4dBu - default -10dBV
    inline const juce::ParameterID monoInput {"monoInput", 1};  // Boolean: false (stereo); true = sum L+R to mono
    inline const juce::ParameterID width     {"width", 1};      // 0-200%, default 0 (mono sum)
    inline const juce::ParameterID wetDry    {"wetDry", 1};     // 0-100%, default 50
    inline const juce::ParameterID limiterOn {"limiterOn", 1};  // Boolean: false

    // Visuals
    inline const juce::ParameterID visMode      {"visMode", 1};      // Choice: Off, Auto, Manual - default Auto
    inline const juce::ParameterID visIntensity {"visIntensity", 1}; // 0-1, default 0.25 (Manual mode)
    inline const juce::ParameterID visMinimal   {"visMinimal", 1};   // Boolean: false
    // visColor is not host-automatable; stored as a property on apvts.state (see PluginProcessor ctor).
    inline constexpr const char* visColorProp = "visColor";

    // Page-2 VISUALS card selections — cosmetic (skin), not host-automatable,
    // stored as int properties on apvts.state (see PluginProcessor ctor),
    // same pattern as visColorProp above.
    inline constexpr const char* visStyleProp        = "visStyleIdx";        // 0-4, default 0 (Classic)
    inline constexpr const char* visSpectrumStyleProp = "visSpectrumStyleIdx"; // 0-3, default 0 (Full)
    inline constexpr const char* visColorThemeProp   = "visColorThemeIdx";   // 0-3, default 0 (Dusk)

    // Analyzer
    inline const juce::ParameterID anEnabled {"anEnabled", 1};  // Boolean: true (host-aware auto-disable)

    // Bypass
    inline const juce::ParameterID bypass {"bypass", 1};  // Boolean: false (pass-through)

    // Spectral / Granular Gate (creative effect)
    inline const juce::ParameterID sgMode       {"sgMode",       1}; // Choice: Off,Spectral,Granular - default Off
    inline const juce::ParameterID sgThreshold  {"sgThreshold",  1}; // -80 to 0 dB, default -40
    inline const juce::ParameterID sgMix        {"sgMix",        1}; // 0-100%, default 50
    inline const juce::ParameterID sgSync       {"sgSync",       1}; // Boolean: false
    inline const juce::ParameterID sgRate       {"sgRate",       1}; // 10-500 ms (free mode), default 100
    inline const juce::ParameterID sgSyncDiv    {"sgSyncDiv",    1}; // Choice: 1/4,1/8,1/16,1/32 - default 1/16
    inline const juce::ParameterID sgGrainSize  {"sgGrainSize",  1}; // 5-100 ms (granular only), default 50
    inline const juce::ParameterID sgSmoothing  {"sgSmoothing",  1}; // 0-50 ms temporal bin smoothing, default 10

    // Noise Gate (guitar cleanup)
    inline const juce::ParameterID ngEnabled    {"ngEnabled",    1}; // Boolean: false
    inline const juce::ParameterID ngThreshold  {"ngThreshold",  1}; // -80 to 0 dB, default -40
    inline const juce::ParameterID ngReduction  {"ngReduction",  1}; // 0 to 60 dB, default 40
    inline const juce::ParameterID ngAttack     {"ngAttack",     1}; // 0.1 to 100 ms, default 5
    inline const juce::ParameterID ngHold       {"ngHold",       1}; // 0 to 500 ms, default 100
    inline const juce::ParameterID ngRelease    {"ngRelease",    1}; // 10 to 2000 ms, default 250
    inline const juce::ParameterID ngHysteresis {"ngHysteresis", 1}; // 0 to 12 dB, default 3
    inline const juce::ParameterID ngSync       {"ngSync",       1}; // Boolean: false
    inline const juce::ParameterID ngSyncDiv    {"ngSyncDiv",    1}; // Choice: 1/4,1/8,1/16,1/32
    inline const juce::ParameterID ngMode       {"ngMode",       1}; // Choice: Hard,Soft,Expander - default Soft
    inline const juce::ParameterID ngScHPF      {"ngScHPF",      1}; // 20-400 Hz sidechain HPF, default 80
    inline const juce::ParameterID ngScLPF      {"ngScLPF",      1}; // 1000-12000 Hz sidechain LPF, default 8000
    inline const juce::ParameterID ngOutputDb   {"ngOutputDb",   1}; // -12 to +12 dB output trim, default 0
}

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HyperlustTheme.h"
#include "LookAndFeel.h"
#include "SpectrumAnalyzer.h"
#include "DualKnob.h"

class HYPERLUSTAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::AudioProcessorValueTreeState::Listener,
                                      private juce::Timer
{
public:
    HYPERLUSTAudioProcessorEditor(HYPERLUSTAudioProcessor&);
    ~HYPERLUSTAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void parameterChanged(const juce::String& paramID, float newValue) override;
    void updateConditionalControls();

    // Applies the currently-selected STYLE/SPECTRUM/COLOR combo values to
    // Ht::currentPalette()/currentColorTheme()/currentSpectrumStyle(), refreshes
    // the cached LookAndFeel colour table, and repaints. Called on construction
    // (to restore a persisted skin) and from each VISUALS combo's onChange.
    void applyVisualTheme();

    // Re-applies the per-component colour overrides that JUCE's LookAndFeel
    // colour cache doesn't cover (transpose/phase/gain/level/etc knob ring
    // colours, limiter glow) — called once at construction and again from
    // applyVisualTheme() whenever STYLE changes.
    void refreshLedRingColours();

private:
    HYPERLUSTAudioProcessor& audioProcessor;
    HyperlustLookAndFeel customLookAndFeel;
    SpectrumAnalyzer spectrumAnalyzer;

    // Sliders
    juce::Slider gainSlider, levelSlider, inputGainSlider;
    juce::Slider bassSlider, trebleSlider;
    juce::Slider midGainSlider, midFreqSlider;

    // DualKnob wraps bassSlider/trebleSlider by reference and calls
    // removeListener() on them in its destructor — it must be declared
    // (and therefore destroyed) after them, or teardown dereferences
    // already-destroyed sliders (SIGSEGV in juce::ListenerList::remove).
    std::unique_ptr<DualKnob> dualToneKnob;
    juce::Slider octMixSlider, widthSlider, wetDrySlider;
    juce::Slider visIntensitySlider;
    juce::Slider transposeSlider;

    // Labels
    juce::Label gainLabel, levelLabel, inputGainLabel;
    juce::Label bassLabel, trebleLabel;
    juce::Label midGainLabel, midFreqLabel;
    juce::Label modeLabel, oversampleLabel;
    juce::Label octaveLabel, octPlaceLabel, octMixLabel;
    juce::Label inputModeLabel, widthLabel, wetDryLabel;
    juce::Label phaseLabel, limiterLabel;
    juce::Label visIntensityLabel;
    juce::Label transposeLabel;

    // ComboBoxes
    juce::ComboBox modeCombo, oversampleCombo, visModeCombo;
    juce::ComboBox octaveCombo, octPlaceCombo, inputModeCombo;
    juce::Label visModeLabel;

    // VISUALS card cosmetic controls (not parameter-backed; stored as state properties)
    juce::ComboBox visStyleCombo, visSpectrumStyleCombo, visColorThemeCombo;
    juce::Label    visStyleLabel, visSpectrumStyleLabel, visColorLabel, visColorThemeLabel;

    // 4× oversampling CPU warning — shown in ROUTING card when 4× is selected
    juce::Label oversampleWarningLabel;

    // Toggle Buttons
    juce::TextButton bypassButton;
    juce::TextButton phaseButton, invertButton, limiterButton;
    juce::Slider     phaseDelaySlider;
    juce::Label      phaseDelayLabel;
    juce::TextButton anEnabledButton, visMinimalButton;
    juce::TextButton monoInputButton;

    // Noise Gate — all knobs per spec
    juce::TextButton ngEnabledButton, ngSyncButton;
    juce::Slider     ngThreshSlider, ngReductionSlider, ngAttackSlider;
    juce::Slider     ngHoldSlider, ngReleaseSlider, ngHystSlider;
    juce::Label      ngThreshLabel, ngReductionLabel, ngAttackLabel;
    juce::Label      ngHoldLabel, ngReleaseLabel, ngHystLabel;
    juce::ComboBox   ngSyncDivCombo;
    juce::Label      ngSyncDivLabel;
    // Gate Mode + Sidechain HPF/LPF + Output trim (row 2 of gate card)
    juce::ComboBox   ngModeCombo;
    juce::Label      ngModeLabel;
    juce::Slider     ngScHPFSlider, ngScLPFSlider;
    juce::Label      ngScHPFLabel, ngScLPFLabel;
    juce::Slider     ngOutputSlider;
    juce::Label      ngOutputLabel;

    // Spectral / Granular Gate
    juce::ComboBox   sgModeCombo;
    juce::Label      sgModeLabel;
    juce::Slider     sgThreshSlider, sgMixSlider, sgRateSlider, sgGrainSlider, sgSmoothSlider;
    juce::Label      sgThreshLabel,  sgMixLabel,  sgRateLabel,  sgGrainLabel,  sgSmoothLabel;
    juce::TextButton sgSyncButton;
    juce::ComboBox   sgSyncDivCombo;
    juce::Label      sgSyncDivLabel;

    // Preset bar (footer)
    juce::ComboBox presetCombo;
    juce::Label    presetLabel;
    juce::TextButton storeAButton, recallAButton, storeBButton, recallBButton;
    juce::TextButton saveButton, factoryResetButton, setDefaultButton;
    juce::Array<juce::File> presetComboFiles;

    // Page navigation
    int currentPage = 0;
    juce::TextButton mainTabButton, advTabButton;
    juce::TextButton moreButton, backButton;

    // Page transition fade
    float  pageTransitionAlpha   = 0.0f;
    double pageTransitionStartMs = 0.0;

    // Underglow animation state (GUI thread only)
    float underglowLevel    = 0.0f;
    float underglowBreathPh = 0.0f;

    // Page 1 sublabels (descriptive text below each main knob)
    juce::Label gainSubLabel, levelSubLabel, inputGainSubLabel, toneSubLabel;

    void setPage (int page);
    void layoutPage1();
    void layoutPage2();
    void timerCallback() override;

    void refreshPresetCombo();
    void onPresetSelected();
    void onSaveClicked();
    void showPresetContextMenu();

    void mouseDown (const juce::MouseEvent& e) override;

    // Attachments
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment>   gainAttachment, levelAttachment, inputGainAttachment;
    std::unique_ptr<SliderAttachment>   bassAttachment, trebleAttachment;
    std::unique_ptr<SliderAttachment>   midGainAttachment, midFreqAttachment;
    std::unique_ptr<SliderAttachment>   octMixAttachment, widthAttachment, wetDryAttachment;
    std::unique_ptr<SliderAttachment>   visIntensityAttachment;
    std::unique_ptr<ComboBoxAttachment> modeAttachment, oversampleAttachment, visModeAttachment;
    std::unique_ptr<ComboBoxAttachment> octaveAttachment, octPlaceAttachment, inputModeAttachment;
    std::unique_ptr<SliderAttachment>   transposeAttachment;
    std::unique_ptr<ButtonAttachment>   monoInputAttachment;
    std::unique_ptr<ButtonAttachment>   phaseAttachment, invertAttachment;
    std::unique_ptr<SliderAttachment>   phaseDelayAttachment;
    std::unique_ptr<ButtonAttachment>   bypassAttachment;
    std::unique_ptr<ButtonAttachment>   limiterAttachment, anEnabledAttachment, visMinimalAttachment;
    std::unique_ptr<ButtonAttachment>   ngEnabledAttachment, ngSyncAttachment;
    std::unique_ptr<SliderAttachment>   ngThreshAttachment, ngReductionAttachment, ngAttackAttachment;
    std::unique_ptr<SliderAttachment>   ngHoldAttachment, ngReleaseAttachment, ngHystAttachment;
    std::unique_ptr<ComboBoxAttachment> ngSyncDivAttachment;
    std::unique_ptr<ComboBoxAttachment> ngModeAttachment;
    std::unique_ptr<SliderAttachment>   ngScHPFAttachment, ngScLPFAttachment;
    std::unique_ptr<SliderAttachment>   ngOutputAttachment;

    std::unique_ptr<ComboBoxAttachment> sgModeAttachment, sgSyncDivAttachment;
    std::unique_ptr<SliderAttachment>   sgThreshAttachment, sgMixAttachment;
    std::unique_ptr<SliderAttachment>   sgRateAttachment, sgGrainAttachment, sgSmoothAttachment;
    std::unique_ptr<ButtonAttachment>   sgSyncAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HYPERLUSTAudioProcessorEditor)
};

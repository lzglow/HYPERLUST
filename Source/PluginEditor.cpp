#include "PluginEditor.h"

HYPERLUSTAudioProcessorEditor::HYPERLUSTAudioProcessorEditor(HYPERLUSTAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), spectrumAnalyzer(p)
{
    setLookAndFeel(&customLookAndFeel);
    addAndMakeVisible(spectrumAnalyzer);

    // -------------------------------------------------------------------------
    // Helper lambdas
    // -------------------------------------------------------------------------
    auto setupRotarySlider = [this](juce::Slider& slider, juce::Label& label,
                                    const juce::String& labelText)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        addAndMakeVisible(slider);
        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.attachToComponent(&slider, false);
        addAndMakeVisible(label);
    };

    auto setupHorizontalSlider = [this](juce::Slider& slider, juce::Label& label,
                                        const juce::String& labelText)
    {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
        addAndMakeVisible(slider);
        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.attachToComponent(&slider, false); // above
        addAndMakeVisible(label);
    };

    auto setupCombo = [this](juce::ComboBox& combo, juce::Label& label,
                             const juce::String& labelText, const juce::StringArray& items)
    {
        combo.addItemList(items, 1);
        addAndMakeVisible(combo);
        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.attachToComponent(&combo, false); // above
        addAndMakeVisible(label);
    };

    auto setupButton = [this](juce::TextButton& button, const juce::String& text)
    {
        button.setButtonText(text);
        button.setClickingTogglesState(true);
        addAndMakeVisible(button);
    };

    // -------------------------------------------------------------------------
    // Row 1 — Main fuzz controls
    // -------------------------------------------------------------------------
    setupRotarySlider(gainSlider,      gainLabel,      "GAIN");
    setupRotarySlider(levelSlider,     levelLabel,     "LEVEL");
    setupRotarySlider(inputGainSlider, inputGainLabel, "IN GAIN");
    setupRotarySlider(bassSlider,   bassLabel,   "BASS");
    setupRotarySlider(trebleSlider, trebleLabel, "TREBLE");
    // Bass and treble sliders are hidden — DualKnob renders and forwards interactions.
    bassSlider  .setVisible(false);
    trebleSlider.setVisible(false);
    dualToneKnob = std::make_unique<DualKnob>(bassSlider, trebleSlider);
    addAndMakeVisible(*dualToneKnob);

    setupCombo(modeCombo, modeLabel, "MODE",
               {"Fuzz 1", "Fuzz 2", "Fuzz 3", "Gain Boost"});

    // -------------------------------------------------------------------------
    // Row 2 — Mid EQ
    // -------------------------------------------------------------------------
    setupRotarySlider(midGainSlider, midGainLabel, "MID GAIN");
    setupRotarySlider(midFreqSlider, midFreqLabel, "MID FREQ");

    // -------------------------------------------------------------------------
    // Row 3 — Octave + Transpose
    // -------------------------------------------------------------------------
    setupCombo(octaveCombo,  octaveLabel,  "OCTAVE",    {"Off", "+1", "+2", "+3", "-1", "-2", "-3"});
    setupCombo(octPlaceCombo,octPlaceLabel,"PLACEMENT", {"Serial", "Parallel"});
    setupHorizontalSlider(octMixSlider, octMixLabel, "OCT MIX");
    setupRotarySlider(transposeSlider, transposeLabel, "TRANSPOSE");

    // -------------------------------------------------------------------------
    // Row 4 — Phase tools
    // -------------------------------------------------------------------------
    setupButton(phaseButton,  "PHASE");
    setupButton(invertButton, "INVERT");
    setupRotarySlider(phaseDelaySlider, phaseDelayLabel, "PHASE\xc2\xb0");  // continuous 0–360° dial

    // -------------------------------------------------------------------------
    // Row 5 — Quality & mix
    // -------------------------------------------------------------------------
    setupCombo(oversampleCombo, oversampleLabel, "OVERSAMPLE", {"1x", "2x", "4x"});
    setupCombo(inputModeCombo,  inputModeLabel,  "INPUT",      {"-10 dBV", "+4 dBu"});
    setupHorizontalSlider(widthSlider,  widthLabel,  "WIDTH");
    setupHorizontalSlider(wetDrySlider, wetDryLabel, "WET/DRY");
    setupButton(limiterButton, "LIMITER");
    setupButton(monoInputButton, "MONO");

    // -------------------------------------------------------------------------
    // Bypass
    // -------------------------------------------------------------------------
    bypassButton.setButtonText("BYPASS");
    bypassButton.setClickingTogglesState(true);
    addAndMakeVisible(bypassButton);

    // -------------------------------------------------------------------------
    // Noise Gate row — all knobs per spec
    // -------------------------------------------------------------------------
    setupButton(ngEnabledButton, "GATE");
    setupRotarySlider(ngThreshSlider,    ngThreshLabel,    "THRESH");
    setupRotarySlider(ngReductionSlider, ngReductionLabel, "FLOOR");
    setupRotarySlider(ngAttackSlider,    ngAttackLabel,    "ATTACK");
    setupRotarySlider(ngHoldSlider,      ngHoldLabel,      "HOLD");
    setupRotarySlider(ngReleaseSlider,   ngReleaseLabel,   "RELEASE");
    setupRotarySlider(ngHystSlider,      ngHystLabel,      "HYST");
    setupButton(ngSyncButton, "SYNC");
    ngSyncDivCombo.addItemList({"1/4", "1/8", "1/16", "1/32"}, 1);
    addAndMakeVisible(ngSyncDivCombo);
    ngSyncDivLabel.setText("DIV", juce::dontSendNotification);
    ngSyncDivLabel.setJustificationType(juce::Justification::centred);
    ngSyncDivLabel.attachToComponent(&ngSyncDivCombo, false);
    addAndMakeVisible(ngSyncDivLabel);
    // Gate Mode + Sidechain filters + Output trim (row 2)
    setupCombo(ngModeCombo, ngModeLabel, "MODE", {"Hard", "Soft", "Expander"});
    setupHorizontalSlider(ngScHPFSlider, ngScHPFLabel, "DETECT HPF");
    setupHorizontalSlider(ngScLPFSlider, ngScLPFLabel, "DETECT LPF");
    setupHorizontalSlider(ngOutputSlider, ngOutputLabel, "OUTPUT");

    // -------------------------------------------------------------------------
    // Spectral / Granular Gate row
    // -------------------------------------------------------------------------
    setupCombo(sgModeCombo, sgModeLabel, "SG MODE", {"Off", "Spectral", "Granular"});
    setupHorizontalSlider(sgThreshSlider, sgThreshLabel, "THRESH");
    setupHorizontalSlider(sgMixSlider,    sgMixLabel,    "MIX");
    setupButton(sgSyncButton, "SYNC");
    setupHorizontalSlider(sgRateSlider,   sgRateLabel,   "RATE ms");
    setupHorizontalSlider(sgSmoothSlider, sgSmoothLabel, "SMOOTH ms");
    sgSyncDivCombo.addItemList({"1/4", "1/8", "1/16", "1/32"}, 1);
    addAndMakeVisible(sgSyncDivCombo);
    sgSyncDivLabel.setText("DIV", juce::dontSendNotification);
    sgSyncDivLabel.setJustificationType(juce::Justification::centred);
    sgSyncDivLabel.attachToComponent(&sgSyncDivCombo, false);
    addAndMakeVisible(sgSyncDivLabel);
    setupHorizontalSlider(sgGrainSlider,  sgGrainLabel,  "GRAIN ms");

    // -------------------------------------------------------------------------
    // Row 6 — Visualiser controls (footer strip only)
    // -------------------------------------------------------------------------
    setupButton(anEnabledButton,  "SPECTRUM");
    setupCombo(visModeCombo, visModeLabel, "VIS MODE", {"Off", "Auto", "Manual"});
    setupHorizontalSlider(visIntensitySlider, visIntensityLabel, "INTENSITY");
    setupButton(visMinimalButton, "MINIMAL");

    // VISUALS card — full skin engine. STYLE re-skins the whole plugin chrome,
    // SPECTRUM switches the analyzer's render mode, COLOR themes the spectrum
    // gradient + underglow. All three are cosmetic (not host-automatable) but
    // persist via apvts.state properties — see visStyleProp & friends.
    setupCombo(visStyleCombo,         visStyleLabel,        "STYLE",
               {"Classic", "Cyber Neon", "Dark Minimal", "Synthwave", "Vapor"});
    setupCombo(visSpectrumStyleCombo, visSpectrumStyleLabel, "SPECTRUM",
               {"Full", "Minimal", "Peak Hold", "Waterfall"});
    setupCombo(visColorThemeCombo,    visColorThemeLabel,    "COLOR",
               {"Dusk", "Sunset", "Ice", "Acid"});
    // COLOR label for the gradient swatch row — reuse visColorLabel as a static label
    visColorLabel.setText ("COLOR", juce::dontSendNotification);
    visColorLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (visColorLabel);

    // Restore persisted selections, then wire onChange to persist + re-theme live.
    {
        auto& state = audioProcessor.apvts.state;
        // Clamp: an out-of-range persisted index (hand-edited or cross-version
        // preset) would make setSelectedItemIndex() below resolve to no item,
        // and getSelectedItemIndex() then returns -1 forever — comparing an
        // unclamped out-of-range value against that -1 would never match,
        // re-triggering applyVisualTheme() every tick indefinitely.
        const int styleIdx    = juce::jlimit (0, 4, (int) state.getProperty (ParamIDs::visStyleProp, 0));
        const int spectrumIdx = juce::jlimit (0, 3, (int) state.getProperty (ParamIDs::visSpectrumStyleProp, 0));
        const int colorIdx    = juce::jlimit (0, 3, (int) state.getProperty (ParamIDs::visColorThemeProp, 0));

        visStyleCombo        .setSelectedItemIndex (styleIdx,    juce::dontSendNotification);
        visSpectrumStyleCombo.setSelectedItemIndex (spectrumIdx, juce::dontSendNotification);
        visColorThemeCombo   .setSelectedItemIndex (colorIdx,    juce::dontSendNotification);
        applyVisualTheme();

        visStyleCombo.onChange = [this]()
        {
            audioProcessor.apvts.state.setProperty (ParamIDs::visStyleProp,
                visStyleCombo.getSelectedItemIndex(), nullptr);
            applyVisualTheme();
        };
        visSpectrumStyleCombo.onChange = [this]()
        {
            audioProcessor.apvts.state.setProperty (ParamIDs::visSpectrumStyleProp,
                visSpectrumStyleCombo.getSelectedItemIndex(), nullptr);
            applyVisualTheme();
        };
        visColorThemeCombo.onChange = [this]()
        {
            audioProcessor.apvts.state.setProperty (ParamIDs::visColorThemeProp,
                visColorThemeCombo.getSelectedItemIndex(), nullptr);
            applyVisualTheme();
        };
    }

    // 4× oversampling CPU warning label
    oversampleWarningLabel.setText (juce::CharPointer_UTF8 ("\xe2\x9a\xa0 4\xc3\x97 is CPU-intensive. Use 1\xc3\x97 above 96 kHz."),
                                    juce::dontSendNotification);
    oversampleWarningLabel.setFont (juce::Font (juce::FontOptions (9.5f)));
    oversampleWarningLabel.setColour (juce::Label::textColourId,
                                      Ht::orange().withAlpha (0.85f));
    oversampleWarningLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (oversampleWarningLabel);
    oversampleWarningLabel.setVisible (false);

    // -------------------------------------------------------------------------
    // Preset footer
    // -------------------------------------------------------------------------
    presetLabel.setText("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(presetLabel);

    presetCombo.setTextWhenNothingSelected("(none)");
    presetCombo.onChange = [this]() { onPresetSelected(); };
    presetCombo.addMouseListener(this, false);
    addAndMakeVisible(presetCombo);

    auto setupPresetButton = [this](juce::TextButton& b, const juce::String& text,
                                    std::function<void()> handler)
    {
        b.setButtonText(text);
        b.onClick = std::move(handler);
        addAndMakeVisible(b);
    };

    setupPresetButton(storeAButton,       "Store A",    [this]() { audioProcessor.presetManager.storeA(); });
    setupPresetButton(recallAButton,      "Recall A",   [this]() { audioProcessor.presetManager.recallA(); });
    setupPresetButton(storeBButton,       "Store B",    [this]() { audioProcessor.presetManager.storeB(); });
    setupPresetButton(recallBButton,      "Recall B",   [this]() { audioProcessor.presetManager.recallB(); });
    setupPresetButton(saveButton,         "Save",       [this]() { onSaveClicked(); });
    setupPresetButton(factoryResetButton, "Init",       [this]() { audioProcessor.presetManager.factoryReset(); });
    setupPresetButton(setDefaultButton,   "Set Default",[this]() { audioProcessor.presetManager.setCurrentAsUserDefault(); });

    refreshPresetCombo();

    // -------------------------------------------------------------------------
    // Page navigation tab buttons
    // -------------------------------------------------------------------------
    mainTabButton.setButtonText("MAIN");
    mainTabButton.setClickingTogglesState(true);
    mainTabButton.setRadioGroupId(1);
    mainTabButton.setToggleState(true, juce::dontSendNotification);
    mainTabButton.onClick = [this]() { setPage(0); };
    addAndMakeVisible(mainTabButton);

    advTabButton.setButtonText("ADV");
    advTabButton.setClickingTogglesState(true);
    advTabButton.setRadioGroupId(1);
    advTabButton.onClick = [this]() { setPage(1); };
    addAndMakeVisible(advTabButton);

    moreButton.setButtonText("ADV FEATURES");
    moreButton.setClickingTogglesState(false);
    moreButton.onClick = [this]() { setPage(1); };
    addAndMakeVisible(moreButton);

    backButton.setButtonText("BACK");
    backButton.setClickingTogglesState(false);
    backButton.onClick = [this]() { setPage(0); };
    addAndMakeVisible(backButton);

    // -------------------------------------------------------------------------
    // Page 1 sublabels — descriptive text below each main knob
    // -------------------------------------------------------------------------
    auto setupSubLabel = [this](juce::Label& lbl, const juce::String& text)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setJustificationType(juce::Justification::centred);
        lbl.setFont(juce::Font(juce::FontOptions(11.0f)));
        lbl.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.45f));
        addAndMakeVisible(lbl);
    };
    setupSubLabel(gainSubLabel,      "Pre-drive");
    setupSubLabel(levelSubLabel,     "Output");
    setupSubLabel(inputGainSubLabel, "Input Trim");
    setupSubLabel(toneSubLabel,      "Bass / Treble");

    // -------------------------------------------------------------------------
    // LED ring color coding (spec §3 color table)
    // -------------------------------------------------------------------------
    // These are per-component colour overrides, which JUCE's LookAndFeel
    // caching does not touch — refreshLedRingColours() re-applies them, and
    // must be called again from applyVisualTheme() whenever STYLE changes,
    // or these specific controls would stay frozen on whatever palette was
    // active at construction.
    refreshLedRingColours();

    // -------------------------------------------------------------------------
    // APVTS attachments
    // -------------------------------------------------------------------------
    gainAttachment       = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::gain.getParamID(),      gainSlider);
    levelAttachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::level.getParamID(),     levelSlider);
    inputGainAttachment  = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::inputGain.getParamID(), inputGainSlider);
    bassAttachment       = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::bass.getParamID(),      bassSlider);
    trebleAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::treble.getParamID(),    trebleSlider);
    midGainAttachment    = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::midGain.getParamID(),   midGainSlider);
    midFreqAttachment    = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::midFreq.getParamID(),   midFreqSlider);
    octMixAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::octMix.getParamID(),    octMixSlider);
    widthAttachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::width.getParamID(),     widthSlider);
    wetDryAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::wetDry.getParamID(),    wetDrySlider);
    visIntensityAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::visIntensity.getParamID(), visIntensitySlider);

    modeAttachment       = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::mode.getParamID(),       modeCombo);
    oversampleAttachment = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::oversample.getParamID(), oversampleCombo);
    octaveAttachment     = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::octave.getParamID(),     octaveCombo);
    octPlaceAttachment   = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::octPlace.getParamID(),   octPlaceCombo);
    inputModeAttachment  = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::inputMode.getParamID(),  inputModeCombo);
    visModeAttachment    = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::visMode.getParamID(),    visModeCombo);
    transposeAttachment  = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::transpose.getParamID(),  transposeSlider);
    monoInputAttachment  = std::make_unique<ButtonAttachment>  (audioProcessor.apvts, ParamIDs::monoInput.getParamID(),  monoInputButton);

    bypassAttachment     = std::make_unique<ButtonAttachment>(audioProcessor.apvts, ParamIDs::bypass.getParamID(),       bypassButton);
    phaseAttachment      = std::make_unique<ButtonAttachment>(audioProcessor.apvts, ParamIDs::phaseOn.getParamID(),     phaseButton);
    invertAttachment     = std::make_unique<ButtonAttachment>(audioProcessor.apvts, ParamIDs::phaseInvert.getParamID(), invertButton);
    phaseDelayAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, ParamIDs::phaseDelay.getParamID(),  phaseDelaySlider);
    limiterAttachment    = std::make_unique<ButtonAttachment>(audioProcessor.apvts, ParamIDs::limiterOn.getParamID(),    limiterButton);
    anEnabledAttachment  = std::make_unique<ButtonAttachment>(audioProcessor.apvts, ParamIDs::anEnabled.getParamID(),    anEnabledButton);
    visMinimalAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, ParamIDs::visMinimal.getParamID(),   visMinimalButton);

    ngEnabledAttachment   = std::make_unique<ButtonAttachment>  (audioProcessor.apvts, ParamIDs::ngEnabled.getParamID(),    ngEnabledButton);
    ngThreshAttachment    = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngThreshold.getParamID(),  ngThreshSlider);
    ngReductionAttachment = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngReduction.getParamID(),  ngReductionSlider);
    ngAttackAttachment    = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngAttack.getParamID(),     ngAttackSlider);
    ngHoldAttachment      = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngHold.getParamID(),       ngHoldSlider);
    ngReleaseAttachment   = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngRelease.getParamID(),    ngReleaseSlider);
    ngHystAttachment      = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngHysteresis.getParamID(), ngHystSlider);
    ngSyncAttachment      = std::make_unique<ButtonAttachment>  (audioProcessor.apvts, ParamIDs::ngSync.getParamID(),       ngSyncButton);
    ngSyncDivAttachment   = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::ngSyncDiv.getParamID(),    ngSyncDivCombo);
    ngModeAttachment      = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::ngMode.getParamID(),       ngModeCombo);
    ngScHPFAttachment     = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngScHPF.getParamID(),      ngScHPFSlider);
    ngScLPFAttachment     = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngScLPF.getParamID(),      ngScLPFSlider);
    ngOutputAttachment    = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::ngOutputDb.getParamID(),   ngOutputSlider);

    sgModeAttachment      = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::sgMode.getParamID(),       sgModeCombo);
    sgThreshAttachment    = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::sgThreshold.getParamID(),  sgThreshSlider);
    sgMixAttachment       = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::sgMix.getParamID(),        sgMixSlider);
    sgSyncAttachment      = std::make_unique<ButtonAttachment>  (audioProcessor.apvts, ParamIDs::sgSync.getParamID(),       sgSyncButton);
    sgRateAttachment      = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::sgRate.getParamID(),       sgRateSlider);
    sgSyncDivAttachment   = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, ParamIDs::sgSyncDiv.getParamID(),    sgSyncDivCombo);
    sgGrainAttachment     = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::sgGrainSize.getParamID(),  sgGrainSlider);
    sgSmoothAttachment    = std::make_unique<SliderAttachment>  (audioProcessor.apvts, ParamIDs::sgSmoothing.getParamID(),  sgSmoothSlider);

    // Subscribe to parameters that drive conditional UI
    audioProcessor.apvts.addParameterListener(ParamIDs::octave.getParamID(),    this);
    audioProcessor.apvts.addParameterListener(ParamIDs::octPlace.getParamID(),  this);
    audioProcessor.apvts.addParameterListener(ParamIDs::phaseOn.getParamID(),   this);
    audioProcessor.apvts.addParameterListener(ParamIDs::ngSync.getParamID(),    this);
    audioProcessor.apvts.addParameterListener(ParamIDs::sgMode.getParamID(),    this);
    audioProcessor.apvts.addParameterListener(ParamIDs::sgSync.getParamID(),    this);
    audioProcessor.apvts.addParameterListener(ParamIDs::oversample.getParamID(),this);

    updateConditionalControls();

    setOpaque(true);  // editor fully covers all its pixels — no transparency needed
    setResizeLimits(700, 580, 1200, 960);
    setResizable(true, false);
    // Height reference is 740 (was 680) to give Page 2's card grid room for
    // larger knobs; Page 1's layout uses the same 740 reference so its yS
    // stays exactly 1.0 at default size — pixel-identical to before.
    setSize(800, 760);

    startTimer(33); // ~30 fps: drives underglow animation and background repaint
}

HYPERLUSTAudioProcessorEditor::~HYPERLUSTAudioProcessorEditor()
{
    audioProcessor.apvts.removeParameterListener(ParamIDs::octave.getParamID(),    this);
    audioProcessor.apvts.removeParameterListener(ParamIDs::octPlace.getParamID(),  this);
    audioProcessor.apvts.removeParameterListener(ParamIDs::phaseOn.getParamID(),   this);
    audioProcessor.apvts.removeParameterListener(ParamIDs::ngSync.getParamID(),    this);
    audioProcessor.apvts.removeParameterListener(ParamIDs::sgMode.getParamID(),    this);
    audioProcessor.apvts.removeParameterListener(ParamIDs::sgSync.getParamID(),    this);
    audioProcessor.apvts.removeParameterListener(ParamIDs::oversample.getParamID(),this);
    setLookAndFeel(nullptr);
}

// =============================================================================
// paint
// =============================================================================

void HYPERLUSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (spectrumAnalyzer.isVisible())
        g.excludeClipRegion (spectrumAnalyzer.getBounds());

    const float W = static_cast<float> (getWidth());
    const float H = static_cast<float> (getHeight());
    const float yS = H / 760.0f;
    const float xS = W / 800.0f;

    // ── Animated background ───────────────────────────────────────────────────
    {
        double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        float  p1  = static_cast<float> (std::fmod (now * 0.033,
                         juce::MathConstants<double>::twoPi));
        float  p2  = static_cast<float> (std::fmod (now * 0.019,
                         juce::MathConstants<double>::twoPi));
        float  s1  = (std::sin (p1) + 1.0f) * 0.5f;
        float  s2  = (std::sin (p2) + 1.0f) * 0.5f;

        g.setColour (Ht::bgPrimary());
        g.fillAll();

        juce::Colour tl = juce::Colour (0xFF3A0052)
                              .interpolatedWith (juce::Colour (0xFF6A0040), s1);
        juce::Colour br = juce::Colour (0xFF0A0628)
                              .interpolatedWith (juce::Colour (0xFF1A0A40), s2);

        juce::ColourGradient wash (tl.withAlpha (0.22f + s1 * 0.10f), 0.f, 0.f,
                                    br.withAlpha (0.18f + s2 * 0.08f), W,   H, false);
        wash.addColour (0.50, juce::Colour (0xFF0D0628).withAlpha (0.12f));
        g.setGradientFill (wash);
        g.fillAll();
    }

    // ── Header panel strip (y=0 to y=32) ────────────────────────────────────
    {
        auto hdr = getLocalBounds().removeFromTop (32).toFloat();
        juce::ColourGradient hdrFill (
            juce::Colour (0xFF0A0118), 0.0f, 0.0f,
            Ht::bgPrimary(), 0.0f, hdr.getBottom(), false);
        g.setGradientFill (hdrFill);
        g.fillRect (hdr);

        // Thin separator line below header
        g.setColour (Ht::pink().withAlpha (0.20f));
        g.drawHorizontalLine (32, 0.0f, W);
    }

    // ── Preset-bar separator line (y=62) ────────────────────────────────────
    g.setColour (Ht::panelBorder());
    g.drawHorizontalLine (62, 0.0f, W);

    // ── Outer border glow ────────────────────────────────────────────────────
    {
        g.setColour (Ht::pink().withAlpha (0.18f));
        g.drawRect (getLocalBounds().toFloat().reduced (1.0f), 1.5f);
        g.setColour (Ht::purple().withAlpha (0.10f));
        g.drawRect (getLocalBounds().toFloat().reduced (0.0f), 1.0f);
    }

    // ── Title ─────────────────────────────────────────────────────────────────
    Ht::drawTitle (g, getLocalBounds().removeFromTop (32));

    // ── Page indicator subtitle ───────────────────────────────────────────────
    {
        const juce::String sub = (currentPage == 0) ? "◄ CORE CONTROLS ►"
                                                     : "◄ ADVANCED FEATURES ►";
        g.setFont (juce::Font (juce::FontOptions (9.0f)));
        g.setColour (Ht::pink().withAlpha (0.50f));
        g.drawText (sub, 0, 21, getWidth(), 10, juce::Justification::centred, false);
    }

    // ── Page-specific decorations ─────────────────────────────────────────────
    if (currentPage == 0)
    {
        // Page 1 — section label rules
        Ht::drawSectionLabel (g, static_cast<int>( 97 * yS), getWidth(), "DRIVE");
        Ht::drawSectionLabel (g, static_cast<int>(210 * yS), getWidth(), "CONTROLS");
        Ht::drawSectionLabel (g, static_cast<int>(432 * yS), getWidth(), "SPECTRUM");
    }
    else
    {
        // Page 2 — two-column card grid
        // Column metrics (base = 800 wide)
        auto iX = [&](int x) { return static_cast<int> (x * xS); };
        auto iY = [&](int y) { return static_cast<int> (y * yS); };
        auto iW = [&](int w) { return static_cast<int> (w * xS); };
        auto iH = [&](int h) { return static_cast<int> (h * yS); };

        const int lX = iX(20), lW = iW(366);
        const int rX = iX(394), rW = iW(386);

        // Left column: MID EQ | ROUTING | NOISE GATE (simplified)
        Ht::drawCard (g, {lX, iY(72),  lW, iH(150)}, "MID EQ");
        Ht::drawCard (g, {lX, iY(230), lW, iH(140)}, "ROUTING");
        Ht::drawCard (g, {lX, iY(378), lW, iH(130)}, "NOISE GATE");

        // Right column: OCTAVE+TRANSPOSE | PHASE+DIAL | SPECTRAL GATE | VISUALS
        Ht::drawCard (g, {rX, iY(72),  rW, iH(160)}, "OCTAVE");
        Ht::drawCard (g, {rX, iY(240), rW, iH(140)}, "PHASE");
        Ht::drawCard (g, {rX, iY(388), rW, iH(140)}, "SPECTRAL GATE");
        Ht::drawCard (g, {rX, iY(536), rW, iH(140)}, "VISUALS");

        // VISUALS color swatch — gradient bar in the COLOR column, row 1
        // Live preview of the currently-selected COLOR theme (spectrum gradient).
        {
            const int kP2  = iX (Ht::kPad);
            const int colW = iW (180);
            const int gap  = iW (12);
            const int swX  = rX + kP2 + colW + gap;
            const int swY  = iY (536) + iY (Ht::kCardTH) + kP2 + iH (16) + iY (2);
            const int swW  = colW;
            const int swH  = iH (26);
            const auto& ct = Ht::currentColorTheme();
            juce::ColourGradient swatch (
                juce::Colour (ct.specBase), (float) swX,        (float) swY,
                juce::Colour (ct.specTip),  (float)(swX + swW), (float) swY, false);
            g.setGradientFill (swatch);
            g.fillRoundedRectangle ((float) swX, (float) swY, (float) swW, (float) swH, 4.0f);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawRoundedRectangle ((float) swX, (float) swY, (float) swW, (float) swH, 4.0f, 1.0f);
        }
    }

    // ── Reactive RGB underglow ────────────────────────────────────────────────
    // Drawn last so it bleeds through controls; controls paint on top via JUCE hierarchy.
    {
        const float breathe   = (std::sin (underglowBreathPh) + 1.0f) * 0.5f;
        const float idleFloor = 0.04f + breathe * 0.03f;
        const float intensity = juce::jmax (idleFloor, underglowLevel);

        // Underglow occupies the bottom strip (top 60px of bottom 80px)
        const float glowTop = H - 80.0f;
        const float glowBot = H;

        // Centre pink bloom
        juce::ColourGradient pinkBloom (
            Ht::pink().withAlpha (intensity * 0.70f), W * 0.5f, glowBot,
            juce::Colours::transparentBlack,                         W * 0.5f, glowTop,
            false);
        g.setGradientFill (pinkBloom);
        g.fillRect (0.0f, glowTop, W, glowBot - glowTop);

        // Left orange wing
        juce::ColourGradient leftWing (
            Ht::orange().withAlpha (intensity * 0.50f), 0.0f, glowBot,
            juce::Colours::transparentBlack,                           W * 0.50f, glowTop,
            false);
        g.setGradientFill (leftWing);
        g.fillRect (0.0f, glowTop, W * 0.55f, glowBot - glowTop);

        // Right orange wing (symmetric)
        juce::ColourGradient rightWing (
            Ht::orange().withAlpha (intensity * 0.50f), W, glowBot,
            juce::Colours::transparentBlack,                           W * 0.50f, glowTop,
            false);
        g.setGradientFill (rightWing);
        g.fillRect (W * 0.45f, glowTop, W * 0.55f, glowBot - glowTop);

        // Thin bright scan line at the top edge of the glow strip
        g.setColour (Ht::pink().withAlpha (intensity * 0.55f));
        g.drawHorizontalLine (static_cast<int> (glowTop), 0.0f, W);
    }
}

// =============================================================================
// resized
// =============================================================================

void HYPERLUSTAudioProcessorEditor::resized()
{
    const int mg = 20;
    const int iW = getWidth() - 2 * mg;

    // Header (y=0-32): BYPASS left, MAIN/ADV tab buttons right
    bypassButton.setBounds(mg, 5, 80, 22);
    {
        const int tabW = 62, tabH = 22, tabY = 5;
        const int tabX = getWidth() - mg - tabW * 2 - 6;
        mainTabButton.setBounds(tabX,            tabY, tabW, tabH);
        advTabButton .setBounds(tabX + tabW + 6, tabY, tabW, tabH);
    }

    // Preset bar (y=32, h=30): centered
    // Preset buttons widened to 58px so "Store A" / "Recall A" never truncate.
    {
        const int bH = 22, bY = 32 + 4;
        int x = (iW - 564) / 2 + mg;
        storeAButton      .setBounds(x, bY, 58, bH); x += 62;
        recallAButton     .setBounds(x, bY, 58, bH); x += 62;
        storeBButton      .setBounds(x, bY, 58, bH); x += 62;
        recallBButton     .setBounds(x, bY, 58, bH); x += 64;
        presetCombo       .setBounds(x, bY, 158, bH); x += 162;
        saveButton        .setBounds(x, bY, 38, bH);  x += 42;
        factoryResetButton.setBounds(x, bY, 32, bH);  x += 36;
        setDefaultButton  .setBounds(x, bY, 66, bH);
        presetLabel.setVisible(false);
    }

    if (currentPage == 0)
        layoutPage1();
    else
        layoutPage2();
}

// =============================================================================
// Conditional UI logic (spec §6 §7)
// =============================================================================

void HYPERLUSTAudioProcessorEditor::parameterChanged (const juce::String&, float)
{
    juce::Component::SafePointer<HYPERLUSTAudioProcessorEditor> safeThis (this);
    juce::MessageManager::callAsync ([safeThis]() mutable {
        if (safeThis != nullptr)
            safeThis->updateConditionalControls();
    });
}

void HYPERLUSTAudioProcessorEditor::applyVisualTheme()
{
    Ht::setPaletteIndex    (visStyleCombo.getSelectedItemIndex());
    Ht::setColorThemeIndex (visColorThemeCombo.getSelectedItemIndex());
    Ht::currentSpectrumStyle() = juce::jlimit (0, 3, visSpectrumStyleCombo.getSelectedItemIndex());

    customLookAndFeel.refreshColours();
    refreshLedRingColours();
    repaint();
}

void HYPERLUSTAudioProcessorEditor::refreshLedRingColours()
{
    // Cyan ring: GAIN, IN GAIN (tonal shaping)
    for (auto* s : { &gainSlider, &inputGainSlider })
        s->setColour(juce::Slider::rotarySliderFillColourId, Ht::cyan());
    // Pink ring: LEVEL, MID GAIN, MID FREQ, OCT MIX (creative/expressive)
    for (auto* s : { &levelSlider, &midGainSlider, &midFreqSlider, &octMixSlider })
        s->setColour(juce::Slider::rotarySliderFillColourId, Ht::pink());
    // Cyan ring: horizontal sliders (Width uses cyan per spec; WET/DRY uses pink)
    widthSlider .setColour(juce::Slider::rotarySliderFillColourId, Ht::cyan());
    widthSlider .setColour(juce::Slider::trackColourId,            Ht::cyan());
    wetDrySlider.setColour(juce::Slider::trackColourId,            Ht::pink());
    wetDrySlider.setColour(juce::Slider::rotarySliderFillColourId, Ht::pink());

    // Safety Limiter glows orange when ON (spec §3 colour table)
    limiterButton.setColour(HyperlustLookAndFeel::kActiveGlowColourId, Ht::orange());

    // Page-2 knobs with their own explicit ring colour (spec §3)
    transposeSlider .setColour(juce::Slider::rotarySliderFillColourId, Ht::cyan());
    phaseDelaySlider.setColour(juce::Slider::rotarySliderFillColourId, Ht::purple());
}

void HYPERLUSTAudioProcessorEditor::updateConditionalControls()
{
    auto getVal = [this](const juce::ParameterID& id) -> float {
        auto* p = audioProcessor.apvts.getRawParameterValue(id.getParamID());
        return p ? p->load() : 0.0f;
    };

    const bool octaveOn       = static_cast<int>(getVal(ParamIDs::octave)) != 0;
    const bool parallel       = octaveOn && (static_cast<int>(getVal(ParamIDs::octPlace)) == 1);
    const bool phaseOn        = getVal(ParamIDs::phaseOn) > 0.5f;
    const bool ngSyncOn       = getVal(ParamIDs::ngSync) > 0.5f;
    const int  sgModeVal      = static_cast<int>(getVal(ParamIDs::sgMode));
    const bool sgOn           = sgModeVal != 0;
    const bool sgSyncOn       = getVal(ParamIDs::sgSync) > 0.5f;
    const int  oversampleMode = static_cast<int>(getVal(ParamIDs::oversample));  // 0=1x 1=2x 2=4x
    const bool sgGranular = sgModeVal == 2;

    // Alpha/enabled feedback applies regardless of page
    octPlaceCombo.setEnabled(octaveOn);
    octPlaceCombo.setAlpha(octaveOn ? 1.0f : 0.4f);

    invertButton.setEnabled(phaseOn);
    invertButton.setAlpha(phaseOn ? 1.0f : 0.4f);
    phaseDelaySlider.setEnabled(phaseOn);
    phaseDelaySlider.setAlpha(phaseOn ? 1.0f : 0.4f);
    if (! phaseOn && invertButton.getToggleState())
    {
        if (auto* p = audioProcessor.apvts.getParameter(ParamIDs::phaseInvert.getParamID()))
            p->setValueNotifyingHost(0.0f);
    }

    const float sgAlpha = sgOn ? 1.0f : 0.35f;
    sgThreshSlider.setAlpha(sgAlpha);
    sgMixSlider   .setAlpha(sgAlpha);
    sgSyncButton  .setAlpha(sgAlpha);
    sgSmoothSlider.setAlpha(sgAlpha);

    // 4× oversampling CPU warning — shown any time 4× is selected, on both pages
    oversampleWarningLabel.setVisible(oversampleMode == 2);

    // Visibility of conditional controls only when on page 2
    if (currentPage == 1)
    {
        octMixSlider.setVisible(parallel);
        octMixLabel .setVisible(parallel);

        // Advanced gate controls are intentionally hidden (simplified UI).
        // The DSP still uses them; they are not driven by conditional visibility here.

        sgRateSlider  .setVisible(! sgSyncOn);
        sgRateLabel   .setVisible(! sgSyncOn);
        sgSyncDivCombo.setVisible(sgSyncOn);
        sgSyncDivLabel.setVisible(sgSyncOn);

        sgGrainSlider.setVisible(sgGranular);
        sgGrainLabel .setVisible(sgGranular);
    }
}

// =============================================================================
// Page navigation
// =============================================================================

void HYPERLUSTAudioProcessorEditor::setPage(int page)
{
    currentPage = page;
    resized();
    pageTransitionAlpha   = 1.0f;
    pageTransitionStartMs = juce::Time::getMillisecondCounterHiRes();
    repaint();
}

void HYPERLUSTAudioProcessorEditor::timerCallback()
{
    // ── Resync VISUALS combos after preset load ─────────────────────────────
    // The 3 VISUALS combos aren't bound via ComboBoxAttachment (they're
    // cosmetic properties, not host parameters), so PresetManager's
    // apvts.replaceState() doesn't automatically update them or re-theme.
    // Cheap int-compare each tick catches that case and any other out-of-band
    // state replacement (undo, session reload) uniformly.
    {
        auto& state = audioProcessor.apvts.state;
        // Clamp: an out-of-range persisted index (hand-edited or cross-version
        // preset) would make setSelectedItemIndex() below resolve to no item,
        // and getSelectedItemIndex() then returns -1 forever — comparing an
        // unclamped out-of-range value against that -1 would never match,
        // re-triggering applyVisualTheme() every tick indefinitely.
        const int styleIdx    = juce::jlimit (0, 4, (int) state.getProperty (ParamIDs::visStyleProp, 0));
        const int spectrumIdx = juce::jlimit (0, 3, (int) state.getProperty (ParamIDs::visSpectrumStyleProp, 0));
        const int colorIdx    = juce::jlimit (0, 3, (int) state.getProperty (ParamIDs::visColorThemeProp, 0));

        if (styleIdx    != visStyleCombo.getSelectedItemIndex()
         || spectrumIdx != visSpectrumStyleCombo.getSelectedItemIndex()
         || colorIdx    != visColorThemeCombo.getSelectedItemIndex())
        {
            visStyleCombo        .setSelectedItemIndex (styleIdx,    juce::dontSendNotification);
            visSpectrumStyleCombo.setSelectedItemIndex (spectrumIdx, juce::dontSendNotification);
            visColorThemeCombo   .setSelectedItemIndex (colorIdx,    juce::dontSendNotification);
            applyVisualTheme();
        }
    }

    // ── Page transition fade ──────────────────────────────────────────────────
    if (pageTransitionAlpha > 0.0f)
    {
        const float elapsed = static_cast<float> (
            juce::Time::getMillisecondCounterHiRes() - pageTransitionStartMs);
        pageTransitionAlpha = juce::jmax (0.0f, 1.0f - elapsed / 150.0f);
    }

    // ── Underglow animation ───────────────────────────────────────────────────
    {
        auto* visModeParam = audioProcessor.apvts.getRawParameterValue (
            ParamIDs::visMode.getParamID());
        const int visModeIdx = visModeParam ? static_cast<int> (visModeParam->load()) : 1;
        // 0 = Off, 1 = Auto, 2 = Manual

        auto* visIntParam = audioProcessor.apvts.getRawParameterValue (
            ParamIDs::visIntensity.getParamID());
        const float intensityParam = visIntParam ? visIntParam->load() : 0.25f;

        float target = 0.0f;
        if (visModeIdx == 2) // Manual
        {
            target = intensityParam;
        }
        else if (visModeIdx == 1) // Auto — spec: driven by gain + output + octave + width
        {
            const float rms       = audioProcessor.outputRmsLinear.load (std::memory_order_relaxed);
            auto* gainParam       = audioProcessor.apvts.getRawParameterValue (ParamIDs::gain.getParamID());
            auto* octaveParam     = audioProcessor.apvts.getRawParameterValue (ParamIDs::octave.getParamID());
            auto* widthParam      = audioProcessor.apvts.getRawParameterValue (ParamIDs::width.getParamID());
            const float gainNorm  = gainParam   ? gainParam->load()   / 60.0f  : 0.0f; // 0-60dB → 0-1
            const float octaveOn  = octaveParam ? (octaveParam->load() != 0.0f ? 1.0f : 0.0f) : 0.0f;
            const float widthNorm = widthParam  ? widthParam->load()  / 200.0f : 0.0f; // 0-200% → 0-1
            target = juce::jlimit (0.0f, 1.0f,
                rms * 3.5f + gainNorm * 0.20f + octaveOn * 0.10f + widthNorm * 0.10f);
            target *= (intensityParam / 0.25f);  // scale by sensitivity knob
            target  = juce::jlimit (0.0f, 1.0f, target);
        }
        // Off → target stays 0, level decays to zero

        const float alpha = (target > underglowLevel) ? 0.20f : 0.04f;
        underglowLevel += alpha * (target - underglowLevel);
    }

    // Breathing phase — always advances for idle animation
    underglowBreathPh = std::fmod (underglowBreathPh + 0.005f,
                                   juce::MathConstants<float>::twoPi);

    repaint();
}

void HYPERLUSTAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    if (pageTransitionAlpha > 0.0f)
    {
        g.setColour(juce::Colours::black.withAlpha(pageTransitionAlpha));
        g.fillAll();
    }
}

void HYPERLUSTAudioProcessorEditor::layoutPage1()
{
    const int mg = 20;
    const int iW = getWidth() - 2 * mg;
    const float yS = (float)getHeight() / 760.0f;
    const float xS = (float)getWidth()  / 800.0f;

    // ── DRIVE (header y~98, combo y~145) ──────────────────────────────────────
    {
        const int cW = static_cast<int>(300 * xS), cH = 30;
        modeCombo.setBounds((getWidth() - cW) / 2, static_cast<int>(145 * yS), cW, cH);
        modeCombo.setVisible(true);
        modeLabel.setVisible(true);
    }

    // ── CONTROLS (header y~211, knobs kY~261) ─────────────────────────────────
    {
        const float ks  = std::min(xS, yS);
        const int kSz   = static_cast<int>(110.0f * ks);
        const int kY    = static_cast<int>(261 * yS);
        const int slotW = iW / 4;
        auto kX = [&](int col) { return mg + col * slotW + (slotW - kSz) / 2; };

        gainSlider     .setBounds(kX(0), kY, kSz, kSz);  gainSlider     .setVisible(true);  gainLabel     .setVisible(true);
        levelSlider    .setBounds(kX(1), kY, kSz, kSz);  levelSlider    .setVisible(true);  levelLabel    .setVisible(true);
        inputGainSlider.setBounds(kX(2), kY, kSz, kSz);  inputGainSlider.setVisible(true);  inputGainLabel.setVisible(true);

        // DualKnob starts kLabelH above kY so its TONE label aligns with siblings.
        dualToneKnob->setBounds(kX(3), kY - static_cast<int>(18 * yS), kSz, kSz + static_cast<int>(18 * yS));
        dualToneKnob->setVisible(true);

        const int subY = kY + kSz + 5;
        const int subH = 20;
        gainSubLabel     .setBounds(kX(0), subY, kSz, subH);  gainSubLabel     .setVisible(true);
        levelSubLabel    .setBounds(kX(1), subY, kSz, subH);  levelSubLabel    .setVisible(true);
        inputGainSubLabel.setBounds(kX(2), subY, kSz, subH);  inputGainSubLabel.setVisible(true);
        toneSubLabel     .setBounds(kX(3), subY, kSz, subH);  toneSubLabel     .setVisible(true);
    }

    // ── Spectrum (header y~432, spectrum y~462) ────────────────────────────────
    {
        const int specY = static_cast<int>(462 * yS);
        const int specH = static_cast<int>(120 * yS);
        spectrumAnalyzer.setBounds(mg, specY, iW, specH);
        spectrumAnalyzer.setVisible(true);
    }

    // ── Vis footer row (y~622) ─────────────────────────────────────────────────
    {
        const int bH = 24, bY = static_cast<int>(622 * yS);
        int x = mg;
        anEnabledButton   .setBounds(x, bY, 74, bH); x += 78;
        visModeCombo      .setBounds(x, bY, 88, bH); x += 92;
        visIntensitySlider.setBounds(x, bY, 110, bH); x += 114;
        visMinimalButton  .setBounds(x, bY, 74, bH);
        anEnabledButton   .setVisible(true);
        visModeCombo      .setVisible(true);
        visIntensitySlider.setVisible(true);
        visMinimalButton  .setVisible(true);
        visModeLabel     .setVisible(true);
        visIntensityLabel.setVisible(true);
    }

    // ── "ADV FEATURES →" — bottom right corner ────────────────────────────────
    moreButton.setBounds(getWidth() - mg - 152, static_cast<int>(650 * yS), 152, 24);
    moreButton.setVisible(true);
    backButton.setVisible(false);

    // ── Hide all page-2 controls ───────────────────────────────────────────────
    visStyleCombo        .setVisible(false);  visStyleLabel        .setVisible(false);
    visSpectrumStyleCombo.setVisible(false);  visSpectrumStyleLabel.setVisible(false);
    visColorThemeCombo   .setVisible(false);  visColorThemeLabel   .setVisible(false);
    visColorLabel        .setVisible(false);
    transposeSlider        .setVisible(false);  transposeLabel .setVisible(false);
    monoInputButton        .setVisible(false);
    sgSmoothSlider         .setVisible(false);  sgSmoothLabel  .setVisible(false);
    oversampleWarningLabel .setVisible(false);
    midGainSlider   .setVisible(false);  midGainLabel   .setVisible(false);
    midFreqSlider   .setVisible(false);  midFreqLabel   .setVisible(false);
    octaveCombo     .setVisible(false);  octaveLabel    .setVisible(false);
    octPlaceCombo   .setVisible(false);  octPlaceLabel  .setVisible(false);
    octMixSlider    .setVisible(false);  octMixLabel    .setVisible(false);
    phaseButton     .setVisible(false);
    invertButton    .setVisible(false);
    phaseDelaySlider.setVisible(false);  phaseDelayLabel.setVisible(false);
    oversampleCombo .setVisible(false);  oversampleLabel.setVisible(false);
    inputModeCombo  .setVisible(false);  inputModeLabel .setVisible(false);
    widthSlider     .setVisible(false);  widthLabel     .setVisible(false);
    wetDrySlider    .setVisible(false);  wetDryLabel    .setVisible(false);
    limiterButton   .setVisible(false);
    ngEnabledButton .setVisible(false);
    ngThreshSlider  .setVisible(false);  ngThreshLabel   .setVisible(false);
    ngReductionSlider.setVisible(false); ngReductionLabel.setVisible(false);
    ngAttackSlider  .setVisible(false);  ngAttackLabel  .setVisible(false);
    ngHoldSlider    .setVisible(false);  ngHoldLabel    .setVisible(false);
    ngReleaseSlider .setVisible(false);  ngReleaseLabel .setVisible(false);
    ngHystSlider    .setVisible(false);  ngHystLabel    .setVisible(false);
    ngSyncButton    .setVisible(false);
    ngSyncDivCombo  .setVisible(false);  ngSyncDivLabel .setVisible(false);
    ngModeCombo     .setVisible(false);  ngModeLabel    .setVisible(false);
    ngScHPFSlider   .setVisible(false);  ngScHPFLabel   .setVisible(false);
    ngScLPFSlider   .setVisible(false);  ngScLPFLabel   .setVisible(false);
    ngOutputSlider  .setVisible(false);  ngOutputLabel  .setVisible(false);
    sgModeCombo     .setVisible(false);
    sgThreshSlider  .setVisible(false);  sgThreshLabel  .setVisible(false);
    sgMixSlider     .setVisible(false);  sgMixLabel     .setVisible(false);
    sgSyncButton    .setVisible(false);
    sgRateSlider    .setVisible(false);  sgRateLabel    .setVisible(false);
    sgSyncDivCombo  .setVisible(false);  sgSyncDivLabel .setVisible(false);
    sgGrainSlider   .setVisible(false);  sgGrainLabel   .setVisible(false);
}

void HYPERLUSTAudioProcessorEditor::layoutPage2()
{
    const float yS = static_cast<float> (getHeight()) / 760.0f;
    const float xS = static_cast<float> (getWidth())  / 800.0f;
    const float ks = std::min (xS, yS);

    auto iX = [&](int x) { return static_cast<int> (x * xS); };
    auto iY = [&](int y) { return static_cast<int> (y * yS); };
    auto iW = [&](int w) { return static_cast<int> (w * xS); };
    auto iH = [&](int h) { return static_cast<int> (h * yS); };

    const int lX = iX (20);
    const int rX = iX (394);
    const int kP = iX (Ht::kPad);
    const int tH = iY (Ht::kCardTH);

    // ── Hide page-1-only controls ────────────────────────────────────────────
    moreButton.setVisible (false);
    backButton.setBounds (iX (692), iY (717), iW (88), iH (24));
    backButton.setVisible (true);
    gainSlider.setVisible (false);        gainLabel.setVisible (false);
    levelSlider.setVisible (false);       levelLabel.setVisible (false);
    inputGainSlider.setVisible (false);   inputGainLabel.setVisible (false);
    dualToneKnob->setVisible (false);
    modeCombo.setVisible (false);         modeLabel.setVisible (false);
    spectrumAnalyzer.setVisible (false);
    gainSubLabel.setVisible (false);      levelSubLabel.setVisible (false);
    inputGainSubLabel.setVisible (false); toneSubLabel.setVisible (false);

    // Also hide footer vis controls from any prior card placement
    anEnabledButton   .setVisible (false);
    visModeCombo      .setVisible (false);
    visIntensitySlider.setVisible (false);
    visMinimalButton  .setVisible (false);

    // ── LEFT COLUMN: MID EQ | ROUTING | NOISE GATE ──────────────────────────

    // MID EQ card (lX, y=72, h=150)
    {
        const int kSz    = static_cast<int> (85.0f * ks);
        const int cardTop = iY (72);
        const int kY     = cardTop + tH + iY (16) + kP;
        int x = lX + kP + iW (20);
        midGainSlider.setBounds (x, kY, kSz, kSz);  midGainSlider.setVisible (true);  midGainLabel.setVisible (true);  x += kSz + iW (24);
        midFreqSlider.setBounds (x, kY, kSz, kSz);  midFreqSlider.setVisible (true);  midFreqLabel.setVisible (true);
    }

    // ROUTING card (lX, y=230, h=140) — OVERSAMPLE | INPUT | LIMITER | MONO
    {
        const int cardTop = iY (230);
        const int r1Y = cardTop + tH + kP;
        const int r2Y = r1Y + iY (28) + iY (18);
        int x = lX + kP;
        oversampleCombo.setBounds (x, r1Y, iW (78), iH (26));  oversampleCombo.setVisible (true);  oversampleLabel.setVisible (true);
        // Warning label sits below the combo; visibility driven by updateConditionalControls
        oversampleWarningLabel.setBounds (x, r1Y + iH (28), iW (340), iH (18));
        x += iW (86);
        inputModeCombo .setBounds (x, r1Y, iW (76), iH (26));  inputModeCombo .setVisible (true);  inputModeLabel .setVisible (true);  x += iW (84);
        limiterButton  .setBounds (x, r1Y, iW (62), iH (26));  limiterButton  .setVisible (true);                                      x += iW (70);
        monoInputButton.setBounds (x, r1Y, iW (52), iH (26));  monoInputButton.setVisible (true);
        x = lX + kP;
        widthSlider .setBounds (x, r2Y, iW (140), iH (22));  widthSlider .setVisible (true);  widthLabel .setVisible (true);  x += iW (148);
        wetDrySlider.setBounds (x, r2Y, iW (140), iH (22));  wetDrySlider.setVisible (true);  wetDryLabel.setVisible (true);
    }

    // NOISE GATE card (lX, y=378, h=130) — simplified: GATE enable toggle + THRESH knob
    // Advanced params (reduction, attack, hold, release, hyst, sidechain) remain in APVTS
    // for preset compatibility but are not shown — sensible spec defaults handle them.
    {
        const int cardTop = iY (378);
        const int kSz     = static_cast<int> (78.0f * ks);
        const int kY      = cardTop + tH + iY (10) + kP;
        const int bH      = iH (26);
        const int enW     = iW (52);
        const int bY      = kY + (kSz - bH) / 2;

        int x = lX + kP;
        ngEnabledButton.setBounds (x, bY, enW, bH);    ngEnabledButton.setVisible (true);   x += enW + iW (16);
        ngThreshSlider .setBounds (x, kY, kSz, kSz);   ngThreshSlider .setVisible (true);   ngThreshLabel.setVisible (true);

        // Hide all advanced gate controls — DSP still uses them at spec defaults
        ngReductionSlider.setVisible (false); ngReductionLabel.setVisible (false);
        ngAttackSlider   .setVisible (false); ngAttackLabel   .setVisible (false);
        ngHoldSlider     .setVisible (false); ngHoldLabel     .setVisible (false);
        ngReleaseSlider  .setVisible (false); ngReleaseLabel  .setVisible (false);
        ngHystSlider     .setVisible (false); ngHystLabel     .setVisible (false);
        ngSyncButton     .setVisible (false);
        ngSyncDivCombo   .setVisible (false); ngSyncDivLabel  .setVisible (false);
        ngModeCombo      .setVisible (false); ngModeLabel     .setVisible (false);
        ngScHPFSlider    .setVisible (false); ngScHPFLabel    .setVisible (false);
        ngScLPFSlider    .setVisible (false); ngScLPFLabel    .setVisible (false);
        ngOutputSlider   .setVisible (false); ngOutputLabel   .setVisible (false);
    }

    // ── RIGHT COLUMN: OCTAVE | PHASE | SPECTRAL GATE | VISUALS ─────────────

    // OCTAVE + TRANSPOSE card (rX, y=72, h=160)
    {
        const int cardTop = iY (72);
        const int cH  = iH (26);
        const int cY  = cardTop + tH + kP;
        const int sY  = cY + cH + iY (16);   // oct mix slider (conditional)
        const int tSz = static_cast<int> (95.0f * ks);  // TRANSPOSE knob size
        const int tY  = cardTop + tH + kP + iY (8);     // knob y — vertically centered in card
        int x = rX + kP;
        octaveCombo  .setBounds (x, cY, iW (82), cH);  octaveCombo  .setVisible (true);  octaveLabel  .setVisible (true);  x += iW (90);
        octPlaceCombo.setBounds (x, cY, iW (88), cH);  octPlaceCombo.setVisible (true);  octPlaceLabel.setVisible (true);
        octMixSlider .setBounds (rX + kP, sY, iW (120), iH (22));  // vis: updateConditionalControls

        // TRANSPOSE knob — right side of OCTAVE card
        const int tX = rX + iW (230);
        transposeSlider.setBounds (tX, tY, tSz, tSz);  transposeSlider.setVisible (true);  transposeLabel.setVisible (true);
    }

    // PHASE card (rX, y=240, h=140) — PHASE toggle | INVERT toggle | PHASE° dial
    {
        const int cardTop = iY (240);
        const int kSz     = static_cast<int> (78.0f * ks);
        const int labelH  = iH (16);
        const int labelY  = cardTop + tH + kP;
        const int kY      = labelY + labelH + iY (2);
        const int bH      = iH (28);
        const int bY      = kY + (kSz - bH) / 2;   // center buttons with knob
        int x = rX + kP;
        phaseButton     .setBounds (x, bY, iW (78), bH);  phaseButton .setVisible (true);  x += iW (86);
        invertButton    .setBounds (x, bY, iW (78), bH);  invertButton.setVisible (true);
        // PHASE° dial — right side
        const int knobX = rX + iW (230);
        phaseDelaySlider.setBounds (knobX, kY, kSz, kSz);  phaseDelaySlider.setVisible (true);  phaseDelayLabel.setVisible (true);
    }

    // SPECTRAL GATE card (rX, y=388, h=140)
    {
        const int cardTop = iY (388);
        const int r1Y = cardTop + tH + kP;
        const int r2Y = r1Y + iH (22) + iY (24);
        int x = rX + kP;
        sgModeCombo   .setBounds (x, r1Y, iW (82), iH (26));  sgModeCombo   .setVisible (true);  sgModeLabel  .setVisible (false);  x += iW (90);
        sgThreshSlider.setBounds (x, r1Y, iW (96),  iH (22));  sgThreshSlider.setVisible (true);  sgThreshLabel.setVisible (true);   x += iW (104);
        sgMixSlider   .setBounds (x, r1Y, iW (78),  iH (22));  sgMixSlider   .setVisible (true);  sgMixLabel   .setVisible (true);   x += iW (86);
        sgSyncButton  .setBounds (x, r1Y, iW (44),  iH (26));  sgSyncButton  .setVisible (true);
        x = rX + kP;
        // SMOOTH ms always visible when sg active (left of row 2)
        const bool sgActive = (static_cast<int> (
            audioProcessor.apvts.getRawParameterValue (ParamIDs::sgMode.getParamID())->load()) != 0);
        sgSmoothSlider.setBounds (x, r2Y, iW (86), iH (22));  sgSmoothSlider.setVisible (sgActive);  sgSmoothLabel.setVisible (sgActive);
        // Rate / SyncDiv / Grain conditional (right of row 2)
        sgRateSlider  .setBounds (x + iW (94),  r2Y, iW (80), iH (22));  // vis: updateConditionalControls
        sgSyncDivCombo.setBounds (x + iW (94),  r2Y, iW (52), iH (26));  // vis: updateConditionalControls
        sgGrainSlider .setBounds (x + iW (182), r2Y, iW (80), iH (22));  // vis: updateConditionalControls
    }

    // VISUALS card (rX, y=536, h=110)
    {
        const int cardTop = iY (536);
        const int rowH   = iH (26);
        const int labelH = iH (16);
        const int colW   = iW (180);   // each of the two columns inside the card
        const int gap    = iW (12);

        // Row 1 top labels
        const int labelY = cardTop + tH + kP;
        const int row1Y  = labelY + labelH + iY (2);
        const int labelY2= row1Y + rowH + iY (10);
        const int row2Y  = labelY2 + labelH + iY (2);

        int lCol = rX + kP;
        int rCol = rX + kP + colW + gap;

        visStyleLabel       .setBounds (lCol, labelY,  colW, labelH);  visStyleLabel       .setVisible (true);
        visStyleCombo       .setBounds (lCol, row1Y,   colW, rowH);    visStyleCombo       .setVisible (true);
        visColorLabel       .setBounds (rCol, labelY,  colW, labelH);  visColorLabel       .setVisible (true);
        // Color swatch is drawn in paint() — no interactive control needed yet.

        visSpectrumStyleLabel.setBounds (lCol, labelY2, colW, labelH); visSpectrumStyleLabel.setVisible (true);
        visSpectrumStyleCombo.setBounds (lCol, row2Y,   colW, rowH);   visSpectrumStyleCombo.setVisible (true);
        visColorThemeLabel   .setBounds (rCol, labelY2, colW, labelH); visColorThemeLabel   .setVisible (true);
        visColorThemeCombo   .setBounds (rCol, row2Y,   colW, rowH);   visColorThemeCombo   .setVisible (true);

        visModeLabel     .setVisible (false);
        visIntensityLabel.setVisible (false);
    }

    // ── Footer vis controls — same strip as page 1 but on page 2 ────────────
    {
        const int mg = 20;
        const int bH = 24, bY = static_cast<int> (692.0f * yS);
        int x = mg;
        anEnabledButton   .setBounds (x, bY, 74, bH);  x += 78;
        visModeCombo      .setBounds (x, bY, 88, bH);  x += 92;
        visIntensitySlider.setBounds (x, bY, 110, bH); x += 114;
        visMinimalButton  .setBounds (x, bY, 74, bH);
        anEnabledButton   .setVisible (true);
        visModeCombo      .setVisible (true);
        visIntensitySlider.setVisible (true);
        visMinimalButton  .setVisible (true);
        visModeLabel      .setVisible (false);
        visIntensityLabel .setVisible (false);
    }

    updateConditionalControls();
}

// =============================================================================
// Preset helpers
// =============================================================================

void HYPERLUSTAudioProcessorEditor::refreshPresetCombo()
{
    presetCombo.clear(juce::dontSendNotification);
    presetComboFiles.clear();

    int id = 1;
    for (auto& f : audioProcessor.presetManager.getFactoryPresets())
    {
        presetCombo.addItem("[F] " + f.getFileNameWithoutExtension(), id++);
        presetComboFiles.add(f);
    }
    for (auto& f : audioProcessor.presetManager.getUserPresets())
    {
        presetCombo.addItem("[U] " + f.getFileNameWithoutExtension(), id++);
        presetComboFiles.add(f);
    }
}

void HYPERLUSTAudioProcessorEditor::onPresetSelected()
{
    const int idx = presetCombo.getSelectedId() - 1;
    if (idx >= 0 && idx < presetComboFiles.size())
        audioProcessor.presetManager.loadPreset(presetComboFiles[idx]);
}

void HYPERLUSTAudioProcessorEditor::onSaveClicked()
{
    auto* alert = new juce::AlertWindow("Save Preset",
                                        "Enter a name for this preset:",
                                        juce::AlertWindow::NoIcon);
    alert->addTextEditor("name", "", "Name:");
    alert->addButton("Save",   1, juce::KeyPress(juce::KeyPress::returnKey));
    alert->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    juce::Component::SafePointer<HYPERLUSTAudioProcessorEditor> safeThis (this);
    alert->enterModalState(true,
        juce::ModalCallbackFunction::create([safeThis, alert](int result)
        {
            if (result == 1 && safeThis != nullptr)
            {
                const auto name = alert->getTextEditorContents("name");
                if (name.isNotEmpty() && safeThis->audioProcessor.presetManager.savePreset(name))
                    safeThis->refreshPresetCombo();
            }
        }),
        true);
}

// =============================================================================
// Preset context menu (right-click on combo)
// =============================================================================

void HYPERLUSTAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent == &presetCombo && e.mods.isRightButtonDown())
        showPresetContextMenu();
}

void HYPERLUSTAudioProcessorEditor::showPresetContextMenu()
{
    const int idx = presetCombo.getSelectedId() - 1;
    if (idx < 0 || idx >= presetComboFiles.size())
        return;

    auto file   = presetComboFiles[idx];
    bool isUser = file.isAChildOf(audioProcessor.presetManager.getUserPresetDirectory());

    juce::PopupMenu menu;
    menu.addItem(1, "Rename\xe2\x80\xa6", isUser);
    menu.addItem(2, "Delete",             isUser);

    juce::Component::SafePointer<HYPERLUSTAudioProcessorEditor> safeThis (this);
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(presetCombo),
        [safeThis, file](int result)
        {
            if (safeThis == nullptr)
                return;

            if (result == 1)
            {
                auto* alert = new juce::AlertWindow(
                    "Rename Preset", "Enter a new name:", juce::AlertWindow::NoIcon);
                alert->addTextEditor("name", file.getFileNameWithoutExtension(), "Name:");
                alert->addButton("OK",     1, juce::KeyPress(juce::KeyPress::returnKey));
                alert->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

                alert->enterModalState(true,
                    juce::ModalCallbackFunction::create([safeThis, alert, file](int r)
                    {
                        if (r == 1 && safeThis != nullptr)
                        {
                            auto newName = alert->getTextEditorContents("name").trim();
                            if (newName.isNotEmpty())
                            {
                                safeThis->audioProcessor.presetManager.renamePreset(file, newName);
                                safeThis->refreshPresetCombo();
                            }
                        }
                    }),
                    true);
            }
            else if (result == 2)
            {
                juce::AlertWindow::showOkCancelBox(
                    juce::AlertWindow::WarningIcon,
                    "Delete Preset",
                    "Delete \xe2\x80\x9c" + file.getFileNameWithoutExtension() + "\xe2\x80\x9d?",
                    "Delete", "Cancel", nullptr,
                    juce::ModalCallbackFunction::create([safeThis, file](int r)
                    {
                        if (r == 1 && safeThis != nullptr)
                        {
                            safeThis->audioProcessor.presetManager.deletePreset(file);
                            safeThis->refreshPresetCombo();
                        }
                    }));
            }
        });
}

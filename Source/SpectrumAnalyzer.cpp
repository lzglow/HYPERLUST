#include "SpectrumAnalyzer.h"
#include "PluginProcessor.h"
#include "Parameters.h"
#include "HyperlustTheme.h"

static constexpr int   kHoldTicks = 12;     // 500ms hold at 25 Hz
static constexpr float kPeakDecay = 0.912f; // 20 dB/s at 25 Hz

SpectrumAnalyzer::SpectrumAnalyzer (HYPERLUSTAudioProcessor& p)
    : proc (p)
{
    accumBuf.resize (static_cast<size_t> (kFftSize * 2), 0.0f);
    setOpaque (true);          // parent never redraws behind us — no cascade flicker
    setBufferedToImage (true); // atomic blit to screen — no partial-clear flash
    // Timer is started in parentHierarchyChanged() so it only runs when a display is present.
}

SpectrumAnalyzer::~SpectrumAnalyzer()
{
    stopTimer();
}

void SpectrumAnalyzer::parentHierarchyChanged()
{
    if (isShowing())
        startTimerHz (25);
    else
        stopTimer();
}

// =============================================================================
// Timer — GUI thread at 25 Hz
// =============================================================================

void SpectrumAnalyzer::timerCallback()
{
    // Check minimal mode throttle (15 Hz)
    auto* minimalParam = proc.apvts.getRawParameterValue (ParamIDs::visMinimal.getParamID());
    bool  minimal = (minimalParam != nullptr) && (minimalParam->load() > 0.5f);
    if (minimal)
    {
        if ((++minimalTick & 1) != 0)
            return;
    }

    isHostPlaying = true;

    auto* anParam = proc.apvts.getRawParameterValue (ParamIDs::anEnabled.getParamID());
    bool  anEnabled = (anParam == nullptr) || (anParam->load() > 0.5f);

    if (! anEnabled)
    {
        repaint();
        return;
    }

    // ── Drain FIFO ────────────────────────────────────────────────────────────
    const int avail  = proc.specFifo.getNumReady();
    const int toRead = juce::jmin (avail, kFftSize * 2 - accumFill);

    if (toRead > 0)
    {
        int s1, n1, s2, n2;
        proc.specFifo.prepareToRead (toRead, s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) accumBuf[static_cast<size_t> (accumFill++)] = proc.specFifoData[static_cast<size_t> (s1 + i)];
        for (int i = 0; i < n2; ++i) accumBuf[static_cast<size_t> (accumFill++)] = proc.specFifoData[static_cast<size_t> (s2 + i)];
        proc.specFifo.finishedRead (n1 + n2);
    }
    else if (avail > 0)
    {
        // accumBuf full — discard stale samples
        int s1, n1, s2, n2;
        proc.specFifo.prepareToRead (avail, s1, n1, s2, n2);
        proc.specFifo.finishedRead (n1 + n2);
    }
    // (no early-return when silent — background animation still needs repainting)

    if (accumFill < kFftSize)
    {
        for (auto& v : smoothed) v *= 0.92f;
        repaint();
        return;
    }

    // ── Run FFT ───────────────────────────────────────────────────────────────
    int offset = accumFill - kFftSize;
    std::copy_n (accumBuf.data() + offset, kFftSize, fftWorkBuf.data());
    std::fill   (fftWorkBuf.begin() + kFftSize, fftWorkBuf.end(), 0.0f);

    // 50% overlap: keep half-window for next call
    int keep = kFftSize / 2;
    std::copy_n (accumBuf.data() + accumFill - keep, keep, accumBuf.data());
    accumFill = keep;

    window.multiplyWithWindowingTable (fftWorkBuf.data(), static_cast<size_t> (kFftSize));
    fft.performFrequencyOnlyForwardTransform (fftWorkBuf.data());

    // ── Smooth bins ───────────────────────────────────────────────────────────
    const float minDb  = -80.0f;
    const float maxDb  =   0.0f;
    const float decay  =  0.82f; // beat-reactive
    const float attack =  1.0f - decay;
    const float norm   = static_cast<float> (kFftSize / 2);

    for (int i = 0; i < kFftSize / 2; ++i)
    {
        float mag   = fftWorkBuf[i] / norm;
        float db    = juce::Decibels::gainToDecibels (mag, minDb);
        float level = juce::jlimit (0.0f, 1.0f,
                                    juce::jmap (db, minDb, maxDb, 0.0f, 1.0f));
        smoothed[i] = smoothed[i] * decay + level * attack;
    }

    // ── Compute per-bar levels ────────────────────────────────────────────────
    const double sr     = proc.specSampleRate;
    const float  logMin = std::log10 (20.0f);
    const float  logMax = std::log10 (20000.0f);

    for (int b = 0; b < kNumBars; ++b)
    {
        float xNormLo = static_cast<float> (b)     / kNumBars;
        float xNormHi = static_cast<float> (b + 1) / kNumBars;

        float freqLo = std::pow (10.0f, logMin + xNormLo * (logMax - logMin));
        float freqHi = std::pow (10.0f, logMin + xNormHi * (logMax - logMin));

        int binLo = juce::jlimit (0, kFftSize / 2 - 1,
                                   static_cast<int> (freqLo * kFftSize / sr));
        int binHi = juce::jlimit (0, kFftSize / 2 - 1,
                                   static_cast<int> (freqHi * kFftSize / sr));

        float sum = 0.0f;
        int   cnt = binHi - binLo + 1;
        for (int bin = binLo; bin <= binHi; ++bin)
            sum += smoothed[bin];

        barLevels[b] = (cnt > 0) ? sum / static_cast<float> (cnt) : 0.0f;
    }

    // ── Update peak hold ──────────────────────────────────────────────────────
    for (int b = 0; b < kNumBars; ++b)
    {
        if (barLevels[b] >= peakLevels[b])
        {
            peakLevels[b] = barLevels[b];
            peakHold[b]   = kHoldTicks;
        }
        else if (peakHold[b] > 0)
        {
            --peakHold[b];
        }
        else
        {
            peakLevels[b] *= kPeakDecay;
        }
    }

    repaint();
}

// =============================================================================
// paint
// =============================================================================

void SpectrumAnalyzer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // ── Static dark background ────────────────────────────────────────────────
    g.setColour (Ht::bgPrimary().darker (0.4f));
    g.fillAll();
    g.fillRoundedRectangle (bounds, 8.0f);

    auto* anParam   = proc.apvts.getRawParameterValue (ParamIDs::anEnabled.getParamID());
    bool  anEnabled = (anParam == nullptr) || (anParam->load() > 0.5f);

    if (! anEnabled)
    {
        g.setColour (Ht::textMut());
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText ("SPECTRUM OFF", bounds, juce::Justification::centred);
        g.setColour (Ht::panelBorder());
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
        return;
    }

    auto* visModeParam = proc.apvts.getRawParameterValue (ParamIDs::visMode.getParamID());
    auto* visIntParam  = proc.apvts.getRawParameterValue (ParamIDs::visIntensity.getParamID());

    int   visMode      = (visModeParam != nullptr) ? static_cast<int> (visModeParam->load()) : 1;
    float visIntensity = (visIntParam  != nullptr) ? visIntParam->load() : 0.5f;

    if (visMode == 0)
    {
        g.setColour (Ht::bgPrimary());
        g.fillRoundedRectangle (bounds, 8.0f);
        g.setColour (Ht::panelBorder());
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
        return;
    }

    float intensity = (visMode == 1) ? 0.85f : juce::jlimit (0.1f, 1.0f, visIntensity);

    // Dim when host is paused
    if (! isHostPlaying)
        intensity *= 0.3f;

    auto specArea = bounds.reduced (2.0f, 2.0f);
    specArea.removeFromBottom (14.0f);

    const int style = Ht::currentSpectrumStyle();
    switch (style)
    {
        case 1: drawSpectrumMinimal  (g, specArea, intensity); break;
        case 2: drawSpectrumPeakHold (g, specArea, intensity); break;
        case 3: drawWaterfall        (g, specArea, intensity); break;
        default:
            drawGrid     (g, specArea);
            drawSpectrum (g, specArea, intensity);
            break;
    }

    // Border — accent tint
    g.setColour (Ht::pink().withAlpha (0.18f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
    // Outer faint glow
    g.setColour (Ht::pink().withAlpha (0.06f));
    g.drawRoundedRectangle (bounds.expanded (1.5f), 9.5f, 3.0f);
}

// =============================================================================
// drawSpectrum — Full mode: 60 frequency bars + grid + peak-hold dots
// =============================================================================

void SpectrumAnalyzer::drawSpectrum (juce::Graphics& g,
                                      juce::Rectangle<float> area,
                                      float intensity)
{
    const float aX      = area.getX();
    const float aW      = area.getWidth();
    const float aH      = area.getHeight();
    const float aBottom = area.getBottom();
    const float barSlot = aW / static_cast<float> (kNumBars);
    const float barW    = std::max (1.0f, barSlot - 1.5f);

    const auto& ct = Ht::currentColorTheme();
    const juce::Colour base (ct.specBase);
    const juce::Colour tip  (ct.specTip);

    for (int b = 0; b < kNumBars; ++b)
    {
        const float level = barLevels[b];
        if (level < 0.005f) continue;

        const float barH = level * aH;
        const float xPos = aX + static_cast<float> (b) * barSlot;

        // Gradient: base colour at the bar's base → tip colour at the bar's tip
        float t = (float) b / (float) (kNumBars - 1);
        juce::Colour tipCol  = base.interpolatedWith (tip, t).withAlpha (intensity * 0.92f);
        juce::Colour baseCol = tipCol.withAlpha (intensity * 0.07f);

        juce::ColourGradient grad (tipCol,  0.0f, aBottom - barH,
                                    baseCol, 0.0f, aBottom, false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (xPos, aBottom - barH, barW, barH, 1.0f);

        // Peak hold dots
        if (peakLevels[b] > 0.02f)
        {
            const float py = aBottom - peakLevels[b] * aH;
            g.setColour (tipCol.brighter (0.3f).withAlpha (intensity * 0.85f));
            g.fillRoundedRectangle (xPos, py, barW, 2.0f, 1.0f);
        }
    }
}

// =============================================================================
// drawSpectrumMinimal — sparser bar density, no grid, no peak-hold dots.
// (Distinct from Page 1's MINIMAL button, which throttles refresh rate —
// this is a visual-density mode, not a performance one.)
// =============================================================================

void SpectrumAnalyzer::drawSpectrumMinimal (juce::Graphics& g,
                                             juce::Rectangle<float> area,
                                             float intensity)
{
    const float aX      = area.getX();
    const float aW      = area.getWidth();
    const float aH      = area.getHeight();
    const float aBottom = area.getBottom();
    const float barSlot = (aW / static_cast<float> (kNumBars)) * 2.0f; // half density
    const float barW    = std::max (1.5f, barSlot - 3.0f);

    const auto& ct = Ht::currentColorTheme();
    const juce::Colour base (ct.specBase);
    const juce::Colour tip  (ct.specTip);

    for (int b = 0; b < kNumBars; b += 2)
    {
        const float level = barLevels[b];
        if (level < 0.005f) continue;

        const float barH = level * aH;
        const float xPos = aX + static_cast<float> (b) * (aW / static_cast<float> (kNumBars));

        float t = (float) b / (float) (kNumBars - 1);
        juce::Colour col = base.interpolatedWith (tip, t).withAlpha (intensity * 0.75f);

        g.setColour (col);
        g.fillRoundedRectangle (xPos, aBottom - barH, barW, barH, 1.5f);
    }
}

// =============================================================================
// drawSpectrumPeakHold — bars dimmed to a faint floor, only each bar's slow-
// decay peak indicator is bright — emphasizes transients over sustained level.
// =============================================================================

void SpectrumAnalyzer::drawSpectrumPeakHold (juce::Graphics& g,
                                              juce::Rectangle<float> area,
                                              float intensity)
{
    const float aX      = area.getX();
    const float aW      = area.getWidth();
    const float aH      = area.getHeight();
    const float aBottom = area.getBottom();
    const float barSlot = aW / static_cast<float> (kNumBars);
    const float barW    = std::max (1.0f, barSlot - 1.5f);

    const auto& ct = Ht::currentColorTheme();
    const juce::Colour base (ct.specBase);
    const juce::Colour tip  (ct.specTip);

    for (int b = 0; b < kNumBars; ++b)
    {
        const float xPos = aX + static_cast<float> (b) * barSlot;
        float t = (float) b / (float) (kNumBars - 1);
        juce::Colour col = base.interpolatedWith (tip, t);

        // Faint floor bar — just enough to show where the bar "lives"
        const float level = barLevels[b];
        if (level >= 0.005f)
        {
            const float barH = level * aH;
            g.setColour (col.withAlpha (intensity * 0.12f));
            g.fillRoundedRectangle (xPos, aBottom - barH, barW, barH, 1.0f);
        }

        // Bright peak tick — the star of this mode
        if (peakLevels[b] > 0.02f)
        {
            const float py = aBottom - peakLevels[b] * aH;
            g.setColour (col.brighter (0.3f).withAlpha (intensity * 0.95f));
            g.fillRoundedRectangle (xPos, py, barW, 3.0f, 1.5f);
        }
    }
}

// =============================================================================
// drawWaterfall — scrolling 2D spectrogram history.
// =============================================================================

void SpectrumAnalyzer::drawWaterfall (juce::Graphics& g,
                                       juce::Rectangle<float> area,
                                       float intensity)
{
    const int w = juce::jmax (1, (int) area.getWidth());
    const int h = juce::jmax (1, (int) area.getHeight());

    if (! waterfallImg.isValid() || waterfallImg.getWidth() != w || waterfallImg.getHeight() != h)
        waterfallImg = juce::Image (juce::Image::ARGB, w, h, true);

    // Scroll existing history up by one row in place, discarding the top row.
    // moveImageSection() shifts pixels within the same backing image — no new
    // Image allocation or full-frame blit needed every paint call.
    if (h > 1)
        waterfallImg.moveImageSection (0, 0, 0, 1, w, h - 1);

    // Draw the newest frame's bar levels into the bottom row, colour-mapped
    // through the active COLOR theme.
    const auto& ct = Ht::currentColorTheme();
    const juce::Colour base (ct.specBase);
    const juce::Colour tip  (ct.specTip);
    const float barSlot = (float) w / (float) kNumBars;

    juce::Graphics rowG (waterfallImg);
    for (int b = 0; b < kNumBars; ++b)
    {
        const float level = juce::jlimit (0.0f, 1.0f, barLevels[b]);
        juce::Colour col = base.interpolatedWith (tip, (float) b / (float) (kNumBars - 1))
                               .withAlpha (juce::jmax (0.05f, level) * intensity);
        rowG.setColour (col);
        rowG.fillRect (juce::Rectangle<float> ((float) b * barSlot, (float) (h - 1), barSlot + 1.0f, 1.0f));
    }

    g.drawImageAt (waterfallImg, (int) area.getX(), (int) area.getY());
}

// =============================================================================
// drawGrid
// =============================================================================

void SpectrumAnalyzer::drawGrid (juce::Graphics& g, juce::Rectangle<float> area)
{
    static const float kFreqs[]  = { 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    static const char* kLabels[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };

    const float logMin = std::log10 (20.0f);
    const float logMax = std::log10 (20000.0f);

    g.setFont (juce::Font (juce::FontOptions (8.5f)));

    for (int i = 0; i < static_cast<int> (std::size (kFreqs)); ++i)
    {
        float xNorm = (std::log10 (kFreqs[i]) - logMin) / (logMax - logMin);
        float x     = area.getX() + xNorm * area.getWidth();

        g.setColour (Ht::panelBorder());
        g.drawVerticalLine (static_cast<int> (x), area.getY(), area.getBottom());

        g.setColour (Ht::textMut());
        g.drawText (kLabels[i],
                    juce::Rectangle<float> (x - 14.0f, area.getBottom() + 1.0f, 28.0f, 13.0f),
                    juce::Justification::centred);
    }
}

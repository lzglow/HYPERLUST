#pragma once
#include <JuceHeader.h>
#include "HyperlustTheme.h"

// ============================================================================
//  HyperlustLookAndFeel  —  centralised visual style for all JUCE components.
//  Colour tokens come from HyperlustTheme.h (Ht:: namespace).
// ============================================================================
class HyperlustLookAndFeel : public juce::LookAndFeel_V4
{
public:
    // Custom colour slot: set on a button to override the active-state border/glow colour.
    // Default (unset) falls back to kPink.
    static constexpr int kActiveGlowColourId = 0x10870001;
    HyperlustLookAndFeel()
    {
        refreshColours();
    }

    // Re-resolves every cached JUCE ColourId from Ht::currentPalette(). JUCE's
    // setColour() calls populate a per-instance lookup table once — findColour()
    // reads that cache, it does not re-derive from Ht:: on its own — so this
    // must be called again whenever the active STYLE palette changes, or the
    // cached colours will silently keep showing the old theme.
    void refreshColours()
    {
        // ── Sliders ────────────────────────────────────────────────────────
        setColour (juce::Slider::thumbColourId,               Ht::pink());
        setColour (juce::Slider::rotarySliderFillColourId,    Ht::pink());
        setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xFF090814));
        setColour (juce::Slider::trackColourId,               juce::Colour (0xFF090814));
        setColour (juce::Slider::backgroundColourId,          Ht::bgSecondary());

        // ── Buttons ────────────────────────────────────────────────────────
        setColour (juce::TextButton::buttonColourId,   Ht::panelFill());
        setColour (juce::TextButton::buttonOnColourId, Ht::panelFill());
        setColour (juce::TextButton::textColourOffId,  Ht::textLo());
        setColour (juce::TextButton::textColourOnId,   Ht::textHi());

        // ── ComboBox ───────────────────────────────────────────────────────
        setColour (juce::ComboBox::backgroundColourId,         Ht::bgPrimary());
        setColour (juce::ComboBox::outlineColourId,            Ht::panelBorder());
        setColour (juce::ComboBox::textColourId,               Ht::textHi());
        setColour (juce::ComboBox::arrowColourId,              Ht::cyan().withAlpha (0.65f));
        setColour (juce::ComboBox::focusedOutlineColourId,     Ht::cyan().withAlpha (0.65f));

        // ── Labels ─────────────────────────────────────────────────────────
        setColour (juce::Label::textColourId,           Ht::textLo());
        setColour (juce::Label::backgroundColourId,     juce::Colours::transparentBlack);
        setColour (juce::Label::outlineColourId,        juce::Colours::transparentBlack);

        // ── PopupMenu ──────────────────────────────────────────────────────
        setColour (juce::PopupMenu::backgroundColourId,
                   Ht::bgSecondary());
        setColour (juce::PopupMenu::textColourId,               Ht::textHi());
        setColour (juce::PopupMenu::highlightedBackgroundColourId,
                   Ht::pink().withAlpha (0.30f));
        setColour (juce::PopupMenu::highlightedTextColourId,    Ht::textHi());

        // ── AlertWindow ────────────────────────────────────────────────────
        setColour (juce::AlertWindow::backgroundColourId, Ht::bgSecondary());
        setColour (juce::AlertWindow::textColourId,       Ht::textHi());
        setColour (juce::AlertWindow::outlineColourId,    Ht::panelBorder());

        // ── TextEditor (inside AlertWindow) ────────────────────────────────
        setColour (juce::TextEditor::backgroundColourId, Ht::bgPrimary());
        setColour (juce::TextEditor::textColourId,       Ht::textHi());
        setColour (juce::TextEditor::outlineColourId,    Ht::panelBorder());
        setColour (juce::TextEditor::focusedOutlineColourId, Ht::cyan().withAlpha (0.65f));
        setColour (juce::TextEditor::highlightColourId,  Ht::pink().withAlpha (0.35f));
    }

    // =========================================================================
    //  Rotary slider — glossy sphere with LED arc
    // =========================================================================
    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        using namespace juce;
        auto bounds   = Rectangle<float> (x, y, width, height).reduced (8.0f);
        auto radius   = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto toAngle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto arcR     = radius - 3.0f;
        auto lineW    = jmax (2.0f, arcR * 0.075f);
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();

        // slider.findColour() checks the SLIDER's own per-component override
        // first (e.g. the cyan/pink LED ring coding set in refreshLedRingColours())
        // before falling back to this LookAndFeel's shared default — calling
        // bare findColour() here would skip that check entirely and always
        // return the shared default, which is the bug this replaced.
        auto ledColor = slider.findColour (Slider::rotarySliderFillColourId);

        // 1. Ambient glow disc
        {
            ColourGradient aura (
                ledColor.withAlpha (0.07f), cx, cy,
                Colours::transparentBlack,   cx + radius + 6, cy,
                true);
            g.setGradientFill (aura);
            g.fillEllipse (cx - radius - 6, cy - radius - 6,
                           (radius + 6) * 2.0f, (radius + 6) * 2.0f);
        }

        // 2. Track arc background
        {
            Path bgArc;
            bgArc.addCentredArc (cx, cy, arcR, arcR, 0.0f,
                                  rotaryStartAngle, rotaryEndAngle, true);
            g.setColour (Colour (0xFF07060E));
            g.strokePath (bgArc, PathStrokeType (lineW,
                PathStrokeType::curved, PathStrokeType::rounded));
        }

        // 3. Value arc with glow
        if (sliderPos > 0.001f)
        {
            Path valArc;
            valArc.addCentredArc (cx, cy, arcR, arcR, 0.0f,
                                   rotaryStartAngle, toAngle, true);

            g.setColour (ledColor.withAlpha (0.20f));
            g.strokePath (valArc, PathStrokeType (lineW + 4.0f,
                PathStrokeType::curved, PathStrokeType::rounded));

            g.setColour (ledColor.brighter (0.05f));
            g.strokePath (valArc, PathStrokeType (lineW,
                PathStrokeType::curved, PathStrokeType::rounded));

            // Tip dot
            float tipX = cx + std::sin (toAngle) * arcR;
            float tipY = cy - std::cos (toAngle) * arcR;
            float dotR = lineW * 0.75f;
            g.setColour (ledColor.brighter (0.5f));
            g.fillEllipse (tipX - dotR, tipY - dotR, dotR * 2.0f, dotR * 2.0f);
        }

        // 4. Knob body — brushed-metal disc with knurled edge
        auto knobR = radius * 0.62f;

        // Knurled outer edge — short radial ticks reading as a machined metal
        // rim, drawn before the disc so the disc's edge ring sits cleanly on top.
        {
            const int    numTicks = 32;
            const float  tickLen  = knobR * 0.10f;
            for (int t = 0; t < numTicks; ++t)
            {
                const float ang = (float) t / (float) numTicks * MathConstants<float>::twoPi;
                const float sx  = cx + std::sin (ang) * (knobR - tickLen * 0.5f);
                const float sy  = cy - std::cos (ang) * (knobR - tickLen * 0.5f);
                const float ex  = cx + std::sin (ang) * (knobR + tickLen * 0.5f);
                const float ey  = cy - std::cos (ang) * (knobR + tickLen * 0.5f);
                g.setColour (Colours::black.withAlpha (0.35f));
                g.drawLine (sx, sy, ex, ey, 0.8f);
            }
        }

        // Metallic base — multi-stop linear sweep (dark steel → mid → dark),
        // reads as a brushed metal disc rather than a flat matte fill.
        {
            ColourGradient metal (
                Colour (0xFF3A3A42), cx - knobR, cy - knobR,
                Colour (0xFF0A0A0E), cx + knobR, cy + knobR, false);
            metal.addColour (0.35, Colour (0xFF55555F));
            metal.addColour (0.55, Colour (0xFF222228));
            g.setGradientFill (metal);
            g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
        }

        // Sharp primary specular hotspot (tight, bright — reads as polished
        // metal catching a point light, not a soft diffuse plastic sheen).
        {
            ColourGradient spec (
                Colours::white.withAlpha (0.55f), cx - knobR * 0.32f, cy - knobR * 0.38f,
                Colours::transparentBlack,         cx - knobR * 0.05f, cy - knobR * 0.05f,
                true);
            g.setGradientFill (spec);
            g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
        }

        // Secondary dim highlight, opposite side — sells the round 3D form.
        {
            ColourGradient spec2 (
                Colours::white.withAlpha (0.12f), cx + knobR * 0.35f, cy + knobR * 0.30f,
                Colours::transparentBlack,         cx + knobR * 0.05f, cy + knobR * 0.05f,
                true);
            g.setGradientFill (spec2);
            g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
        }

        // Bottom shading (depth/ambient occlusion)
        {
            ColourGradient shade (
                Colours::transparentBlack,        cx, cy + knobR * 0.10f,
                Colours::black.withAlpha (0.45f), cx, cy + knobR,
                false);
            g.setGradientFill (shade);
            g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
        }

        // Bright metal edge catch-light (thin rim-light arc, top-left) +
        // dark contact shadow edge (bottom-right) — the two together are what
        // sell "machined metal disc" rather than a flat painted circle.
        {
            Path rimLight;
            rimLight.addCentredArc (cx, cy, knobR - 0.5f, knobR - 0.5f, 0.0f,
                MathConstants<float>::pi * 1.15f, MathConstants<float>::pi * 1.95f, true);
            g.setColour (Colours::white.withAlpha (0.30f));
            g.strokePath (rimLight, PathStrokeType (1.0f));

            Path rimShadow;
            rimShadow.addCentredArc (cx, cy, knobR - 0.5f, knobR - 0.5f, 0.0f,
                MathConstants<float>::pi * 0.15f, MathConstants<float>::pi * 0.95f, true);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.strokePath (rimShadow, PathStrokeType (1.0f));
        }

        // 5. Pointer line + tip dot
        {
            float pLen = knobR * 0.70f;
            float tipX = cx + std::sin (toAngle) * pLen;
            float tipY = cy - std::cos (toAngle) * pLen;

            g.setColour (Colours::white.withAlpha (0.80f));
            g.drawLine (cx, cy, tipX, tipY, 1.5f);

            g.setColour (Colours::white);
            g.fillEllipse (tipX - 2.0f, tipY - 2.0f, 4.0f, 4.0f);
        }
    }

    // =========================================================================
    //  Buttons — bevel + glow states
    // =========================================================================
    void drawButtonBackground (juce::Graphics& g,
                                juce::Button& button,
                                const juce::Colour& /*backgroundColour*/,
                                bool isMouseOverButton,
                                bool isButtonDown) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
        const auto body   = isButtonDown ? bounds.translated (0.0f, 1.0f) : bounds;

        // Drop shadow
        {
            const float sa = isButtonDown ? 0.25f : 0.50f;
            const float ss = isButtonDown ? 1.0f  : 2.5f;
            g.setColour (juce::Colours::black.withAlpha (sa));
            g.fillRoundedRectangle (body.expanded (isButtonDown ? 0.5f : 1.5f)
                                        .translated (0.0f, ss),
                                    (float) Ht::kBtnR + 2.0f);
        }

        // Base fill — brighter on hover
        {
            const auto base = (isMouseOverButton && !isButtonDown)
                                  ? juce::Colour (0xFF252038)
                                  : Ht::panelFill();
            g.setColour (base);
            g.fillRoundedRectangle (body, (float) Ht::kBtnR);
        }

        // Top highlight gradient (inverts on press)
        {
            const float tA = isButtonDown ? 0.02f : 0.12f;
            const float bA = isButtonDown ? 0.09f : 0.00f;
            juce::ColourGradient hl (
                juce::Colours::white.withAlpha (tA), body.getX(), body.getY(),
                juce::Colours::white.withAlpha (bA), body.getX(), body.getY() + body.getHeight() * 0.5f,
                false);
            g.setGradientFill (hl);
            g.fillRoundedRectangle (body, (float) Ht::kBtnR);
        }

        // Bottom bevel
        {
            juce::ColourGradient bev (
                juce::Colours::transparentBlack,          body.getX(), body.getY() + body.getHeight() * 0.55f,
                juce::Colours::black.withAlpha (0.25f),   body.getX(), body.getBottom(),
                false);
            g.setGradientFill (bev);
            g.fillRoundedRectangle (body, (float) Ht::kBtnR);
        }

        // Border / glow per state
        const bool active = button.getToggleState();
        if (active)
        {
            const juce::Colour glowCol = button.isColourSpecified (kActiveGlowColourId)
                ? button.findColour (kActiveGlowColourId)
                : Ht::pink();

            // Pink → burgundy gradient fill overwrites the base fill
            juce::ColourGradient activeFill (
                glowCol,                         body.getX(),     body.getY(),
                Ht::burgun().brighter (0.4f), body.getRight(), body.getBottom(),
                false);
            g.setGradientFill (activeFill);
            g.fillRoundedRectangle (body, (float) Ht::kBtnR);

            // Outer neon glow
            g.setColour (glowCol.withAlpha (0.40f));
            g.drawRoundedRectangle (body.expanded (2.5f), (float) Ht::kBtnR + 2.0f, 5.0f);
            // Inner border
            g.setColour (glowCol);
            g.drawRoundedRectangle (body, (float) Ht::kBtnR, 1.5f);
        }
        else if (isMouseOverButton)
        {
            g.setColour (Ht::cyan().withAlpha (0.75f));
            g.drawRoundedRectangle (body, (float) Ht::kBtnR, 1.5f);
        }
        else
        {
            g.setColour (Ht::panelBorder());
            g.drawRoundedRectangle (bounds, (float) Ht::kBtnR, 1.0f);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool /*isMouseOverButton*/, bool /*isButtonDown*/) override
    {
        g.setFont (Ht::Fonts::ui (11.0f));
        g.setColour (button.getToggleState()
                         ? juce::Colours::white
                         : Ht::textLo());
        // false = clip without "..." so no label ever shows as "Store..."
        g.drawText (button.getButtonText(), button.getLocalBounds(),
                    juce::Justification::centred, false);
    }

    // =========================================================================
    //  Linear slider — recessed track + disc thumb
    // =========================================================================
    void drawLinearSlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float /*minSliderPos*/, float /*maxSliderPos*/,
                           const juce::Slider::SliderStyle /*style*/,
                           juce::Slider& slider) override
    {
        using namespace juce;
        const float trackH  = 4.0f;
        const float trackCY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float trackX  = static_cast<float> (x);
        const float trackW  = static_cast<float> (width);
        const auto  track   = Rectangle<float> (trackX, trackCY - trackH * 0.5f, trackW, trackH);

        // slider.findColour(), not bare findColour() — see drawRotarySlider's
        // comment above for why this matters (per-component override vs the
        // LookAndFeel's shared default).
        auto fillColor = slider.findColour (Slider::rotarySliderFillColourId);

        // Outer rim
        g.setColour (Colour (0xFF3C3060));
        g.fillRoundedRectangle (track.expanded (1.0f, 1.5f), 4.0f);

        // Recessed channel
        g.setColour (Colour (0xFF06040E));
        g.fillRoundedRectangle (track, 3.0f);

        // Inner shadow
        {
            ColourGradient shadow (
                Colours::black.withAlpha (0.55f), trackX, track.getY(),
                Colours::transparentBlack,         trackX, track.getBottom(), false);
            g.setGradientFill (shadow);
            g.fillRoundedRectangle (track, 3.0f);
        }

        // Fill
        const float fillW = sliderPos - trackX;
        if (fillW > 1.0f)
        {
            auto fillRect = track.withWidth (fillW);

            g.setColour (fillColor.withAlpha (0.18f));
            g.fillRoundedRectangle (fillRect.expanded (0.0f, 2.5f), 4.0f);

            ColourGradient grad (
                fillColor.brighter (0.4f), fillRect.getX(),    trackCY,
                fillColor,                 fillRect.getRight(), trackCY, false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (fillRect, 3.0f);

            g.setColour (Colours::white.withAlpha (0.12f));
            g.fillRoundedRectangle (fillRect.withHeight (trackH * 0.45f), 2.0f);
        }

        // Thumb
        const float thumbR  = slider.isMouseOverOrDragging() ? 9.0f : 8.0f;
        const float thumbCX = sliderPos;
        const float thumbCY = trackCY;

        if (slider.isMouseOverOrDragging())
        {
            g.setColour (fillColor.withAlpha (0.30f));
            g.fillEllipse (thumbCX - thumbR - 4.0f, thumbCY - thumbR - 4.0f,
                           (thumbR + 4.0f) * 2.0f, (thumbR + 4.0f) * 2.0f);
        }

        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillEllipse (thumbCX - thumbR + 1.0f, thumbCY - thumbR + 1.5f,
                       thumbR * 2.0f, thumbR * 2.0f);

        g.setColour (Colour (0xFFE8E5F0));
        g.fillEllipse (thumbCX - thumbR, thumbCY - thumbR, thumbR * 2.0f, thumbR * 2.0f);

        {
            ColourGradient hl (
                Colours::white.withAlpha (0.60f), thumbCX, thumbCY - thumbR,
                Colours::transparentWhite,         thumbCX, thumbCY, false);
            g.setGradientFill (hl);
            g.fillEllipse (thumbCX - thumbR, thumbCY - thumbR, thumbR * 2.0f, thumbR * 2.0f);
        }

        g.setColour (fillColor.brighter (0.1f).withAlpha (0.85f));
        g.drawEllipse (thumbCX - thumbR, thumbCY - thumbR,
                       thumbR * 2.0f, thumbR * 2.0f, 1.5f);
    }

    int getSliderThumbRadius (juce::Slider& /*s*/) override { return 9; }

    // =========================================================================
    //  ComboBox — dark field, neon border
    // =========================================================================
    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool /*isButtonDown*/,
                       int /*buttonX*/, int /*buttonY*/,
                       int /*buttonW*/, int /*buttonH*/,
                       juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
        bool focused = box.hasKeyboardFocus (true);

        // Body
        g.setColour (Ht::bgPrimary());
        g.fillRoundedRectangle (bounds, (float) Ht::kBtnR);

        // Border
        g.setColour (focused ? Ht::cyan().withAlpha (0.65f)
                             : Ht::panelBorder());
        g.drawRoundedRectangle (bounds.reduced (0.5f), (float) Ht::kBtnR, 1.0f);

        // Dropdown arrow
        const float acx = (float) width - 12.0f;
        const float acy = (float) height * 0.5f;
        juce::Path arrow;
        arrow.addTriangle (acx - 4.0f, acy - 2.0f,
                           acx + 4.0f, acy - 2.0f,
                           acx,        acy + 3.5f);
        g.setColour (Ht::cyan().withAlpha (focused ? 0.85f : 0.55f));
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 0, box.getWidth() - 22, box.getHeight());
        label.setFont (getComboBoxFont (box));
        label.setColour (juce::Label::textColourId,
                         Ht::textHi());
    }

    juce::Font getComboBoxFont (juce::ComboBox& /*box*/) override
    {
        return Ht::Fonts::ui (12.0f);
    }

    // =========================================================================
    //  Labels
    // =========================================================================
    juce::Font getLabelFont (juce::Label& label) override
    {
        // Use the compact header font for narrow labels (knob labels on page 2)
        // so text like "OVERSAMPLE", "RELEASE" etc. fit without truncation.
        if (label.getWidth() > 0 && label.getWidth() <= 76)
            return Ht::Fonts::header (9.5f);
        return Ht::Fonts::ui (11.0f);
    }

    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        if (label.isBeingEdited()) return;
        g.setColour (label.findColour (juce::Label::textColourId));
        g.setFont (getLabelFont (label));
        auto area = label.getBorderSize().subtractedFrom (label.getLocalBounds());
        // Allow mild horizontal compression (0.7) before clipping so long words
        // like "OVERSAMPLE" or "PLACEMENT" can squeeze into narrow bounds.
        g.drawFittedText (label.getText(), area,
                          label.getJustificationType(), 1, 0.70f);
    }

    // =========================================================================
    //  Popup menu — minimal dark style
    // =========================================================================
    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
        g.setColour (Ht::bgSecondary());
        g.fillRoundedRectangle (bounds, (float) Ht::kCardR);
        g.setColour (Ht::panelBorder());
        g.drawRoundedRectangle (bounds.reduced (0.5f), (float) Ht::kCardR, 1.0f);
    }

    void drawPopupMenuItem (juce::Graphics& g,
                             const juce::Rectangle<int>& area,
                             bool isSeparator, bool isActive,
                             bool isHighlighted, bool /*isTicked*/,
                             bool /*hasSubMenu*/,
                             const juce::String& text,
                             const juce::String& /*shortcutKeyText*/,
                             const juce::Drawable* /*icon*/,
                             const juce::Colour* /*textColour*/) override
    {
        if (isSeparator)
        {
            g.setColour (Ht::panelBorder());
            g.fillRect (area.withSizeKeepingCentre (area.getWidth() - 20, 1));
            return;
        }

        if (isHighlighted && isActive)
        {
            g.setColour (Ht::pink().withAlpha (0.25f));
            g.fillRoundedRectangle (area.reduced (4, 2).toFloat(), 4.0f);
        }

        g.setColour (isActive ? Ht::textHi()
                              : Ht::textMut());
        g.setFont (Ht::Fonts::ui (12.0f));
        g.drawText (text, area.reduced (10, 0),
                    juce::Justification::centredLeft, true);
    }

    // =========================================================================
    //  Alert window
    // =========================================================================
    void drawAlertBox (juce::Graphics& g, juce::AlertWindow& alert,
                       const juce::Rectangle<int>& textArea,
                       juce::TextLayout& layout) override
    {
        auto bounds = alert.getLocalBounds().toFloat();
        g.setColour (Ht::bgSecondary());
        g.fillRoundedRectangle (bounds, (float) Ht::kCardR);
        g.setColour (Ht::panelBorder());
        g.drawRoundedRectangle (bounds.reduced (0.5f), (float) Ht::kCardR, 1.0f);
        layout.draw (g, textArea.toFloat());
    }
};

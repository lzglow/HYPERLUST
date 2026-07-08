#include "SnapKnob.h"

SnapKnob::SnapKnob (juce::ComboBox& cb, juce::StringArray labels, juce::Colour color)
    : combo (cb), stepLabels (std::move (labels)), ringColor (color)
{
    combo.addListener (this);
    setRepaintsOnMouseActivity (true);
}

SnapKnob::~SnapKnob()
{
    combo.removeListener (this);
}

// =============================================================================
// Helpers
// =============================================================================

int SnapKnob::currentStep() const
{
    int idx = combo.getSelectedItemIndex();
    return juce::jlimit (0, stepLabels.size() - 1, idx);
}

void SnapKnob::setStep (int step)
{
    int clamped = juce::jlimit (0, stepLabels.size() - 1, step);
    combo.setSelectedItemIndex (clamped, juce::sendNotification);
}

// =============================================================================
// paint
// =============================================================================

void SnapKnob::paint (juce::Graphics& g)
{
    const int n    = stepLabels.size();
    const int step = currentStep();

    auto bounds    = getLocalBounds().toFloat();
    auto labelArea = bounds.removeFromTop (kLabelH);
    auto valueArea = bounds.removeFromBottom (kValueH);
    auto knobArea  = bounds;

    auto  center = knobArea.getCentre();
    float maxR   = std::min (knobArea.getWidth(), knobArea.getHeight()) * 0.5f - 2.0f;

    // Angles — use default JUCE rotary range (1.2π…2.8π)
    const float startAngle = juce::MathConstants<float>::pi * 1.2f;
    const float endAngle   = juce::MathConstants<float>::pi * 2.8f;

    float stepAngle = (n > 1)
                          ? startAngle + (static_cast<float> (step) / (n - 1))
                                          * (endAngle - startAngle)
                          : startAngle;

    const float arcSW = std::max (3.0f, maxR * 0.10f);
    const float arcR  = maxR;
    const float bodyR = maxR * 0.72f;

    // ── Track arc ─────────────────────────────────────────────────────────────
    {
        juce::Path bg;
        bg.addCentredArc (center.x, center.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xFF1A1A1A));
        g.strokePath (bg, juce::PathStrokeType (arcSW,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // ── Discrete tick dots on the track ───────────────────────────────────────
    for (int i = 0; i < n; ++i)
    {
        float tickAngle = (n > 1) ? startAngle + (static_cast<float> (i) / (n - 1))
                                                   * (endAngle - startAngle)
                                   : startAngle;
        float tx = center.x + std::sin (tickAngle) * (arcR + 3.5f);
        float ty = center.y - std::cos (tickAngle) * (arcR + 3.5f);
        g.setColour (ringColor.withAlpha (i == step ? 0.9f : 0.30f));
        g.fillEllipse (tx - 2.5f, ty - 2.5f, 5.0f, 5.0f);
    }

    // ── Filled value arc up to current step ───────────────────────────────────
    if (step > 0)
    {
        juce::Path val;
        val.addCentredArc (center.x, center.y, arcR, arcR, 0.0f, startAngle, stepAngle, true);
        g.setColour (ringColor.withAlpha (0.28f));
        g.strokePath (val, juce::PathStrokeType (arcSW + 2.5f,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (ringColor);
        g.strokePath (val, juce::PathStrokeType (arcSW,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // ── Knob body ─────────────────────────────────────────────────────────────
    g.setColour (juce::Colour (0xFF0D0D0D));
    g.fillEllipse (center.x - bodyR, center.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    juce::ColourGradient hl (
        juce::Colours::white.withAlpha (0.07f), center.x, center.y - bodyR,
        juce::Colours::transparentBlack,         center.x, center.y, true);
    g.setGradientFill (hl);
    g.fillEllipse (center.x - bodyR, center.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // ── Position indicator (white line) ───────────────────────────────────────
    {
        float len = bodyR * 0.70f;
        float ix  = center.x + std::sin (stepAngle) * len;
        float iy  = center.y - std::cos (stepAngle) * len;
        g.setColour (juce::Colours::white);
        g.drawLine (center.x, center.y, ix, iy, 2.0f);
    }

    // ── "MODE" label ──────────────────────────────────────────────────────────
    g.setColour (ringColor);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("MODE", labelArea, juce::Justification::centred);

    // ── Current step label ────────────────────────────────────────────────────
    g.setColour (ringColor.brighter (0.3f));
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    if (step < n)
        g.drawText (stepLabels[step], valueArea, juce::Justification::centred);
}

// =============================================================================
// Mouse
// =============================================================================

void SnapKnob::mouseDown (const juce::MouseEvent& e)
{
    dragStartY    = e.position.y;
    dragStartStep = currentStep();
}

void SnapKnob::mouseDrag (const juce::MouseEvent& e)
{
    const int n = stepLabels.size();
    if (n <= 1) return;

    float delta   = dragStartY - e.position.y;
    float perStep = e.mods.isShiftDown() ? 80.0f : 38.0f;
    int   newStep = dragStartStep + static_cast<int> (delta / perStep);
    setStep (juce::jlimit (0, n - 1, newStep));
}

void SnapKnob::mouseDoubleClick (const juce::MouseEvent&)
{
    setStep (0);
}

void SnapKnob::mouseWheelMove (const juce::MouseEvent&,
                                 const juce::MouseWheelDetails& w)
{
    setStep (currentStep() + (w.deltaY > 0.0f ? 1 : -1));
}

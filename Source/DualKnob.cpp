#include "DualKnob.h"

DualKnob::DualKnob (juce::Slider& bass, juce::Slider& treble)
    : bassSl (bass), trebleSl (treble)
{
    bassSl  .addListener (this);
    trebleSl.addListener (this);
    setRepaintsOnMouseActivity (true);
}

DualKnob::~DualKnob()
{
    bassSl  .removeListener (this);
    trebleSl.removeListener (this);
}

// =============================================================================
// Geometry
// =============================================================================

DualKnob::KnobGeom DualKnob::computeGeom() const
{
    auto kArea   = getLocalBounds().toFloat()
                       .withTrimmedTop   (kLabelH)
                       .withTrimmedBottom(kValueH);
    auto center  = kArea.getCentre();
    float maxR   = std::min (kArea.getWidth(), kArea.getHeight()) * 0.5f - 2.0f;

    KnobGeom g;
    g.center     = center;
    g.outerArcR  = maxR;
    g.outerArcSW = std::max (2.5f, maxR * 0.09f);
    g.outerBodyR = maxR * 0.82f;
    g.innerArcR  = maxR * 0.60f;
    g.innerArcSW = std::max (2.0f, maxR * 0.07f);
    g.innerBodyR = maxR * 0.44f;
    g.clickThres = maxR * 0.52f;
    return g;
}

// =============================================================================
// paint
// =============================================================================

void DualKnob::paint (juce::Graphics& g)
{
    auto geo = computeGeom();
    auto center = geo.center;

    // Value-to-angle helpers
    auto slAngle = [](juce::Slider& sl) -> float
    {
        auto rp   = sl.getRotaryParameters();
        float norm = (float)((sl.getValue() - sl.getMinimum())
                             / (sl.getMaximum() - sl.getMinimum()));
        return rp.startAngleRadians + norm * (rp.endAngleRadians - rp.startAngleRadians);
    };

    auto bassRP   = bassSl.getRotaryParameters();
    auto trebleRP = trebleSl.getRotaryParameters();
    float bAngle  = slAngle (bassSl);
    float tAngle  = slAngle (trebleSl);

    // Not `static` — these must re-read the active theme on every paint, or a
    // runtime STYLE switch would silently freeze at whichever palette was
    // active on this component's first paint call.
    const juce::Colour kCyan    = Ht::cyan();               // bass (outer) — tonal
    const juce::Colour kMagenta = Ht::cyan();                // treble (inner) — tonal, same as bass per spec
    const juce::Colour kDark    = Ht::panelFill().darker (0.7f);
    const juce::Colour kArcBg   = Ht::bgPrimary().darker (0.3f);

    // ── Outer LED ring (bass) ─────────────────────────────────────────────────
    {
        juce::Path bg;
        bg.addCentredArc (center.x, center.y, geo.outerArcR, geo.outerArcR, 0.0f,
                           bassRP.startAngleRadians, bassRP.endAngleRadians, true);
        g.setColour (kArcBg);
        g.strokePath (bg, juce::PathStrokeType (geo.outerArcSW,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    drawArcRing (g, center, geo.outerArcR, geo.outerArcSW,
                  bassRP.startAngleRadians, bAngle, kCyan);   // bass = cyan

    // ── Outer knob body (annulus) ─────────────────────────────────────────────
    g.setColour (kDark);
    g.fillEllipse (center.x - geo.outerBodyR, center.y - geo.outerBodyR,
                   geo.outerBodyR * 2.0f, geo.outerBodyR * 2.0f);

    // Subtle 3-D highlight on outer body
    juce::ColourGradient hl (
        juce::Colours::white.withAlpha (0.06f), center.x, center.y - geo.outerBodyR,
        juce::Colours::transparentBlack,         center.x, center.y, true);
    g.setGradientFill (hl);
    g.fillEllipse (center.x - geo.outerBodyR, center.y - geo.outerBodyR,
                   geo.outerBodyR * 2.0f, geo.outerBodyR * 2.0f);

    // ── Inner LED ring (treble) ───────────────────────────────────────────────
    {
        juce::Path bg;
        bg.addCentredArc (center.x, center.y, geo.innerArcR, geo.innerArcR, 0.0f,
                           trebleRP.startAngleRadians, trebleRP.endAngleRadians, true);
        g.setColour (kArcBg);
        g.strokePath (bg, juce::PathStrokeType (geo.innerArcSW,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    drawArcRing (g, center, geo.innerArcR, geo.innerArcSW,
                  trebleRP.startAngleRadians, tAngle, kMagenta); // treble = magenta

    // ── Inner knob body ───────────────────────────────────────────────────────
    g.setColour (kDark);
    g.fillEllipse (center.x - geo.innerBodyR, center.y - geo.innerBodyR,
                   geo.innerBodyR * 2.0f, geo.innerBodyR * 2.0f);

    juce::ColourGradient hl2 (
        juce::Colours::white.withAlpha (0.08f), center.x, center.y - geo.innerBodyR,
        juce::Colours::transparentBlack,         center.x, center.y, true);
    g.setGradientFill (hl2);
    g.fillEllipse (center.x - geo.innerBodyR, center.y - geo.innerBodyR,
                   geo.innerBodyR * 2.0f, geo.innerBodyR * 2.0f);

    // ── Inner position indicator (white line) ─────────────────────────────────
    {
        float len = geo.innerBodyR * 0.68f;
        float ix  = center.x + std::sin (tAngle) * len;
        float iy  = center.y - std::cos (tAngle) * len;
        g.setColour (juce::Colours::white);
        g.drawLine (center.x, center.y, ix, iy, 1.5f);
    }

    // ── Label ─────────────────────────────────────────────────────────────────
    g.setColour (Ht::textLo());
    g.setFont (Ht::Fonts::header (10.0f));
    g.drawText ("TONE", getLocalBounds().toFloat().removeFromTop (kLabelH),
                juce::Justification::centred);

    // ── Value display ─────────────────────────────────────────────────────────
    auto fmt = [](double v) -> juce::String
    {
        return (v >= 0.0 ? "+" : "") + juce::String (static_cast<int> (std::round (v)));
    };
    g.setColour (Ht::textMut());
    g.setFont (Ht::Fonts::value (11.0f));
    g.drawText ("B:" + fmt (bassSl.getValue()) + "  T:" + fmt (trebleSl.getValue()),
                getLocalBounds().toFloat().removeFromBottom (kValueH),
                juce::Justification::centred);
}

// =============================================================================
// drawArcRing — value fill with glow
// =============================================================================

void DualKnob::drawArcRing (juce::Graphics& g, juce::Point<float> center,
                              float arcR, float strokeW,
                              float startAngle, float valueAngle,
                              juce::Colour color) const
{
    if (valueAngle <= startAngle + 0.01f)
        return;

    juce::Path val;
    val.addCentredArc (center.x, center.y, arcR, arcR, 0.0f,
                        startAngle, valueAngle, true);

    g.setColour (color.withAlpha (0.30f));
    g.strokePath (val, juce::PathStrokeType (strokeW + 2.0f,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (color);
    g.strokePath (val, juce::PathStrokeType (strokeW,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// =============================================================================
// Mouse interaction
// =============================================================================

void DualKnob::mouseDown (const juce::MouseEvent& e)
{
    auto geo  = computeGeom();
    float dist = e.position.getDistanceFrom (geo.center);

    if (dist > geo.outerArcR + 5.0f)
    {
        activeRing = ActiveRing::None;
        return;
    }

    activeRing    = (dist < geo.clickThres) ? ActiveRing::Inner : ActiveRing::Outer;
    dragStartVal  = (activeRing == ActiveRing::Inner) ? trebleSl.getValue() : bassSl.getValue();
    dragStartY    = e.position.y;
}

void DualKnob::mouseDrag (const juce::MouseEvent& e)
{
    if (activeRing == ActiveRing::None)
        return;

    juce::Slider& sl = (activeRing == ActiveRing::Inner) ? trebleSl : bassSl;

    float deltaY    = dragStartY - e.position.y;
    float sens      = e.mods.isShiftDown() ? 600.0f : 150.0f;
    float range     = static_cast<float> (sl.getMaximum() - sl.getMinimum());
    double newVal   = dragStartVal + static_cast<double> (deltaY / sens * range);
    sl.setValue (juce::jlimit (sl.getMinimum(), sl.getMaximum(), newVal),
                 juce::sendNotificationSync);
}

void DualKnob::mouseDoubleClick (const juce::MouseEvent& e)
{
    auto geo  = computeGeom();
    float dist = e.position.getDistanceFrom (geo.center);

    if (dist < geo.clickThres)
        trebleSl.setValue (0.0, juce::sendNotificationSync);
    else if (dist <= geo.outerArcR + 5.0f)
        bassSl.setValue (0.0, juce::sendNotificationSync);
}

void DualKnob::mouseWheelMove (const juce::MouseEvent& e,
                                 const juce::MouseWheelDetails& w)
{
    auto geo  = computeGeom();
    float dist = e.position.getDistanceFrom (geo.center);
    juce::Slider& sl = (dist < geo.clickThres) ? trebleSl : bassSl;

    float step = e.mods.isShiftDown() ? 0.1f : 1.0f;
    sl.setValue (sl.getValue() + static_cast<double> (step * w.deltaY),
                 juce::sendNotificationSync);
}

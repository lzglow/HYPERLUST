#pragma once

#include <JuceHeader.h>

// Owns the animation state and rendering for HYPERLUST's reactive neon visual
// language (animated background wash, reactive RGB underglow). Extracted from
// PluginEditor's paint()/timerCallback() so the visual system has the
// dedicated file the spec calls for, separate from layout/parameter code.
//
// PluginEditor still decides *what* the visuals should show (it reads APVTS
// params to compute a target intensity) — VisualEngine only owns *how* that
// gets animated and drawn.
class VisualEngine
{
public:
    VisualEngine() = default;

    // Call once per timer tick (HYPERLUST runs its editor timer at ~30fps).
    // targetIntensity is 0-1, already computed by the caller from Auto/Manual/Off
    // visualization mode + audio level + gain/octave/width, per spec.
    void update (float targetIntensity) noexcept
    {
        const float alpha = (targetIntensity > level) ? 0.20f : 0.04f;
        level += alpha * (targetIntensity - level);

        breathPhase = std::fmod (breathPhase + 0.005f,
                                  juce::MathConstants<float>::twoPi);
    }

    float getIntensity() const noexcept { return level; }

    // Animated diagonal wash behind all controls. Purely decorative, idle-safe
    // (keeps moving gently even with Visuals off/no signal) via two independent
    // slow sine phases so the background never looks static.
    void paintAnimatedBackground (juce::Graphics& g, juce::Rectangle<float> bounds,
                                   juce::Colour bgPrimary) const
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        const float  p1  = static_cast<float> (std::fmod (now * 0.033, juce::MathConstants<double>::twoPi));
        const float  p2  = static_cast<float> (std::fmod (now * 0.019, juce::MathConstants<double>::twoPi));
        const float  s1  = (std::sin (p1) + 1.0f) * 0.5f;
        const float  s2  = (std::sin (p2) + 1.0f) * 0.5f;

        g.setColour (bgPrimary);
        g.fillRect (bounds);

        const juce::Colour tl = juce::Colour (0xFF3A0052).interpolatedWith (juce::Colour (0xFF6A0040), s1);
        const juce::Colour br = juce::Colour (0xFF0A0628).interpolatedWith (juce::Colour (0xFF1A0A40), s2);

        juce::ColourGradient wash (tl.withAlpha (0.22f + s1 * 0.10f), bounds.getX(), bounds.getY(),
                                    br.withAlpha (0.18f + s2 * 0.08f), bounds.getRight(), bounds.getBottom(), false);
        wash.addColour (0.50, juce::Colour (0xFF0D0628).withAlpha (0.12f));
        g.setGradientFill (wash);
        g.fillRect (bounds);
    }

    // Reactive glow along the bottom edge — pink centre bloom flanked by two
    // orange wings, breathing gently at idle and surging with target intensity.
    // Drawn last by the caller so it bleeds through/under the controls above it.
    void paintReactiveUnderglow (juce::Graphics& g, juce::Rectangle<float> bounds,
                                  juce::Colour pink, juce::Colour orange) const
    {
        const float breathe   = (std::sin (breathPhase) + 1.0f) * 0.5f;
        const float idleFloor = 0.04f + breathe * 0.03f;
        const float intensity = juce::jmax (idleFloor, level);

        const float W       = bounds.getWidth();
        const float glowTop = bounds.getBottom() - 80.0f;
        const float glowBot = bounds.getBottom();

        juce::ColourGradient pinkBloom (
            pink.withAlpha (intensity * 0.70f), W * 0.5f, glowBot,
            juce::Colours::transparentBlack,     W * 0.5f, glowTop, false);
        g.setGradientFill (pinkBloom);
        g.fillRect (bounds.getX(), glowTop, W, glowBot - glowTop);

        juce::ColourGradient leftWing (
            orange.withAlpha (intensity * 0.50f), bounds.getX(), glowBot,
            juce::Colours::transparentBlack,       W * 0.50f,    glowTop, false);
        g.setGradientFill (leftWing);
        g.fillRect (bounds.getX(), glowTop, W * 0.55f, glowBot - glowTop);

        juce::ColourGradient rightWing (
            orange.withAlpha (intensity * 0.50f), bounds.getRight(), glowBot,
            juce::Colours::transparentBlack,       W * 0.50f,        glowTop, false);
        g.setGradientFill (rightWing);
        g.fillRect (bounds.getX() + W * 0.45f, glowTop, W * 0.55f, glowBot - glowTop);

        g.setColour (pink.withAlpha (intensity * 0.55f));
        g.drawHorizontalLine (static_cast<int> (glowTop), bounds.getX(), bounds.getRight());
    }

private:
    float level       = 0.0f;
    float breathPhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VisualEngine)
};

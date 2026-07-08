#pragma once
#include <JuceHeader.h>
#include "HyperlustTheme.h"

/**
 * DualKnob — concentric dual-parameter rotary control.
 *
 * Outer ring (larger radius) controls the "bass" slider.
 * Inner ring (smaller radius) controls the "treble" slider.
 * Both sliders remain in the parent as invisible APVTS targets;
 * DualKnob listens for value changes and forwards mouse interaction.
 */
class DualKnob : public juce::Component,
                 private juce::Slider::Listener
{
public:
    DualKnob (juce::Slider& bass, juce::Slider& treble);
    ~DualKnob() override;

    void paint             (juce::Graphics& g) override;
    void mouseDown         (const juce::MouseEvent& e) override;
    void mouseDrag         (const juce::MouseEvent& e) override;
    void mouseDoubleClick  (const juce::MouseEvent& e) override;
    void mouseWheelMove    (const juce::MouseEvent& e,
                            const juce::MouseWheelDetails& w) override;

private:
    void sliderValueChanged (juce::Slider*) override { repaint(); }

    struct KnobGeom
    {
        juce::Point<float> center;
        float outerArcR, outerArcSW;
        float outerBodyR;
        float innerArcR, innerArcSW;
        float innerBodyR;
        float clickThres;   // distance boundary: <threshold → inner (treble)
    };
    KnobGeom computeGeom() const;

    void drawArcRing (juce::Graphics& g, juce::Point<float> center,
                       float arcR, float strokeW,
                       float startAngle, float valueAngle,
                       juce::Colour color) const;

    juce::Slider& bassSl;
    juce::Slider& trebleSl;

    enum class ActiveRing { None, Inner, Outer };
    ActiveRing activeRing   = ActiveRing::None;
    double     dragStartVal = 0.0;
    float      dragStartY   = 0.0f;

    static constexpr float kLabelH = 18.0f;
    static constexpr float kValueH = 16.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualKnob)
};

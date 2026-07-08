#pragma once
#include <JuceHeader.h>

/**
 * SnapKnob — visual rotary control that wraps a hidden ComboBox for APVTS.
 *
 * Draws a discrete LED ring and position indicator that snaps to N positions.
 * The hidden ComboBox holds the APVTS attachment; SnapKnob listens to it and
 * forwards user interaction back to it.
 */
class SnapKnob : public juce::Component,
                 private juce::ComboBox::Listener
{
public:
    SnapKnob (juce::ComboBox& combo, juce::StringArray stepLabels,
              juce::Colour ringColor = juce::Colour (0xFF0080FF));
    ~SnapKnob() override;

    void paint            (juce::Graphics& g) override;
    void mouseDown        (const juce::MouseEvent& e) override;
    void mouseDrag        (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void mouseWheelMove   (const juce::MouseEvent& e,
                           const juce::MouseWheelDetails& w) override;

private:
    void comboBoxChanged (juce::ComboBox*) override { repaint(); }

    int  currentStep() const;
    void setStep (int step);

    juce::ComboBox&  combo;
    juce::StringArray stepLabels;
    juce::Colour      ringColor;

    float dragStartY    = 0.0f;
    int   dragStartStep = 0;

    static constexpr float kLabelH = 18.0f;
    static constexpr float kValueH = 18.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SnapKnob)
};

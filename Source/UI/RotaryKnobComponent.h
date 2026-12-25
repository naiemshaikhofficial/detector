#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace detector
{

/**
 * Luxury Metallic Rotary Knob with label and clean numeric readout.
 */
class RotaryKnobComponent : public juce::Component
{
public:
    RotaryKnobComponent(const juce::String& labelText, const juce::String& suffix = "")
        : suffixText(suffix)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, 0.0);
        slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                   juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible(slider);

        titleLabel.setText(labelText, juce::dontSendNotification);
        titleLabel.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        titleLabel.setJustificationType(juce::Justification::centred);
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9a9ea9));
        addAndMakeVisible(titleLabel);

        valueLabel.setText("0.0 dB", juce::dontSendNotification);
        valueLabel.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        valueLabel.setJustificationType(juce::Justification::centred);
        valueLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff4f5f8));
        addAndMakeVisible(valueLabel);

        slider.onValueChange = [this]() { updateValueText(); };
    }

    void attachToParameter(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
    {
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
        updateValueText();
    }

    void resized() override
    {
        auto b = getLocalBounds();
        auto bottom = b.removeFromBottom(36);
        titleLabel.setBounds(bottom.removeFromTop(16));
        valueLabel.setBounds(bottom);
        slider.setBounds(b);
    }

private:
    void updateValueText()
    {
        const double val = slider.getValue();
        juce::String text = juce::String(val, 1);
        if (suffixText.isNotEmpty())
            text += " " + suffixText;
        valueLabel.setText(text, juce::dontSendNotification);
    }

    juce::Slider slider;
    juce::Label titleLabel;
    juce::Label valueLabel;
    juce::String suffixText;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

} // namespace detector

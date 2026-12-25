#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/DetectorTelemetry.h"
#include "../Parameters/DetectorParameters.h"
#include "SegmentedPillComponent.h"

namespace detector
{

/**
 * Right Panel: DETECTION MODE
 * - Auto / Manual segmented switch
 * - Scale Preference dropdown
 * - Major / Minor quick filter
 * - Confidence illuminated progress bar + percentage
 * - Detection Sensitivity slider
 */
class DetectionModePanel : public juce::Component
{
public:
    DetectionModePanel(juce::AudioProcessorValueTreeState& apvts, DetectorTelemetry& telemetryRef)
        : telemetry(telemetryRef),
          modeSelector(juce::StringArray { "Auto", "Manual" }, apvts, ParameterIDs::detectionMode, { 0, 1 }),
          majorMinorSelector(juce::StringArray { "Both", "Major", "Minor" }, apvts, ParameterIDs::majorMinorFilter, { 0, 1, 2 })
    {
        addAndMakeVisible(modeSelector);
        addAndMakeVisible(majorMinorSelector);

        scalePrefBox.addItemList(DetectorParameters::getScalePreferenceNames(), 1);
        scalePrefAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::scalePreference, scalePrefBox);
        addAndMakeVisible(scalePrefBox);

        sensitivitySlider.setSliderStyle(juce::Slider::LinearHorizontal);
        sensitivitySlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        sensitivityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, ParameterIDs::sensitivity, sensitivitySlider);
        sensitivitySlider.onValueChange = [this]() { repaint(); };
        addAndMakeVisible(sensitivitySlider);
    }

    void updateTelemetry()
    {
        modeSelector.updateFromParameter();
        majorMinorSelector.updateFromParameter();

        const float conf = telemetry.confidencePercent.load(std::memory_order_relaxed);
        const bool lowTonal = telemetry.isLowTonalContent.load(std::memory_order_relaxed);
        const int root = telemetry.detectedRootNote.load(std::memory_order_relaxed);

        if (std::abs(conf - smoothedConfidence) > 0.2f || lowTonal != isLowTonal || root != hasRoot)
        {
            smoothedConfidence += 0.25f * (conf - smoothedConfidence);
            isLowTonal = lowTonal;
            hasRoot = root;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Glossy dark panel
        juce::ColourGradient panelGrad(juce::Colour(0xff13141a), bounds.getX(), bounds.getY(),
                                       juce::Colour(0xff0b0c10), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(panelGrad);
        g.fillRoundedRectangle(bounds, 12.0f);

        g.setColour(juce::Colour(0xff23252e));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 12.0f, 1.1f);

        g.setColour(juce::Colour(0x16ffffff));
        g.drawHorizontalLine(1, bounds.getX() + 14.0f, bounds.getRight() - 14.0f);

        const float x = bounds.getX() + 18.0f;
        const float w = bounds.getWidth() - 36.0f;

        // Header: target icon + "Detection Mode"
        drawTargetIcon(g, x + 8.0f, bounds.getY() + 26.0f);
        g.setColour(juce::Colour(0xfff0f2f6));
        g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
        g.drawText("Detection Mode", static_cast<int>(x + 24.0f), static_cast<int>(bounds.getY() + 15.0f),
                   160, 22, juce::Justification::centredLeft, false);

        // Scale Preference Label
        g.setColour(juce::Colour(0xffb4b8c4));
        g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
        g.drawText("Scale Preference", static_cast<int>(x), static_cast<int>(bounds.getY() + 94.0f),
                   static_cast<int>(w), 18, juce::Justification::centredLeft, false);

        // Major / Minor Label
        g.drawText("Major / Minor", static_cast<int>(x), static_cast<int>(bounds.getY() + 154.0f),
                   static_cast<int>(w), 18, juce::Justification::centredLeft, false);

        // Confidence Bar
        const float confY = bounds.getY() + 216.0f;
        g.setColour(juce::Colour(0xffb4b8c4));
        g.drawText("Confidence", static_cast<int>(x), static_cast<int>(confY),
                   110, 18, juce::Justification::centredLeft, false);

        const juce::String confStr = (hasRoot < 0 && !isLowTonal)
                                       ? "--"
                                       : (juce::String(static_cast<int>(std::round(smoothedConfidence))) + "%");
        g.setColour(isLowTonal ? juce::Colour(0xff9a9ea9) : juce::Colour(0xffffffff));
        g.drawText(confStr, static_cast<int>(x), static_cast<int>(confY),
                   static_cast<int>(w), 18, juce::Justification::centredRight, false);

        const auto barRect = juce::Rectangle<float>(x, confY + 23.0f, w, 9.0f);
        g.setColour(juce::Colour(0xff090a0d));
        g.fillRoundedRectangle(barRect, 4.5f);
        g.setColour(juce::Colour(0xff23252e));
        g.drawRoundedRectangle(barRect, 4.5f, 1.0f);

        const float frac = (hasRoot < 0 && !isLowTonal) ? 0.0f : juce::jlimit(0.0f, 1.0f, smoothedConfidence / 100.0f);
        if (frac > 0.01f)
        {
            auto fill = barRect.withWidth(barRect.getWidth() * frac);
            g.setColour(isLowTonal ? juce::Colour(0xff686c78) : juce::Colour(0xfff4f5f8));
            g.fillRoundedRectangle(fill, 4.5f);
        }

        // Sensitivity Label + Value
        const float sensY = bounds.getY() + 258.0f;
        g.setColour(juce::Colour(0xffb4b8c4));
        g.drawText("Sensitivity", static_cast<int>(x), static_cast<int>(sensY),
                   110, 18, juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xfff0f2f6));
        g.drawText(juce::String(static_cast<int>(std::round(sensitivitySlider.getValue()))) + "%",
                   static_cast<int>(x), static_cast<int>(sensY),
                   static_cast<int>(w), 18, juce::Justification::centredRight, false);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        const int x = b.getX() + 18;
        const int w = b.getWidth() - 36;

        modeSelector.setBounds(x, b.getY() + 48, w, 34);
        scalePrefBox.setBounds(x, b.getY() + 116, w, 30);
        majorMinorSelector.setBounds(x, b.getY() + 176, w, 30);
        sensitivitySlider.setBounds(x - 4, b.getY() + 278, w + 8, 22);
    }

private:
    static void drawTargetIcon(juce::Graphics& g, float cx, float cy)
    {
        g.setColour(juce::Colour(0xffd0d4de));
        g.drawEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 1.4f);
        g.fillEllipse(cx - 2.0f, cy - 2.0f, 4.0f, 4.0f);
    }

    DetectorTelemetry& telemetry;
    SegmentedPillComponent modeSelector;
    juce::ComboBox scalePrefBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scalePrefAttachment;
    SegmentedPillComponent majorMinorSelector;
    juce::Slider sensitivitySlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sensitivityAttachment;

    float smoothedConfidence { 0.0f };
    bool isLowTonal { false };
    int hasRoot { -1 };
};

} // namespace detector

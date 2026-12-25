#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/DetectorTelemetry.h"
#include "../Parameters/DetectorParameters.h"
#include "RotaryKnobComponent.h"

namespace detector
{

/**
 * Left Panel: INPUT
 * - Header with waveform icon + "Input"
 * - Metallic Input Gain knob (-24..+24 dB)
 * - 16-segment dual vertical LED meter with Peak Hold
 * - Stereo/Mono badge + Audio Activity indicator + Peak dB readout
 */
class InputPanelComponent : public juce::Component
{
public:
    InputPanelComponent(juce::AudioProcessorValueTreeState& apvts, DetectorTelemetry& telemetryRef)
        : telemetry(telemetryRef),
          gainKnob("Gain", "dB")
    {
        gainKnob.attachToParameter(apvts, ParameterIDs::inputGain);
        addAndMakeVisible(gainKnob);
    }

    void updateTelemetry()
    {
        const float targetL    = telemetry.inputRmsDbL.load(std::memory_order_relaxed);
        const float targetR    = telemetry.inputRmsDbR.load(std::memory_order_relaxed);
        const float targetPeak = telemetry.inputPeakHoldDb.load(std::memory_order_relaxed);
        const bool stereo      = telemetry.isStereo.load(std::memory_order_relaxed);
        const bool active      = telemetry.isAudioActive.load(std::memory_order_relaxed);

        const float prevL = smoothedL;
        const float prevR = smoothedR;

        smoothedL = (targetL > smoothedL) ? (smoothedL * 0.4f + targetL * 0.6f) : (smoothedL * 0.82f + targetL * 0.18f);
        smoothedR = (targetR > smoothedR) ? (smoothedR * 0.4f + targetR * 0.6f) : (smoothedR * 0.82f + targetR * 0.18f);
        peakHoldDb = targetPeak;
        isStereoSignal = stereo;
        isActiveSignal = active;

        if (std::abs(prevL - smoothedL) > 0.05f || std::abs(prevR - smoothedR) > 0.05f || active)
            repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Glossy dark panel with metallic bevel
        juce::ColourGradient panelGrad(juce::Colour(0xff13141a), bounds.getX(), bounds.getY(),
                                       juce::Colour(0xff0b0c10), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(panelGrad);
        g.fillRoundedRectangle(bounds, 12.0f);

        g.setColour(juce::Colour(0xff23252e));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 12.0f, 1.1f);

        g.setColour(juce::Colour(0x16ffffff));
        g.drawHorizontalLine(1, bounds.getX() + 14.0f, bounds.getRight() - 14.0f);

        // Header: waveform icon + "Input"
        const float headerY = bounds.getY() + 18.0f;
        drawWaveformIcon(g, bounds.getX() + 22.0f, headerY + 8.0f);

        g.setColour(juce::Colour(0xfff0f2f6));
        g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
        g.drawText("Input", static_cast<int>(bounds.getX() + 42.0f), static_cast<int>(headerY - 2.0f),
                   100, 22, juce::Justification::centredLeft, false);

        // Segmented Vertical Level Meter (right side of panel)
        const auto meterArea = juce::Rectangle<float>(bounds.getRight() - 48.0f, bounds.getY() + 52.0f,
                                                      28.0f, bounds.getHeight() - 102.0f);
        drawSegmentedMeter(g, meterArea);

        // Bottom Status Row: Stereo/Mono badge + Peak dB + Activity LED
        const auto statusArea = juce::Rectangle<float>(bounds.getX() + 14.0f, bounds.getBottom() - 36.0f,
                                                       bounds.getWidth() - 28.0f, 22.0f);

        // Stereo/Mono Pill
        const auto chBadge = statusArea.withWidth(62.0f);
        g.setColour(juce::Colour(0xff161820));
        g.fillRoundedRectangle(chBadge, 5.0f);
        g.setColour(juce::Colour(0xff282b36));
        g.drawRoundedRectangle(chBadge, 5.0f, 1.0f);
        g.setColour(juce::Colour(0xffc8cbd4));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText(isStereoSignal ? "STEREO" : "MONO", chBadge, juce::Justification::centred, false);

        // Activity LED + Peak Readout
        const float ledX = chBadge.getRight() + 10.0f;
        const float ledY = statusArea.getCentreY();
        if (isActiveSignal)
        {
            g.setColour(juce::Colour(0x45ffffff));
            g.fillEllipse(ledX - 5.5f, ledY - 5.5f, 11.0f, 11.0f);
            g.setColour(juce::Colour(0xffffffff));
        }
        else
        {
            g.setColour(juce::Colour(0xff353844));
        }
        g.fillEllipse(ledX - 3.5f, ledY - 3.5f, 7.0f, 7.0f);

        g.setColour(juce::Colour(0xff8e929e));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        const juce::String pkText = (peakHoldDb <= -59.5f) ? "-inf dB" : (juce::String(peakHoldDb, 1) + " dB");
        g.drawText("PK " + pkText,
                   juce::Rectangle<float>(ledX + 9.0f, statusArea.getY(), statusArea.getRight() - ledX - 9.0f, statusArea.getHeight()),
                   juce::Justification::centredRight, false);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        b.removeFromTop(52);
        b.removeFromBottom(42);
        b.removeFromRight(54);
        b.reduce(10, 6);
        gainKnob.setBounds(b);
    }

private:
    static void drawWaveformIcon(juce::Graphics& g, float cx, float cy)
    {
        g.setColour(juce::Colour(0xffd0d4de));
        const float heights[5] = { 4.0f, 9.0f, 13.0f, 7.0f, 5.0f };
        for (int i = 0; i < 5; ++i)
        {
            const float x = cx - 8.0f + static_cast<float>(i) * 4.0f;
            const float h = heights[i];
            g.fillRoundedRectangle(x, cy - h * 0.5f, 2.0f, h, 1.0f);
        }
    }

    void drawSegmentedMeter(juce::Graphics& g, const juce::Rectangle<float>& area)
    {
        g.setColour(juce::Colour(0xff08090c));
        g.fillRoundedRectangle(area, 5.0f);
        g.setColour(juce::Colour(0xff1e2028));
        g.drawRoundedRectangle(area, 5.0f, 1.0f);

        constexpr int kSegments = 16;
        const auto inner = area.reduced(4.0f, 5.0f);
        const float segGap = 2.5f;
        const float segH = (inner.getHeight() - segGap * static_cast<float>(kSegments - 1)) / static_cast<float>(kSegments);
        const float colW = (inner.getWidth() - 3.0f) * 0.5f;

        const float normL = juce::jlimit(0.0f, 1.0f, (smoothedL + 60.0f) / 60.0f);
        const float normR = juce::jlimit(0.0f, 1.0f, (smoothedR + 60.0f) / 60.0f);
        const float normPk = juce::jlimit(0.0f, 1.0f, (peakHoldDb + 60.0f) / 60.0f);

        const int activeL = static_cast<int>(std::round(normL * kSegments));
        const int activeR = static_cast<int>(std::round(normR * kSegments));
        const int pkSeg   = static_cast<int>(std::round(normPk * kSegments)) - 1;

        for (int i = 0; i < kSegments; ++i)
        {
            const int segFromBottom = kSegments - 1 - i;
            const float y = inner.getY() + static_cast<float>(i) * (segH + segGap);

            const bool onL = (segFromBottom < activeL) || (segFromBottom == pkSeg && pkSeg >= 0);
            const bool onR = (segFromBottom < activeR) || (segFromBottom == pkSeg && pkSeg >= 0);

            const float brightness = 0.65f + 0.35f * (static_cast<float>(segFromBottom) / static_cast<float>(kSegments - 1));
            const juce::Colour litCol = juce::Colour(0xffeef0f5).withAlpha(brightness);
            const juce::Colour dimCol = juce::Colour(0xff1a1c24);

            g.setColour(onL ? litCol : dimCol);
            g.fillRoundedRectangle(inner.getX(), y, colW, segH, 1.2f);

            g.setColour(onR ? litCol : dimCol);
            g.fillRoundedRectangle(inner.getX() + colW + 3.0f, y, colW, segH, 1.2f);
        }
    }

    DetectorTelemetry& telemetry;
    RotaryKnobComponent gainKnob;

    float smoothedL { -60.0f };
    float smoothedR { -60.0f };
    float peakHoldDb { -60.0f };
    bool isStereoSignal { true };
    bool isActiveSignal { false };
};

} // namespace detector

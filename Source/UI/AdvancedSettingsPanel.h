#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters/DetectorParameters.h"
#include <functional>

namespace detector
{

/**
 * Bottom-Right Compact Advanced Panel + Full Advanced Drawer Overlay.
 * Compact strip matches reference:
 * - Sliders icon + "Advanced" toggle switch
 * - Window Size dropdown
 * - Smoothing dropdown
 * When toggled ON (or gear icon clicked), opens the full Advanced Settings overlay
 * with FFT Resolution, Analysis Duration, and Stereo Analysis settings.
 */
class AdvancedCompactPanel : public juce::Component
{
public:
    explicit AdvancedCompactPanel(juce::AudioProcessorValueTreeState& apvts)
    {
        advancedToggle.setButtonText("");
        advancedAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, ParameterIDs::advancedExpanded, advancedToggle);
        advancedToggle.onClick = [this]()
        {
            if (onAdvancedToggled)
                onAdvancedToggled(advancedToggle.getToggleState());
        };
        addAndMakeVisible(advancedToggle);

        windowSizeBox.addItemList(DetectorParameters::getWindowSizeNames(), 1);
        windowAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::windowSize, windowSizeBox);
        addAndMakeVisible(windowSizeBox);

        smoothingBox.addItemList(DetectorParameters::getSmoothingNames(), 1);
        smoothingAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::smoothing, smoothingBox);
        addAndMakeVisible(smoothingBox);
    }

    std::function<void(bool)> onAdvancedToggled;

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const float x = bounds.getX() + 10.0f;

        drawSlidersIcon(g, x + 8.0f, bounds.getY() + 18.0f);
        g.setColour(juce::Colour(0xfff0f2f6));
        g.setFont(juce::Font(juce::FontOptions(13.5f).withStyle("Bold")));
        g.drawText("Advanced", static_cast<int>(x + 22.0f), static_cast<int>(bounds.getY() + 8.0f),
                   100, 20, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xff9a9ea9));
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("Window Size", static_cast<int>(x), static_cast<int>(bounds.getY() + 44.0f),
                   96, 24, juce::Justification::centredLeft, false);
        g.drawText("Smoothing", static_cast<int>(x), static_cast<int>(bounds.getY() + 78.0f),
                   96, 24, juce::Justification::centredLeft, false);
    }

    void resized() override
    {
        const auto b = getLocalBounds();
        advancedToggle.setBounds(b.getRight() - 50, b.getY() + 7, 42, 22);
        windowSizeBox.setBounds(b.getRight() - 104, b.getY() + 43, 96, 26);
        smoothingBox.setBounds(b.getRight() - 104, b.getY() + 77, 96, 26);
    }

private:
    static void drawSlidersIcon(juce::Graphics& g, float cx, float cy)
    {
        g.setColour(juce::Colour(0xffd0d4de));
        g.drawLine(cx - 7.0f, cy - 4.0f, cx + 7.0f, cy - 4.0f, 1.4f);
        g.drawLine(cx - 7.0f, cy + 4.0f, cx + 7.0f, cy + 4.0f, 1.4f);
        g.fillEllipse(cx - 4.0f, cy - 6.2f, 4.4f, 4.4f);
        g.fillEllipse(cx + 0.5f, cy + 1.8f, 4.4f, 4.4f);
    }

    juce::ToggleButton advancedToggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> advancedAttach;

    juce::ComboBox windowSizeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> windowAttach;

    juce::ComboBox smoothingBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> smoothingAttach;
};

/**
 * Full Advanced Settings Drawer/Overlay (FFT Resolution, Analysis Duration, Stereo Analysis,
 * Window Size, Smoothing, Sensitivity) for clean organization without cluttering the main face.
 */
class AdvancedDrawerOverlay : public juce::Component
{
public:
    explicit AdvancedDrawerOverlay(juce::AudioProcessorValueTreeState& apvts)
    {
        closeBtn.setButtonText("Done");
        closeBtn.onClick = [this, &apvts]()
        {
            if (auto* p = apvts.getParameter(ParameterIDs::advancedExpanded))
                p->setValueNotifyingHost(0.0f);
            setVisible(false);
        };
        addAndMakeVisible(closeBtn);

        fftResBox.addItemList(DetectorParameters::getFftResolutionNames(), 1);
        fftAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::fftResolution, fftResBox);
        addAndMakeVisible(fftResBox);

        durationBox.addItemList(DetectorParameters::getAnalysisDurationNames(), 1);
        durAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::analysisDuration, durationBox);
        addAndMakeVisible(durationBox);

        stereoBox.addItemList(DetectorParameters::getStereoModeNames(), 1);
        stereoAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::stereoMode, stereoBox);
        addAndMakeVisible(stereoBox);

        windowBox.addItemList(DetectorParameters::getWindowSizeNames(), 1);
        winAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::windowSize, windowBox);
        addAndMakeVisible(windowBox);

        smoothBox.addItemList(DetectorParameters::getSmoothingNames(), 1);
        smoothAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::smoothing, smoothBox);
        addAndMakeVisible(smoothBox);

        chordDurBox.addItemList(DetectorParameters::getChordDurationNames(), 1);
        chordDurAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::chordDuration, chordDurBox);
        addAndMakeVisible(chordDurBox);

        voiceProfBox.addItemList(DetectorParameters::getVoiceProfileNames(), 1);
        voiceProfAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::voiceProfile, voiceProfBox);
        addAndMakeVisible(voiceProfBox);

        bindModeBox.addItemList(DetectorParameters::getBindModeNames(), 1);
        bindModeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParameterIDs::bindMode, bindModeBox);
        addAndMakeVisible(bindModeBox);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        g.setColour(juce::Colour(0xd8050505));
        g.fillRoundedRectangle(bounds, 12.0f);

        const auto card = bounds.reduced(8.0f);
        juce::ColourGradient grad(juce::Colour(0xff1a1a1a), card.getX(), card.getY(),
                                  juce::Colour(0xff0c0c0c), card.getX(), card.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(card, 12.0f);

        g.setColour(juce::Colour(0xff303030));
        g.drawRoundedRectangle(card, 12.0f, 1.2f);

        g.setColour(juce::Colour(0xffffffff));
        g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
        g.drawText("Advanced Analysis Settings",
                   static_cast<int>(card.getX() + 18.0f),
                   static_cast<int>(card.getY() + 14.0f),
                   240, 24, juce::Justification::centredLeft, false);

        const char* labels[8] = {
            "FFT Resolution",
            "Manual Analysis Duration",
            "Stereo Analysis Routing",
            "Analysis Window Size",
            "Temporal Smoothing",
            "Export Chord Duration",
            "Voice Grouping Profile",
            "Bind Mode"
        };

        g.setColour(juce::Colour(0xffb8b8b8));
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        for (int i = 0; i < 8; ++i)
        {
            const int y = static_cast<int>(card.getY()) + 50 + i * 34;
            g.drawText(labels[i], static_cast<int>(card.getX() + 18.0f), y, 180, 26,
                       juce::Justification::centredLeft, false);
        }
    }

    void resized() override
    {
        const auto card = getLocalBounds().reduced(8);
        closeBtn.setBounds(card.getRight() - 78, card.getY() + 14, 62, 24);

        const int boxX = card.getRight() - 166;
        const int boxW = 148;
        fftResBox.setBounds(boxX, card.getY() + 50, boxW, 26);
        durationBox.setBounds(boxX, card.getY() + 84, boxW, 26);
        stereoBox.setBounds(boxX, card.getY() + 118, boxW, 26);
        windowBox.setBounds(boxX, card.getY() + 152, boxW, 26);
        smoothBox.setBounds(boxX, card.getY() + 186, boxW, 26);
        chordDurBox.setBounds(boxX, card.getY() + 220, boxW, 26);
        voiceProfBox.setBounds(boxX, card.getY() + 254, boxW, 26);
        bindModeBox.setBounds(boxX, card.getY() + 288, boxW, 26);
    }

private:
    juce::TextButton closeBtn;
    juce::ComboBox fftResBox, durationBox, stereoBox, windowBox, smoothBox, chordDurBox, voiceProfBox, bindModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fftAttach, durAttach, stereoAttach, winAttach, smoothAttach, chordDurAttach, voiceProfAttach, bindModeAttach;
};

} // namespace detector

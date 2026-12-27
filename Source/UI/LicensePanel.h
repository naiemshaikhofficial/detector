#pragma once

#include "../Licensing/LicenseClient.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace detector::ui
{

class MinimalistButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        juce::Colour bg = backgroundColour;

        if (shouldDrawButtonAsDown)
            bg = bg.darker(0.20f);
        else if (shouldDrawButtonAsHighlighted)
            bg = bg.brighter(0.12f);

        // Subtle tactile gradient
        juce::ColourGradient grad(bg.brighter(0.06f), bounds.getX(), bounds.getY(),
                                  bg.darker(0.06f), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, 5.0f);

        // Hardware border
        juce::Colour borderCol = shouldDrawButtonAsHighlighted ? juce::Colour(0x60ffffff) : juce::Colour(0x28ffffff);
        g.setColour(borderCol);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override
    {
        const auto text = button.getButtonText();
        if (text == juce::CharPointer_UTF8("\xc3\x97") || text == "x" || text == "X")
        {
            auto b = button.getLocalBounds().toFloat();
            const float cx = std::round(b.getCentreX());
            const float cy = std::round(b.getCentreY());
            const float s = 3.5f;

            auto col = button.findColour(juce::TextButton::textColourOffId);
            if (shouldDrawButtonAsHighlighted)
                col = col.brighter(0.35f);
            if (shouldDrawButtonAsDown)
                col = col.darker(0.20f);

            g.setColour(col);
            juce::Path p;
            p.addLineSegment(juce::Line<float>(cx - s, cy - s, cx + s, cy + s), 1.5f);
            p.addLineSegment(juce::Line<float>(cx - s, cy + s, cx + s, cy - s), 1.5f);
            g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            return;
        }

        g.setFont(juce::FontOptions("Segoe UI", 11.5f, juce::Font::bold));
        g.setColour(button.findColour(juce::TextButton::textColourOffId));
        g.drawText(text, button.getLocalBounds(),
                   juce::Justification::centred, false);
    }
};

class LicensePanel : public juce::Component, private juce::Timer
{
public:
    enum class Tab { SerialKey, OfflineFile, OnlineAccount };

    explicit LicensePanel(std::function<void()> onCloseCallback);
    ~LicensePanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void refreshState();
    juce::Rectangle<int> getCardBounds() const;

private:
    void timerCallback() override;
    void setTab(Tab tab);

    std::function<void()> onClose;
    detector::licensing::LicenseState state;
    juce::Image logoImage;
    MinimalistButtonLookAndFeel buttonLnF;
    std::unique_ptr<juce::FileChooser> licenseChooser;

    Tab currentTab { Tab::SerialKey };
    juce::String statusMessage;
    bool isError { false };
    bool isWorking { false };
    int timerTicks { 0 };

    // Pairing session state
    juce::String activePairingCode;
    juce::String activeClaimUrl;
    int pairingCountdown { 300 };

    // Window controls
    juce::TextButton closeButton;
    juce::TextButton continueButton { "Done" };
    juce::TextButton claimFreeButton { "Buy ($4.99)" };
    juce::TextButton deactivateButton { "Deactivate" };
    juce::TextButton supportButton { "Support" };

    // Tab buttons
    juce::TextButton tabSerialButton { "SERIAL KEY" };
    juce::TextButton tabOfflineButton { "OFFLINE FILE" };
    juce::TextButton tabOnlineButton { "ONLINE ACCOUNT" };

    // Method 1: Serial Key Controls
    juce::TextEditor serialEditor;
    juce::TextButton pasteSerialButton { "Paste" };
    juce::TextButton activateSerialButton { "Activate" };

    // Method 2: Offline File Controls
    juce::TextButton copyDeviceIdButton { "Copy Machine ID" };
    juce::TextButton importFileButton { "Import .ptlic File" };

    // Method 3: Online Account Controls
    juce::TextButton startPairingButton { "Start Pairing" };
    juce::TextButton openBrowserButton { "Open Claim Page" };
    juce::TextButton cancelPairingButton { "Cancel" };

    void handleActivateSerial();
    void handleImportOffline();
    void handleStartPairing();
    void handleDeactivate();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LicensePanel)
};

} // namespace detector::ui

#include "LicensePanel.h"
#include "BinaryData.h"

namespace detector::ui
{

namespace
{
    juce::Font getPanelFont(float size, int style = juce::Font::plain)
    {
        return juce::Font(juce::FontOptions("Segoe UI", size, style));
    }
}

LicensePanel::LicensePanel(std::function<void()> onCloseCallback)
    : onClose(std::move(onCloseCallback))
{
    setOpaque(false);

    logoImage = juce::ImageCache::getFromMemory(BinaryData::producertoy_logo_png,
                                                BinaryData::producertoy_logo_pngSize);

    // Close button (top right)
    addAndMakeVisible(closeButton);
    closeButton.setLookAndFeel(&buttonLnF);
    closeButton.setButtonText(juce::CharPointer_UTF8("\xc3\x97")); // ×
    closeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0x00000000));
    closeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff8e95a0));
    closeButton.onClick = [this]
    {
        if (onClose)
            onClose();
    };

    // Done / Continue button (shown when activated)
    addAndMakeVisible(continueButton);
    continueButton.setLookAndFeel(&buttonLnF);
    continueButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffffffff));
    continueButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff090a0c));
    continueButton.onClick = [this]
    {
        if (state.isActivated && onClose)
            onClose();
    };

    // Buy License ($4.99) button (Opens https://producertoy.com/product/detector)
    addAndMakeVisible(claimFreeButton);
    claimFreeButton.setLookAndFeel(&buttonLnF);
    claimFreeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffffffff));
    claimFreeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff090a0c));
    claimFreeButton.onClick = []
    {
        juce::URL(licensing::ProductConfig::buyUrl).launchInDefaultBrowser();
    };

    // Deactivate button
    addAndMakeVisible(deactivateButton);
    deactivateButton.setLookAndFeel(&buttonLnF);
    deactivateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff16181d));
    deactivateButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa1a1aa));
    deactivateButton.onClick = [this] { handleDeactivate(); };

    // Support button
    addAndMakeVisible(supportButton);
    supportButton.setLookAndFeel(&buttonLnF);
    supportButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff16181d));
    supportButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa1a1aa));
    supportButton.onClick = []
    {
        juce::URL(licensing::ProductConfig::supportUrl).launchInDefaultBrowser();
    };

    // Tab buttons
    auto setupTabBtn = [this](juce::TextButton& btn, Tab tab)
    {
        addAndMakeVisible(btn);
        btn.setLookAndFeel(&buttonLnF);
        btn.onClick = [this, tab] { setTab(tab); };
    };
    setupTabBtn(tabSerialButton, Tab::SerialKey);
    setupTabBtn(tabOfflineButton, Tab::OfflineFile);
    setupTabBtn(tabOnlineButton, Tab::OnlineAccount);

    // Method 1: Serial Controls
    addAndMakeVisible(serialEditor);
    serialEditor.setTextToShowWhenEmpty("PT-DET-XXXX-XXXX-XXXX-XXXX", juce::Colour(0xff52525b));
    serialEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0a0b0e));
    serialEditor.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    serialEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff27272a));
    serialEditor.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xff717684));
    serialEditor.setFont(juce::FontOptions("Consolas", 13.5f, juce::Font::bold));
    serialEditor.setJustification(juce::Justification::centred);

    addAndMakeVisible(pasteSerialButton);
    pasteSerialButton.setLookAndFeel(&buttonLnF);
    pasteSerialButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff16181d));
    pasteSerialButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd4d4d8));
    pasteSerialButton.onClick = [this]
    {
        const auto clip = juce::SystemClipboard::getTextFromClipboard().trim();
        if (clip.isNotEmpty())
        {
            serialEditor.setText(clip);
            statusMessage = "Serial pasted from clipboard.";
            isError = false;
            repaint();
        }
    };

    addAndMakeVisible(activateSerialButton);
    activateSerialButton.setLookAndFeel(&buttonLnF);
    activateSerialButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff22262d));
    activateSerialButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffffff));
    activateSerialButton.onClick = [this] { handleActivateSerial(); };

    // Method 2: Offline File Controls
    addAndMakeVisible(copyDeviceIdButton);
    copyDeviceIdButton.setLookAndFeel(&buttonLnF);
    copyDeviceIdButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff16181d));
    copyDeviceIdButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffffff));
    copyDeviceIdButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard(licensing::LicenseClient::getInstance().getHardwareDeviceHash());
        statusMessage = "Machine ID copied to clipboard.";
        isError = false;
        repaint();
    };

    addAndMakeVisible(importFileButton);
    importFileButton.setLookAndFeel(&buttonLnF);
    importFileButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff22262d));
    importFileButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffffff));
    importFileButton.onClick = [this] { handleImportOffline(); };

    // Method 3: Online Pairing Controls
    addAndMakeVisible(startPairingButton);
    startPairingButton.setLookAndFeel(&buttonLnF);
    startPairingButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff22262d));
    startPairingButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffffff));
    startPairingButton.onClick = [this] { handleStartPairing(); };

    addChildComponent(openBrowserButton);
    openBrowserButton.setLookAndFeel(&buttonLnF);
    openBrowserButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffffffff));
    openBrowserButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff090a0c));
    openBrowserButton.onClick = [this]
    {
        if (activeClaimUrl.isNotEmpty())
            juce::URL(activeClaimUrl).launchInDefaultBrowser();
    };

    addChildComponent(cancelPairingButton);
    cancelPairingButton.setLookAndFeel(&buttonLnF);
    cancelPairingButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff16181d));
    cancelPairingButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa1a1aa));
    cancelPairingButton.onClick = [this]
    {
        licensing::LicenseClient::getInstance().cancelPairingFlow();
        activePairingCode.clear();
        activeClaimUrl.clear();
        isWorking = false;
        statusMessage = "Pairing cancelled.";
        isError = false;
        resized();
        repaint();
    };

    refreshState();
    startTimerHz(2);
}

LicensePanel::~LicensePanel()
{
    stopTimer();
    licenseChooser.reset();

    closeButton.setLookAndFeel(nullptr);
    continueButton.setLookAndFeel(nullptr);
    claimFreeButton.setLookAndFeel(nullptr);
    deactivateButton.setLookAndFeel(nullptr);
    supportButton.setLookAndFeel(nullptr);

    tabSerialButton.setLookAndFeel(nullptr);
    tabOfflineButton.setLookAndFeel(nullptr);
    tabOnlineButton.setLookAndFeel(nullptr);

    pasteSerialButton.setLookAndFeel(nullptr);
    activateSerialButton.setLookAndFeel(nullptr);
    copyDeviceIdButton.setLookAndFeel(nullptr);
    importFileButton.setLookAndFeel(nullptr);
    startPairingButton.setLookAndFeel(nullptr);
    openBrowserButton.setLookAndFeel(nullptr);
    cancelPairingButton.setLookAndFeel(nullptr);
}

juce::Rectangle<int> LicensePanel::getCardBounds() const
{
    return getLocalBounds().withSizeKeepingCentre(state.isActivated ? 480 : 580, state.isActivated ? 280 : 390);
}

void LicensePanel::mouseDown(const juce::MouseEvent& event)
{
    // Clicking outside modal dismisses it only if unlocked
    if (state.isActivated && !getCardBounds().contains(event.getPosition()) && onClose)
        onClose();
}

void LicensePanel::timerCallback()
{
    if (isWorking && activePairingCode.isNotEmpty())
    {
        if (--pairingCountdown <= 0)
        {
            licensing::LicenseClient::getInstance().cancelPairingFlow();
            activePairingCode.clear();
            isWorking = false;
            statusMessage = "Pairing session timed out. Please try again.";
            isError = true;
            resized();
            repaint();
            return;
        }
        repaint();
    }

    if (++timerTicks % 4 != 0 || state.isActivated)
        return;

    const auto file = licensing::LicenseClient::getLicenseFile();
    if (!file.existsAsFile())
        return;

    licensing::LicenseClient::getInstance().initialize();
    auto newState = licensing::LicenseClient::getInstance().getCurrentState();
    if (!newState.isActivated)
        return;

    state = newState;
    statusMessage = "License verified.";
    isError = false;
    resized();
    repaint();

    juce::Component::SafePointer<LicensePanel> safeThis(this);
    juce::Timer::callAfterDelay(600, [safeThis]
    {
        if (auto* panel = safeThis.getComponent())
            if (panel->state.isActivated && panel->onClose)
                panel->onClose();
    });
}

void LicensePanel::setTab(Tab tab)
{
    currentTab = tab;
    statusMessage.clear();
    isError = false;
    resized();
    repaint();
}

void LicensePanel::refreshState()
{
    state = licensing::LicenseClient::getInstance().getCurrentState();
    resized();
    repaint();
}

void LicensePanel::handleActivateSerial()
{
    const auto serial = serialEditor.getText().trim();
    if (serial.isEmpty())
    {
        statusMessage = "Please enter your serial key.";
        isError = true;
        repaint();
        return;
    }

    isWorking = true;
    statusMessage = "Validating serial key...";
    isError = false;
    repaint();

    juce::Component::SafePointer<LicensePanel> safeThis(this);
    licensing::LicenseClient::getInstance().activateWithSerial(serial, [safeThis](bool success, const juce::String& msg)
    {
        if (auto* panel = safeThis.getComponent())
        {
            panel->isWorking = false;
            panel->statusMessage = msg;
            panel->isError = !success;
            panel->refreshState();

            if (success)
            {
                juce::Timer::callAfterDelay(700, [safeThis]
                {
                    if (auto* p = safeThis.getComponent())
                        if (p->state.isActivated && p->onClose)
                            p->onClose();
                });
            }
        }
    });
}

void LicensePanel::handleImportOffline()
{
    auto& client = licensing::LicenseClient::getInstance();
    client.initialize();
    if (client.isLicenseValid())
    {
        refreshState();
        statusMessage = "Valid offline license installed.";
        isError = false;
        repaint();
        if (onClose)
            onClose();
        return;
    }

    licenseChooser = std::make_unique<juce::FileChooser>(
        "Select your DETECTOR license file (.ptlic)", juce::File(), "*.ptlic");

    juce::Component::SafePointer<LicensePanel> safeThis(this);
    licenseChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis](const juce::FileChooser& chooser)
        {
            if (auto* panel = safeThis.getComponent())
            {
                const auto selectedFile = chooser.getResult();
                panel->licenseChooser.reset();
                if (!selectedFile.existsAsFile())
                    return;

                juce::String error;
                if (!licensing::LicenseClient::getInstance().installLicenseFile(selectedFile, error))
                {
                    panel->statusMessage = error;
                    panel->isError = true;
                    panel->repaint();
                    return;
                }

                panel->refreshState();
                panel->statusMessage = "License verified.";
                panel->isError = false;
                panel->repaint();

                juce::Timer::callAfterDelay(700, [safeThis]
                {
                    if (auto* current = safeThis.getComponent())
                        if (current->state.isActivated && current->onClose)
                            current->onClose();
                });
            }
        });
}

void LicensePanel::handleStartPairing()
{
    isWorking = true;
    activePairingCode.clear();
    activeClaimUrl.clear();
    pairingCountdown = 300;
    statusMessage = "Requesting pairing session...";
    isError = false;
    resized();
    repaint();

    juce::Component::SafePointer<LicensePanel> safeThis(this);
    licensing::LicenseClient::getInstance().startOnlinePairing(
        [safeThis](bool ready, const juce::String& code, const juce::String& claimUrl, const juce::String& error)
        {
            if (auto* panel = safeThis.getComponent())
            {
                if (ready)
                {
                    panel->activePairingCode = code;
                    panel->activeClaimUrl = claimUrl;
                    panel->statusMessage = "Pairing code active. Authorize in your browser.";
                    panel->isError = false;
                    panel->resized();
                    panel->repaint();
                }
                else
                {
                    panel->isWorking = false;
                    panel->statusMessage = error;
                    panel->isError = true;
                    panel->resized();
                    panel->repaint();
                }
            }
        },
        [safeThis](bool success, const juce::String& msg)
        {
            if (auto* panel = safeThis.getComponent())
            {
                panel->isWorking = false;
                panel->statusMessage = msg;
                panel->isError = !success;
                panel->activePairingCode.clear();
                panel->activeClaimUrl.clear();
                panel->refreshState();

                if (success)
                {
                    juce::Timer::callAfterDelay(700, [safeThis]
                    {
                        if (auto* p = safeThis.getComponent())
                            if (p->state.isActivated && p->onClose)
                                p->onClose();
                    });
                }
            }
        });
}

void LicensePanel::handleDeactivate()
{
    licensing::LicenseClient::getInstance().deactivate();
    refreshState();
    statusMessage = "License removed.";
    isError = false;
    repaint();

    if (onClose)
        onClose();
}

void LicensePanel::paint(juce::Graphics& g)
{
    // Darkened backdrop overlay
    g.fillAll(juce::Colour(0xd008080a));

    const auto card = getCardBounds().toFloat();

    // Modal chassis
    g.setColour(juce::Colour(0xff0e1014));
    g.fillRoundedRectangle(card, 10.0f);

    // Subtle metallic border
    g.setColour(juce::Colour(0xff27272a));
    g.drawRoundedRectangle(card, 10.0f, 1.0f);

    // Header Logo
    if (logoImage.isValid())
    {
        const float logoH = 26.0f;
        const float logoW = logoH * (static_cast<float>(logoImage.getWidth()) / static_cast<float>(logoImage.getHeight()));
        const float logoX = card.getCentreX() - logoW * 0.5f;
        const float logoY = card.getY() + 18.0f;
        juce::Graphics::ScopedSaveState stateSave(g);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(logoImage, juce::Rectangle<float>(logoX, logoY, logoW, logoH));
    }

    const float contentX = card.getX() + 32.0f;
    const float contentW = card.getWidth() - 64.0f;

    if (state.isActivated)
    {
        float y = card.getY() + 56.0f;

        // Subtitle
        g.setFont(getPanelFont(10.5f, juce::Font::bold));
        g.setColour(juce::Colour(0xffaeb3b9));
        g.drawText("STEREO IMAGING ENGINE", juce::roundToInt(contentX), juce::roundToInt(y), juce::roundToInt(contentW), 16, juce::Justification::centred);
        y += 22.0f;

        // "LIFETIME LICENSE" pill
        const juce::String tierText = "LIFETIME LICENSE";
        g.setFont(getPanelFont(10.0f, juce::Font::bold));
        const int pW = 130;
        const int pH = 20;
        const float pX = card.getCentreX() - pW * 0.5f;
        g.setColour(juce::Colour(0xff16181d));
        g.fillRoundedRectangle(pX, y, static_cast<float>(pW), static_cast<float>(pH), 4.0f);
        g.setColour(juce::Colour(0xff27272a));
        g.drawRoundedRectangle(pX, y, static_cast<float>(pW), static_cast<float>(pH), 4.0f, 1.0f);
        g.setColour(juce::Colour(0xffffffff));
        g.drawText(tierText, juce::roundToInt(pX), juce::roundToInt(y), pW, pH, juce::Justification::centred);
        y += 28.0f;

        // Info container
        g.setColour(juce::Colour(0xff090a0d));
        g.fillRoundedRectangle(contentX, y, contentW, 64.0f, 6.0f);
        g.setColour(juce::Colour(0xff1f232b));
        g.drawRoundedRectangle(contentX, y, contentW, 64.0f, 6.0f, 1.0f);

        float infoY = y + 12.0f;
        g.setFont(getPanelFont(12.5f, juce::Font::bold));
        g.setColour(juce::Colours::white);
        g.drawText("Registered User: " + state.registeredName, juce::roundToInt(contentX + 16.0f), juce::roundToInt(infoY), juce::roundToInt(contentW - 32.0f), 18, juce::Justification::centredLeft);
        infoY += 22.0f;

        g.setFont(getPanelFont(11.0f));
        g.setColour(juce::Colour(0xff8b949e));
        g.drawText("Account: " + state.maskedEmail, juce::roundToInt(contentX + 16.0f), juce::roundToInt(infoY), juce::roundToInt(contentW - 32.0f), 18, juce::Justification::centredLeft);
    }
    else
    {
        // Tab highlight underline
        const float tabY = card.getY() + 70.0f;
        const float tabW = (contentW - 16.0f) / 3.0f;
        float activeX = contentX;
        if (currentTab == Tab::OfflineFile) activeX += tabW + 8.0f;
        else if (currentTab == Tab::OnlineAccount) activeX += (tabW + 8.0f) * 2.0f;

        g.setColour(juce::Colour(0xffffffff));
        g.fillRect(activeX, tabY + 27.0f, tabW, 2.0f);

        const float areaY = tabY + 44.0f;

        if (currentTab == Tab::SerialKey)
        {
            g.setFont(getPanelFont(12.0f, juce::Font::bold));
            g.setColour(juce::Colours::white);
            g.drawText("Serial Key Activation", juce::roundToInt(contentX), juce::roundToInt(areaY), juce::roundToInt(contentW), 18, juce::Justification::centredLeft);

            g.setFont(getPanelFont(10.5f));
            g.setColour(juce::Colour(0xff8b949e));
            g.drawText("Enter your serial key from producertoy.com", juce::roundToInt(contentX), juce::roundToInt(areaY + 18.0f), juce::roundToInt(contentW), 16, juce::Justification::centredLeft);
        }
        else if (currentTab == Tab::OfflineFile)
        {
            g.setFont(getPanelFont(12.0f, juce::Font::bold));
            g.setColour(juce::Colours::white);
            g.drawText("Offline License File (.ptlic)", juce::roundToInt(contentX), juce::roundToInt(areaY), juce::roundToInt(contentW), 18, juce::Justification::centredLeft);

            const auto devId = licensing::LicenseClient::getInstance().getHardwareDeviceHash();
            const auto shortDev = devId.substring(0, juce::jmin(28, devId.length())) + "...";
            g.setFont(getPanelFont(10.5f));
            g.setColour(juce::Colour(0xff8b949e));
            g.drawText("Machine ID: " + shortDev, juce::roundToInt(contentX), juce::roundToInt(areaY + 18.0f), juce::roundToInt(contentW), 16, juce::Justification::centredLeft);
        }
        else if (currentTab == Tab::OnlineAccount)
        {
            g.setFont(getPanelFont(12.0f, juce::Font::bold));
            g.setColour(juce::Colours::white);
            g.drawText("Instant Browser Pairing", juce::roundToInt(contentX), juce::roundToInt(areaY), juce::roundToInt(contentW), 18, juce::Justification::centredLeft);

            if (activePairingCode.isNotEmpty())
            {
                g.setFont(juce::FontOptions("Consolas", 22.0f, juce::Font::bold));
                g.setColour(juce::Colour(0xffffffff));
                g.drawText(activePairingCode, juce::roundToInt(contentX), juce::roundToInt(areaY + 22.0f), juce::roundToInt(contentW), 30, juce::Justification::centredLeft);

                g.setFont(getPanelFont(10.5f));
                g.setColour(juce::Colour(0xff8b949e));
                g.drawText("Code expires in " + juce::String(pairingCountdown) + "s", juce::roundToInt(contentX), juce::roundToInt(areaY + 68.0f), juce::roundToInt(contentW), 16, juce::Justification::centredLeft);
            }
            else
            {
                g.setFont(getPanelFont(10.5f));
                g.setColour(juce::Colour(0xff8b949e));
                g.drawText("Authorize using your Producer Toy account.", juce::roundToInt(contentX), juce::roundToInt(areaY + 18.0f), juce::roundToInt(contentW), 16, juce::Justification::centredLeft);
            }
        }

        // Status message
        if (statusMessage.isNotEmpty())
        {
            g.setFont(getPanelFont(10.5f, isError ? juce::Font::bold : juce::Font::plain));
            g.setColour(isError ? juce::Colour(0xfff87171) : juce::Colour(0xff34d399));
            const float statusY = card.getBottom() - 76.0f;
            g.drawFittedText(statusMessage, juce::Rectangle<int>(
                static_cast<int>(contentX), static_cast<int>(statusY),
                static_cast<int>(contentW), 18), juce::Justification::centredLeft, 1);
        }
    }
}

void LicensePanel::resized()
{
    const auto card = getCardBounds();
    const int contentX = card.getX() + 32;
    const int contentW = card.getWidth() - 64;
    const int bottomBarY = card.getBottom() - 42;

    closeButton.setBounds(card.getRight() - 28, card.getY() + 8, 20, 20);

    if (state.isActivated)
    {
        closeButton.setVisible(true);
        continueButton.setVisible(true);
        deactivateButton.setVisible(true);
        supportButton.setVisible(true);

        claimFreeButton.setVisible(false);
        tabSerialButton.setVisible(false);
        tabOfflineButton.setVisible(false);
        tabOnlineButton.setVisible(false);
        serialEditor.setVisible(false);
        pasteSerialButton.setVisible(false);
        activateSerialButton.setVisible(false);
        copyDeviceIdButton.setVisible(false);
        importFileButton.setVisible(false);
        startPairingButton.setVisible(false);
        openBrowserButton.setVisible(false);
        cancelPairingButton.setVisible(false);

        auto bArea = juce::Rectangle<int>(contentX, bottomBarY, contentW, 28);
        continueButton.setBounds(bArea.removeFromLeft(90));
        bArea.removeFromLeft(10);
        deactivateButton.setBounds(bArea.removeFromLeft(100));
        bArea.removeFromLeft(10);
        supportButton.setBounds(bArea.removeFromLeft(90));
    }
    else
    {
        closeButton.setVisible(false);
        continueButton.setVisible(false);
        deactivateButton.setVisible(false);

        claimFreeButton.setVisible(true);
        supportButton.setVisible(true);
        tabSerialButton.setVisible(true);
        tabOfflineButton.setVisible(true);
        tabOnlineButton.setVisible(true);

        // Tab bar layout
        const int tabY = card.getY() + 70;
        const int tabW = (contentW - 16) / 3;
        tabSerialButton.setBounds(contentX, tabY, tabW, 26);
        tabOfflineButton.setBounds(contentX + tabW + 8, tabY, tabW, 26);
        tabOnlineButton.setBounds(contentX + (tabW + 8) * 2, tabY, tabW, 26);

        auto updateTabStyle = [this](juce::TextButton& btn, bool active)
        {
            btn.setColour(juce::TextButton::buttonColourId, active ? juce::Colour(0xff181b20) : juce::Colour(0xff0c0d10));
            btn.setColour(juce::TextButton::textColourOffId, active ? juce::Colour(0xffffffff) : juce::Colour(0xff717684));
        };
        updateTabStyle(tabSerialButton, currentTab == Tab::SerialKey);
        updateTabStyle(tabOfflineButton, currentTab == Tab::OfflineFile);
        updateTabStyle(tabOnlineButton, currentTab == Tab::OnlineAccount);

        const int activeAreaY = tabY + 84;

        // Tab 1: Serial
        const bool isSerial = (currentTab == Tab::SerialKey);
        serialEditor.setVisible(isSerial);
        pasteSerialButton.setVisible(isSerial);
        activateSerialButton.setVisible(isSerial);
        if (isSerial)
        {
            const int pasteW = 60;
            const int actW = 80;
            const int gap = 8;
            const int editW = contentW - pasteW - actW - (gap * 2);

            serialEditor.setBounds(contentX, activeAreaY, editW, 30);
            pasteSerialButton.setBounds(contentX + editW + gap, activeAreaY, pasteW, 30);
            activateSerialButton.setBounds(contentX + editW + pasteW + (gap * 2), activeAreaY, actW, 30);
        }

        // Tab 2: Offline File
        const bool isOffline = (currentTab == Tab::OfflineFile);
        copyDeviceIdButton.setVisible(isOffline);
        importFileButton.setVisible(isOffline);
        if (isOffline)
        {
            copyDeviceIdButton.setBounds(contentX, activeAreaY, 130, 30);
            importFileButton.setBounds(contentX + 138, activeAreaY, 140, 30);
        }

        // Tab 3: Online Account
        const bool isOnline = (currentTab == Tab::OnlineAccount);
        startPairingButton.setVisible(isOnline && activePairingCode.isEmpty());
        openBrowserButton.setVisible(isOnline && activePairingCode.isNotEmpty());
        cancelPairingButton.setVisible(isOnline && activePairingCode.isNotEmpty());
        if (isOnline)
        {
            if (activePairingCode.isEmpty())
            {
                startPairingButton.setBounds(contentX, activeAreaY, 130, 30);
            }
            else
            {
                openBrowserButton.setBounds(contentX, activeAreaY + 12, 130, 30);
                cancelPairingButton.setBounds(contentX + 138, activeAreaY + 12, 80, 30);
            }
        }

        // Footer buttons
        auto bArea = juce::Rectangle<int>(contentX, bottomBarY, contentW, 28);
        claimFreeButton.setBounds(bArea.removeFromLeft(136));
        bArea.removeFromLeft(10);
        supportButton.setBounds(bArea.removeFromLeft(90));
    }
}

} // namespace detector::ui

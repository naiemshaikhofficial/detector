#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace detector
{

namespace
{
    // Pop-bright Aurora / Neon-Charcoal palette (vivid & punchy on pure black)
    juce::Colour softAuroraAt(float t) noexcept
    {
        static constexpr uint32_t stops[7] = {
            0xff00f0ff, // Bright Electric Cyan
            0xff1eb6ff, // Luminous Sky Blue
            0xff2d7eff, // Electric Cobalt Blue
            0xff6a5cff, // Indigo Violet
            0xff8b3dff, // Vivid Neon Violet
            0xffc635f2, // Electric Orchid
            0xffff2ed1  // Hot Neon Magenta
        };
        const float wrapped = t - std::floor(t);
        const float scaled  = wrapped * 6.0f;
        const int idx0      = static_cast<int>(scaled) % 6;
        const int idx1      = (idx0 + 1) % 7;
        const float frac    = scaled - std::floor(scaled);
        return juce::Colour(stops[idx0]).interpolatedWith(juce::Colour(stops[idx1]), frac);
    }

    juce::Colour scaleAccentColour(int rootNote, int scaleType) noexcept
    {
        if (rootNote < 0)
            return juce::Colour(0xff8e94a6);
        // Warm soft champagne/peach for Major/Lydian/Mixolydian; cool soft aqua/lavender for Minor/Dorian/Phrygian
        const bool isMajorFamily = (scaleType == static_cast<int>(ScaleType::Major)
                                 || scaleType == static_cast<int>(ScaleType::Lydian)
                                 || scaleType == static_cast<int>(ScaleType::Mixolydian)
                                 || scaleType == static_cast<int>(ScaleType::PentatonicMajor));
        return isMajorFamily ? juce::Colour(0xffd0d5e2) : juce::Colour(0xff72d5e8);
    }
} // namespace

DetectorAudioProcessorEditor::DetectorAudioProcessorEditor(DetectorAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      modeSelector(juce::StringArray { "Auto", "Manual" },
                   p.getAPVTS(),
                   ParameterIDs::detectionMode,
                   { 0, 1 },
                   { juce::Colour(0xff72d5e8), juce::Colour(0xffd97ea8) }),
      majorMinorSelector(juce::StringArray { "Both", "Major", "Minor" },
                         p.getAPVTS(),
                         ParameterIDs::majorMinorFilter,
                         { 0, 1, 2 },
                         { juce::Colour(0xffa985e0), juce::Colour(0xffcbd0dc), juce::Colour(0xff72d5e8) }),
      pianoLeft(p.getTelemetry(), 60, 1),
      pianoRight(p.getTelemetry(), 72, 1),
      advancedOverlay(p.getAPVTS()),
      timelineOverlay(p),
      fifthsOverlay(p),
      searchOverlay(p)
{
    setLookAndFeel(&customLookAndFeel);
    setOpaque(true);

    // Keep FULL native high-DPI resolution (zero pixelation when zoomed/maximized!)
    mascotImage = juce::ImageCache::getFromMemory(BinaryData::producertoy_mascot_png,
                                                 BinaryData::producertoy_mascot_pngSize);
    producerToyLogo = juce::ImageCache::getFromMemory(BinaryData::producertoy_logo_png,
                                                      BinaryData::producertoy_logo_pngSize);
    detectorScriptLogo = juce::ImageCache::getFromMemory(BinaryData::detector_script_logo_png,
                                                         BinaryData::detector_script_logo_pngSize);
    scriptTypeface = juce::Typeface::createSystemTypefaceFor(BinaryData::DetectorScriptFont_ttf,
                                                             BinaryData::DetectorScriptFont_ttfSize);

    powerBtn.setButtonText("");
    powerBtn.setTooltip("Power On / Bypass");
    powerBtn.onClick = [this]()
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter(ParameterIDs::powerEnabled))
        {
            const bool next = (param->getValue() < 0.5f);
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };
    addAndMakeVisible(powerBtn);

    settingsBtn.setButtonText("");
    settingsBtn.setTooltip("Advanced Settings");
    settingsBtn.onClick = [this]()
    {
        advancedOverlay.setVisible(!advancedOverlay.isVisible());
        historyOverlay.setVisible(false);
        infoOverlay.setVisible(false);
    };
    addAndMakeVisible(settingsBtn);

    infoBtn.setButtonText("");
    infoBtn.setTooltip("About DETECTOR");
    infoBtn.onClick = [this]()
    {
        infoOverlay.setVisible(!infoOverlay.isVisible());
        advancedOverlay.setVisible(false);
        historyOverlay.setVisible(false);
    };
    addAndMakeVisible(infoBtn);

    lockBtn.setButtonText("");
    lockBtn.setVisible(false);

    historyBtn.setButtonText("");
    historyBtn.setTooltip("Key History");
    historyBtn.onClick = [this]()
    {
        historyOverlay.setVisible(!historyOverlay.isVisible());
        advancedOverlay.setVisible(false);
        infoOverlay.setVisible(false);
    };
    addAndMakeVisible(historyBtn);

    centerKeyTriggerBtn.setButtonText("");
    centerKeyTriggerBtn.setTooltip("Click to Rescan Key");
    centerKeyTriggerBtn.onClick = [this]()
    {
        if (isPoweredOn)
            audioProcessor.triggerManualAnalysis();
    };
    addAndMakeVisible(centerKeyTriggerBtn);

    bindBtn.setButtonText("");
    bindBtn.setTooltip("Bind MIDI Keyboard to Scale Chords");
    bindBtn.onClick = [this]()
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter(ParameterIDs::bindToKeyboard))
            p->setValueNotifyingHost(p->getValue() < 0.5f ? 1.0f : 0.0f);
    };
    addAndMakeVisible(bindBtn);

    whiteKeysBtn.setButtonText("");
    whiteKeysBtn.setTooltip("Scale White Keys: Play only white keys to stay in the detected scale");
    whiteKeysBtn.onClick = [this]()
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter(ParameterIDs::scaleWhiteKeys))
            p->setValueNotifyingHost(p->getValue() < 0.5f ? 1.0f : 0.0f);
    };
    addAndMakeVisible(whiteKeysBtn);

    voiceLeadBtn.setButtonText("");
    voiceLeadBtn.setTooltip("Voice Leading: Smooth minimal-movement chord inversions for Bind & Drag MIDI");
    voiceLeadBtn.onClick = [this]()
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter(ParameterIDs::voiceLeading))
            p->setValueNotifyingHost(p->getValue() < 0.5f ? 1.0f : 0.0f);
    };
    addAndMakeVisible(voiceLeadBtn);

    timelineBtn.setButtonText("");
    timelineBtn.setTooltip("Open Full Song Chord Timeline (up to 32 chords)");
    timelineBtn.onClick = [this]()
    {
        timelineOverlay.setVisible(!timelineOverlay.isVisible());
        if (timelineOverlay.isVisible())
        {
            historyOverlay.setVisible(false);
            advancedOverlay.setVisible(false);
            fifthsOverlay.setVisible(false);
            infoOverlay.setVisible(false);
            timelineOverlay.toFront(true);
            timelineOverlay.repaint();
        }
    };
    addChildComponent(timelineBtn);

    fifthsBtn.setButtonText("");
    fifthsBtn.setTooltip("Circle of Fifths: Explore relative & neighbor keys");
    fifthsBtn.onClick = [this]()
    {
        fifthsOverlay.setVisible(!fifthsOverlay.isVisible());
        if (fifthsOverlay.isVisible())
        {
            historyOverlay.setVisible(false);
            advancedOverlay.setVisible(false);
            timelineOverlay.setVisible(false);
            infoOverlay.setVisible(false);
            fifthsOverlay.toFront(true);
            fifthsOverlay.repaint();
        }
    };
    addAndMakeVisible(fifthsBtn);

    searchBtn.setButtonText("");
    searchBtn.setTooltip("Search & Pick Any of 31 World Scales Manually");
    searchBtn.onClick = [this]()
    {
        searchOverlay.setVisible(!searchOverlay.isVisible());
        if (searchOverlay.isVisible())
        {
            historyOverlay.setVisible(false);
            advancedOverlay.setVisible(false);
            timelineOverlay.setVisible(false);
            fifthsOverlay.setVisible(false);
            infoOverlay.setVisible(false);
            searchOverlay.toFront(true);
            searchOverlay.repaint();
        }
    };
    addAndMakeVisible(searchBtn);

    licenseBtn.setButtonText("");
    licenseBtn.setTooltip("License & Activation (Producer Toy Account / Serial Key / Offline File)");
    licenseBtn.onClick = [this]()
    {
        if (licenseOverlay != nullptr)
        {
            licenseOverlay->setVisible(!licenseOverlay->isVisible());
            if (licenseOverlay->isVisible())
            {
                historyOverlay.setVisible(false);
                advancedOverlay.setVisible(false);
                timelineOverlay.setVisible(false);
                fifthsOverlay.setVisible(false);
                searchOverlay.setVisible(false);
                infoOverlay.setVisible(false);
                licenseOverlay->refreshState();
                licenseOverlay->toFront(true);
            }
        }
    };
    addAndMakeVisible(licenseBtn);

    soundBtn.setButtonText("");
    soundBtn.setTooltip("Cycle Audition Sound: Rhodes / Piano / Pad / Pluck");
    soundBtn.onClick = [this]()
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter(ParameterIDs::auditionSound))
        {
            const int cur = static_cast<int>(std::round(param->convertFrom0to1(param->getValue())));
            const int next = (cur + 1) % 4;
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
            repaint();
        }
    };
    addAndMakeVisible(soundBtn);

    relativeModeBtn.setButtonText("");
    relativeModeBtn.setTooltip("Toggle Relative & Borrowed Chords (vi/III, Secondary Dominants, Modal Interchange)");
    relativeModeBtn.onClick = [this]()
    {
        showRelativeChords = !showRelativeChords;
        repaint();
    };
    addAndMakeVisible(relativeModeBtn);

    variationBtn.setButtonText("");
    variationBtn.setTooltip("Cycle Scale Chord Variations: Triad / 7th / 9th / 1st Inv / 2nd Inv");
    variationBtn.onClick = [this]()
    {
        chordVariationMode = (chordVariationMode + 1) % 5;
        repaint();
    };
    addAndMakeVisible(variationBtn);

    auto hookPiano = [this](PianoKeyboardComponent& pk)
    {
        pk.onNotePressed = [this](int midiNote)
        {
            if (!audioProcessor.isUnlockedAndVerified())
            {
                if (licenseOverlay != nullptr)
                {
                    licenseOverlay->refreshState();
                    licenseOverlay->setVisible(true);
                    licenseOverlay->toFront(true);
                }
                return;
            }
            if (isPoweredOn)
            {
                audioProcessor.auditionNoteOn(midiNote);
                audioProcessor.triggerOnScreenNoteDetection(midiNote);
            }
        };
        pk.onNoteReleased = [this](int midiNote)
        {
            audioProcessor.auditionNoteOff(midiNote);
        };
        addAndMakeVisible(pk);
    };
    hookPiano(pianoLeft);
    hookPiano(pianoRight);
    addAndMakeVisible(modeSelector);

    scalePrefBox.addItemList(DetectorParameters::getScalePreferenceNames(), 1);
    scalePrefAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        p.getAPVTS(), ParameterIDs::scalePreference, scalePrefBox);
    addAndMakeVisible(scalePrefBox);

    addAndMakeVisible(majorMinorSelector);

    addChildComponent(historyOverlay);
    addChildComponent(advancedOverlay);
    addChildComponent(timelineOverlay);
    addChildComponent(fifthsOverlay);
    addChildComponent(searchOverlay);
    addChildComponent(infoOverlay);
    licenseOverlay = std::make_unique<detector::ui::LicensePanel>([this]()
    {
        if (licenseOverlay != nullptr)
            licenseOverlay->setVisible(false);
        repaint();
    });
    addChildComponent(*licenseOverlay);
    if (!audioProcessor.isUnlockedAndVerified())
    {
        licenseOverlay->refreshState();
        licenseOverlay->setVisible(true);
        licenseOverlay->toFront(true);
    }

    lastSeenGeneration = audioProcessor.getTelemetry().resultGeneration.load(std::memory_order_relaxed);

    setResizable(true, true);
    setResizeLimits(760, 480, 1920, 1080);
    setSize(1020, 610);

    startTimerHz(18);
}

DetectorAudioProcessorEditor::~DetectorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void DetectorAudioProcessorEditor::timerCallback()
{
    modeSelector.updateFromParameter();
    majorMinorSelector.updateFromParameter();
    pianoLeft.updateTelemetry();
    pianoRight.updateTelemetry();

    const bool pwr = (audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::powerEnabled)->load(std::memory_order_relaxed) > 0.5f);
    const bool bnd = (audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::bindToKeyboard)->load(std::memory_order_relaxed) > 0.5f);
    const bool wht = (audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::scaleWhiteKeys)->load(std::memory_order_relaxed) > 0.5f);
    const bool vld = (audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::voiceLeading)->load(std::memory_order_relaxed) > 0.5f);
    const auto& tel = audioProcessor.getTelemetry();
    const int root = tel.detectedRootNote.load(std::memory_order_relaxed);
    const int scale = tel.detectedScaleType.load(std::memory_order_relaxed);
    const int pRoot = tel.parentRootNote.load(std::memory_order_relaxed);
    const int pScale = tel.parentScaleType.load(std::memory_order_relaxed);
    const float conf = tel.confidencePercent.load(std::memory_order_relaxed);
    const bool active = pwr && tel.isAudioActive.load(std::memory_order_relaxed);
    const bool capturing = pwr && tel.isManualCapturing.load(std::memory_order_relaxed);
    const float rmsL = tel.inputRmsDbL.load(std::memory_order_relaxed);
    const float rmsR = tel.inputRmsDbR.load(std::memory_order_relaxed);

    const float targetLevel  = pwr ? juce::jlimit(0.0f, 1.0f, (std::max(rmsL, rmsR) + 55.0f) / 50.0f) : 0.0f;
    const float targetLevelL = pwr ? juce::jlimit(0.0f, 1.0f, (rmsL + 55.0f) / 49.0f) : 0.0f;
    const float targetLevelR = pwr ? juce::jlimit(0.0f, 1.0f, (rmsR + 55.0f) / 49.0f) : 0.0f;
    smoothedLevel = smoothedLevel * 0.85f + targetLevel * 0.15f;
    const float nextL = smoothedLevelL * 0.84f + targetLevelL * 0.16f;
    const float nextR = smoothedLevelR * 0.84f + targetLevelR * 0.16f;
    const bool railRepaint = (std::abs(nextL - smoothedLevelL) > 0.003f || std::abs(nextR - smoothedLevelR) > 0.003f
                              || nextL > 0.008f || nextR > 0.008f);
    smoothedLevelL = (nextL < 0.003f && targetLevelL == 0.0f) ? 0.0f : nextL;
    smoothedLevelR = (nextR < 0.003f && targetLevelR == 0.0f) ? 0.0f : nextR;
    if (railRepaint || smoothedLevel > 0.008f)
    {
        railWavePhase += 0.08f;
        if (railWavePhase > juce::MathConstants<float>::twoPi)
            railWavePhase -= juce::MathConstants<float>::twoPi;
    }

    const int singleMidi = tel.detectedSingleMidiNote.load(std::memory_order_relaxed);
    bool fullRepaint = (pwr != isPoweredOn || bnd != isBindOn || wht != isWhiteKeysOn || vld != isVoiceLeadOn ||
                        root != displayRoot || scale != displayScale ||
                        pRoot != displayParentRoot || pScale != displayParentScale ||
                        singleMidi != displaySingleMidiNote ||
                        active != isAudioActive || capturing != isCapturing);
    bool ringRepaint = fullRepaint || (smoothedLevel > 0.008f) || railRepaint;

    displaySingleMidiNote = singleMidi;

    isPoweredOn = pwr;
    isBindOn = bnd;
    isWhiteKeysOn = wht;
    isVoiceLeadOn = vld;
    displayRoot = root;
    displayScale = scale;
    if (!isRootLocked || displayParentRoot < 0)
    {
        displayParentRoot = pRoot;
        displayParentScale = pScale;
    }
    isAudioActive = active;
    isCapturing = capturing;

    const float targetHandle = !isPoweredOn ? 0.0f : ((isAudioActive || isCapturing) ? 1.0f : 0.22f);
    if (std::abs(targetHandle - handleExtend) > 0.004f)
    {
        handleExtend = handleExtend * 0.80f + targetHandle * 0.20f;
        ringRepaint = true;
    }

    if (isAudioActive || isCapturing)
    {
        scanPhase += 0.018f;
        if (scanPhase > 1.0f)
            scanPhase -= 1.0f;
        scanAngle += 0.028f;
        if (scanAngle > juce::MathConstants<float>::twoPi)
            scanAngle -= juce::MathConstants<float>::twoPi;

        dotClockAccum += 1.0f / 18.0f;
        if (dotClockAccum >= 0.85f) // Slow clock-seconds step (~0.85s per dot)
        {
            dotClockAccum -= 0.85f;
            dotStep = (dotStep + 1) % 6;
        }
        ringRepaint = true;
    }

    const uint32_t gen = tel.resultGeneration.load(std::memory_order_acquire);
    if (gen != lastSeenGeneration)
    {
        lastSeenGeneration = gen;
        historyOverlay.addEntryIfChanged(root, scale, conf);
        fullRepaint = true;
    }

    const uint32_t cGen = tel.chordGeneration.load(std::memory_order_acquire);
    if (cGen != lastSeenChordGen)
    {
        lastSeenChordGen = cGen;
        if (timelineOverlay.isVisible())
            timelineOverlay.repaint();
        fullRepaint = true;
    }

    if (fullRepaint)
        repaint();
    else
    {
        if (ringRepaint && !ringRepaintBounds.isEmpty())
            repaint(ringRepaintBounds);
        if (railRepaint)
        {
            if (!leftRailBounds.isEmpty())  repaint(leftRailBounds);
            if (!rightRailBounds.isEmpty()) repaint(rightRailBounds);
        }
    }
}

void DetectorAudioProcessorEditor::rebuildStaticBackdrop()
{
    const int iw = std::max(1, getWidth());
    const int ih = std::max(1, getHeight());
    staticBackdrop = juce::Image(juce::Image::RGB, iw, ih, true);
    juce::Graphics g(staticBackdrop);

    const float w = static_cast<float>(iw);
    const float h = static_cast<float>(ih);
    const float cx = w * 0.5f;
    const float s = juce::jlimit(0.85f, 1.45f, w / 880.0f);

    // 1. Deep Obsidian Charcoal Stage (clean, dark, minimalistic)
    juce::ColourGradient bgGrad(juce::Colour(0xff0b0b0e), cx, h * 0.32f,
                                juce::Colour(0xff040406), cx, h, true);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Machined 3D Left & Right Rack Hardware Rails (neutral charcoal metallic)
    const float railW = 18.0f * s;
    auto drawRackRail = [&](float rx, bool isLeft)
    {
        juce::ColourGradient railGrad(juce::Colour(isLeft ? 0xff0a0a0a : 0xff121212), rx, 0.0f,
                                      juce::Colour(isLeft ? 0xff121212 : 0xff0a0a0a), rx + railW, 0.0f, false);
        railGrad.addColour(0.30, juce::Colour(0xff242424));
        railGrad.addColour(0.65, juce::Colour(0xff171717));
        g.setGradientFill(railGrad);
        g.fillRect(rx, 0.0f, railW, h);

        const float handleW = 4.5f * s;
        const float handleX = rx + (railW - handleW) * 0.5f;
        const float handleY = 42.0f * s;
        const float handleH = h - 84.0f * s;
        g.setColour(juce::Colour(0xb0000000));
        g.fillRoundedRectangle(handleX + (isLeft ? 1.5f : -1.5f), handleY + 2.0f, handleW, handleH, handleW * 0.5f);

        juce::ColourGradient hGrad(juce::Colour(0xff363636), handleX, handleY,
                                   juce::Colour(0xff121212), handleX + handleW, handleY, false);
        g.setGradientFill(hGrad);
        g.fillRoundedRectangle(handleX, handleY, handleW, handleH, handleW * 0.5f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawRoundedRectangle(handleX, handleY, handleW, handleH, handleW * 0.5f, 0.8f);

        for (float sy : { 18.0f * s, h - 18.0f * s })
        {
            const float scx = rx + railW * 0.5f;
            g.setColour(juce::Colour(0xff050505));
            g.fillEllipse(scx - 3.4f, sy - 3.4f, 6.8f, 6.8f);
            g.setColour(juce::Colour(0xff2c2c2c));
            g.fillEllipse(scx - 2.4f, sy - 2.4f, 4.8f, 4.8f);
        }

        // Calibrated studio meter micro-ticks beside the rail bar
        const float tickX0 = isLeft ? (rx + railW - 4.0f * s) : (rx + 1.5f * s);
        const float tickX1 = tickX0 + 2.5f * s;
        g.setColour(juce::Colour(0x28ffffff));
        for (int t = 0; t <= 8; ++t)
        {
            const float ty = handleY + (handleH * static_cast<float>(t) / 8.0f);
            g.drawLine(tickX0, ty, tickX1, ty, (t % 2 == 0) ? 1.1f : 0.7f);
        }

        const float edgeX = isLeft ? (rx + railW) : rx;
        g.setColour(juce::Colour(0xc8000000));
        g.fillRect(isLeft ? edgeX : (edgeX - 2.5f), 0.0f, 2.5f, h);
        g.setColour(juce::Colour(0x24ffffff));
        g.drawVerticalLine(static_cast<int>(edgeX), 0.0f, h);
    };
    drawRackRail(0.0f, true);
    drawRackRail(w - railW, false);

    // 2. Sculpted 3D Top Header Plate + Bottom Control Deck + Branding (cached in staticBackdrop)
    {
        const float hdrY = 48.0f * s;
        const float hdrCurve = 6.0f * s;
        juce::Path hdrSeam;
        hdrSeam.startNewSubPath(railW + 1.0f, hdrY - hdrCurve * 0.4f);
        hdrSeam.cubicTo(cx * 0.45f, hdrY - hdrCurve * 0.2f,
                        cx - 130.0f * s, hdrY + hdrCurve,
                        cx, hdrY + hdrCurve);
        hdrSeam.cubicTo(cx + 130.0f * s, hdrY + hdrCurve,
                        w - cx * 0.45f, hdrY - hdrCurve * 0.2f,
                        w - railW - 1.0f, hdrY - hdrCurve * 0.4f);

        juce::Path hdrPlate(hdrSeam);
        hdrPlate.lineTo(w - railW - 1.0f, 0.0f);
        hdrPlate.lineTo(railW + 1.0f, 0.0f);
        hdrPlate.closeSubPath();

        // Deep 3D drop shadow cast onto upper stage
        g.setColour(juce::Colour(0xd8000000));
        g.strokePath(hdrSeam, juce::PathStrokeType(10.0f));

        juce::ColourGradient hdrGrad(juce::Colour(0xff131418), cx, 0.0f,
                                     juce::Colour(0xff0a0a0d), cx, hdrY + hdrCurve, false);
        g.setGradientFill(hdrGrad);
        g.fillPath(hdrPlate);

        juce::ColourGradient seamGrad(juce::Colour(0xc800f0ff), railW + 1.0f, hdrY,
                                      juce::Colour(0xc8ff2ed1), w - railW - 1.0f, hdrY, false);
        seamGrad.addColour(0.35, juce::Colour(0xc82d7eff));
        seamGrad.addColour(0.70, juce::Colour(0xc88b3dff));
        g.setGradientFill(seamGrad);
        g.strokePath(hdrSeam, juce::PathStrokeType(1.3f));
    }

    {
        const float deckY = static_cast<float>(scaleChordsStripBounds.getY()) - 18.0f;
        const float wingDip = 7.0f * s;
        juce::Path deckPath;
        deckPath.startNewSubPath(railW + 1.0f, deckY + wingDip);
        deckPath.cubicTo(cx * 0.45f, deckY + wingDip * 0.25f,
                         cx - 120.0f * s, deckY - wingDip * 0.85f,
                         cx, deckY - wingDip * 0.95f);
        deckPath.cubicTo(cx + 120.0f * s, deckY - wingDip * 0.85f,
                         w - cx * 0.45f, deckY + wingDip * 0.25f,
                         w - railW - 1.0f, deckY + wingDip);
        deckPath.lineTo(w - railW - 1.0f, h);
        deckPath.lineTo(railW + 1.0f, h);
        deckPath.closeSubPath();

        juce::Path seam;
        seam.startNewSubPath(railW + 1.0f, deckY + wingDip);
        seam.cubicTo(cx * 0.45f, deckY + wingDip * 0.25f,
                     cx - 120.0f * s, deckY - wingDip * 0.85f,
                     cx, deckY - wingDip * 0.95f);
        seam.cubicTo(cx + 120.0f * s, deckY - wingDip * 0.85f,
                     w - cx * 0.45f, deckY + wingDip * 0.25f,
                     w - railW - 1.0f, deckY + wingDip);

        g.setColour(juce::Colour(0xd8000000));
        g.strokePath(seam, juce::PathStrokeType(12.0f));

        juce::ColourGradient deckGrad(juce::Colour(0xff111216), cx, deckY - wingDip,
                                      juce::Colour(0xff050507), cx, h, false);
        deckGrad.addColour(0.22, juce::Colour(0xff0b0b0e));
        g.setGradientFill(deckGrad);
        g.fillPath(deckPath);

        juce::ColourGradient deckSeamGrad(juce::Colour(0xd000f0ff), railW + 1.0f, deckY,
                                          juce::Colour(0xd0ff2ed1), w - railW - 1.0f, deckY, false);
        deckSeamGrad.addColour(0.35, juce::Colour(0xd02d7eff));
        deckSeamGrad.addColour(0.70, juce::Colour(0xd08b3dff));
        g.setGradientFill(deckSeamGrad);
        g.strokePath(seam, juce::PathStrokeType(1.4f));
    }

    g.setOpacity(1.0f);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

    const int hdrPad = static_cast<int>(railW + 12.0f * s);
    const int mascotH = static_cast<int>(28.0f * s);
    const int mascotW = static_cast<int>(32.0f * s);
    if (mascotImage.isValid())
        g.drawImageWithin(mascotImage, hdrPad, static_cast<int>(11.0f * s), mascotW, mascotH, juce::RectanglePlacement::centred);

    if (producerToyLogo.isValid())
        g.drawImageWithin(producerToyLogo, hdrPad + mascotW + 6, static_cast<int>(10.0f * s),
                          static_cast<int>(108.0f * s), static_cast<int>(30.0f * s),
                          juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid);

    // Subtle octave micro-labels beneath Left & Right Split Pianos
    g.setColour(juce::Colour(0xff525664));
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("OCT 4  |  C4 - B4", pianoLeft.getX() + 4, pianoLeft.getBottom() + 4,
               140, 12, juce::Justification::centredLeft, false);
    g.drawText("C5 - B5  |  OCT 5", pianoRight.getRight() - 144, pianoRight.getBottom() + 4,
               140, 12, juce::Justification::centredRight, false);
}

void DetectorAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float w = bounds.getWidth();
    const float s = juce::jlimit(0.85f, 1.45f, w / 880.0f);

    if (!staticBackdrop.isValid() || staticBackdrop.getWidth() != getWidth() || staticBackdrop.getHeight() != getHeight())
        rebuildStaticBackdrop();
    g.drawImageAt(staticBackdrop, 0, 0);

    // Center Key Ring (flanked by Left & Right 1-Octave Split Pianos)
    drawCenterKeyRing(g, bounds);

    // Liquid-Rising Soft RGB Level Visualizers inside Left & Right Rack Rail Bars
    {
        const float railW = 18.0f * s;
        const float handleW = 4.5f * s;
        const float handleY = 42.0f * s;
        const float handleH = bounds.getHeight() - 84.0f * s;

        auto drawLiquidRailMeter = [&](float rx, float level, float phaseOff)
        {
            if (level <= 0.005f || handleH <= 4.0f)
                return;

            const float hx = rx + (railW - handleW) * 0.5f;
            const auto barRect = juce::Rectangle<float>(hx, handleY, handleW, handleH);

            juce::Graphics::ScopedSaveState state(g);
            juce::Path clip;
            clip.addRoundedRectangle(barRect, handleW * 0.5f);
            g.reduceClipRegion(clip);

            const float fillH = handleH * juce::jlimit(0.0f, 1.0f, level);
            const float topY  = barRect.getBottom() - fillH;

            // Subtle, slow silky liquid wave meniscus at top edge
            juce::Path liquid;
            const float waveAmp = (0.6f + 0.9f * level) * s;
            liquid.startNewSubPath(hx, barRect.getBottom());
            liquid.lineTo(hx, topY + std::sin(railWavePhase + phaseOff) * waveAmp);
            liquid.quadraticTo(hx + handleW * 0.5f,
                               topY - std::sin(railWavePhase + phaseOff + 1.5f) * waveAmp,
                               hx + handleW,
                               topY + std::cos(railWavePhase + phaseOff) * waveAmp);
            liquid.lineTo(hx + handleW, barRect.getBottom());
            liquid.closeSubPath();

            // Subtle luminous Cyan -> Electric Blue -> Violet -> Hot Magenta meter gradient
            juce::ColourGradient rgbGrad(juce::Colour(0xd800f0ff), hx, barRect.getBottom(),
                                         juce::Colour(0xd8ff2ed1), hx, barRect.getY(), false);
            rgbGrad.addColour(0.33, juce::Colour(0xd82d7eff));
            rgbGrad.addColour(0.68, juce::Colour(0xd88b3dff));
            g.setGradientFill(rgbGrad);
            g.fillPath(liquid);
        };

        drawLiquidRailMeter(0.0f, smoothedLevelL, 0.0f);
        drawLiquidRailMeter(w - railW, smoothedLevelR, 1.8f);
    }

    // Top-Right Header Controls: ACTIVATE/PRO + Search + Sound + 5ths + DRAG MIDI + Info (i)
    {
        const int cCount = std::min(6, audioProcessor.getTelemetry().chordCount.load(std::memory_order_relaxed));
        const bool hasChords = (cCount > 0);
        const int dmW = static_cast<int>(92.0f * s);
        const int dmH = static_cast<int>(22.0f * s);
        const int dmX = infoBtn.getX() - dmW - 12;
        const int dmY = infoBtn.getY() + (infoBtn.getHeight() - dmH) / 2;
        dragMidiBounds = juce::Rectangle<int>(dmX, dmY, dmW, dmH);
        const auto df = dragMidiBounds.toFloat();

        auto drawThemeBorder = [&](const juce::Rectangle<float>& r, float corner, float alpha = 0.72f)
        {
            juce::ColourGradient bGrad(juce::Colour(0xff00f0ff).withAlpha(alpha), r.getX(), r.getCentreY(),
                                       juce::Colour(0xffff2ed1).withAlpha(alpha), r.getRight(), r.getCentreY(), false);
            bGrad.addColour(0.35, juce::Colour(0xff2d7eff).withAlpha(alpha));
            bGrad.addColour(0.70, juce::Colour(0xff8b3dff).withAlpha(alpha));
            g.setGradientFill(bGrad);
            g.drawRoundedRectangle(r, corner, 1.0f);
        };

        const int fW = static_cast<int>(48.0f * s);
        const int fX = dmX - fW - 8;
        fifthsBtn.setBounds(fX, dmY, fW, dmH);
        fifthsBtn.setAlpha(0.0f);
        {
            const auto ff = fifthsBtn.getBounds().toFloat();
            const bool fOpen = fifthsOverlay.isVisible();
            g.setColour(fOpen ? juce::Colour(0xff14161f) : juce::Colour(0xff07080b));
            g.fillRoundedRectangle(ff, 5.0f);
            drawThemeBorder(ff, 5.0f, fOpen ? 1.0f : 0.65f);
            g.setColour(fOpen ? juce::Colour(0xffffffff) : juce::Colour(0xffc0c6d6));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText("5ths", fifthsBtn.getBounds(), juce::Justification::centred, false);
        }

        const int sndIdx = static_cast<int>(std::round(audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::auditionSound)->load(std::memory_order_relaxed)));
        const juce::String sndName = DetectorParameters::getAuditionSoundNames()[juce::jlimit(0, 3, sndIdx)];
        const int sBtnW = static_cast<int>(64.0f * s);
        const int sBtnX = fX - sBtnW - 8;
        soundBtn.setBounds(sBtnX, dmY, sBtnW, dmH);
        soundBtn.setAlpha(0.0f);
        {
            const auto sf = soundBtn.getBounds().toFloat();
            g.setColour(juce::Colour(0xff07080b));
            g.fillRoundedRectangle(sf, 5.0f);
            drawThemeBorder(sf, 5.0f, 0.65f);
            g.setColour(juce::Colour(0xffc8cedc));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText(sndName, soundBtn.getBounds(), juce::Justification::centred, false);
        }

        const int srW = static_cast<int>(56.0f * s);
        const int srX = sBtnX - srW - 8;
        searchBtn.setBounds(srX, dmY, srW, dmH);
        searchBtn.setAlpha(0.0f);
        {
            const auto srf = searchBtn.getBounds().toFloat();
            const bool srOpen = searchOverlay.isVisible();
            g.setColour(srOpen ? juce::Colour(0xff14161f) : juce::Colour(0xff07080b));
            g.fillRoundedRectangle(srf, 5.0f);
            drawThemeBorder(srf, 5.0f, srOpen ? 1.0f : 0.65f);
            g.setColour(srOpen ? juce::Colour(0xffffffff) : juce::Colour(0xffc0c6d6));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText("Search", searchBtn.getBounds(), juce::Justification::centred, false);
        }

        const bool isLic = audioProcessor.isUnlockedAndVerified();
        const int lcW = static_cast<int>(64.0f * s);
        const int lcX = srX - lcW - 8;
        licenseBtn.setBounds(lcX, dmY, lcW, dmH);
        licenseBtn.setAlpha(0.0f);
        {
            const auto lcf = licenseBtn.getBounds().toFloat();
            g.setColour(juce::Colour(0xff07080b));
            g.fillRoundedRectangle(lcf, 5.0f);
            drawThemeBorder(lcf, 5.0f, isLic ? 0.90f : 0.78f);
            g.setColour(isLic ? juce::Colour(0xff00f0ff) : juce::Colour(0xffe4e8f2));
            g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
            g.drawText(isLic ? "PRO" : "ACTIVATE", licenseBtn.getBounds(), juce::Justification::centred, false);
        }

        g.setColour(juce::Colour(0xff07080b));
        g.fillRoundedRectangle(df, 5.0f);
        drawThemeBorder(df, 5.0f, hasChords ? 0.95f : 0.60f);

        const juce::Colour dmCol = hasChords ? juce::Colour(0xfff0f4ff) : juce::Colour(0xff9aa0b0);
        g.setColour(dmCol);
        for (int row = 0; row < 2; ++row)
            for (int col = 0; col < 2; ++col)
                g.fillEllipse(df.getX() + 9.0f + col * 3.5f, df.getCentreY() - 3.2f + row * 3.8f, 2.2f, 2.2f);
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText("DRAG MIDI", dragMidiBounds.withTrimmedLeft(14), juce::Justification::centred, false);
    }
    {
        const auto ib = infoBtn.getBounds().toFloat();
        const float ix = ib.getCentreX(), iy = ib.getCentreY();
        juce::ColourGradient iGrad(juce::Colour(0xff00f0ff), ix - 7.5f, iy,
                                   juce::Colour(0xffff2ed1), ix + 7.5f, iy, false);
        iGrad.addColour(0.5, juce::Colour(0xff8b3dff));
        g.setGradientFill(iGrad);
        g.drawEllipse(ix - 7.5f, iy - 7.5f, 15.0f, 15.0f, 1.3f);
        g.setColour(infoBtn.isMouseOver() ? juce::Colour(0xffffffff) : juce::Colour(0xffd0d6e4));
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("i", ib, juce::Justification::centred, false);
    }

    // 4. Scale Chords Palette + Detected Chords + Ranked Scales Strip & Scale/Notes Info Bar
    drawScaleChordsStrip(g);
    drawChordsAndRankedStrip(g);
    drawScaleAndNotesBar(g, bounds);

    // Theme-matched BIND, WHITE KEYS & VOICE LEAD pill buttons
    auto drawBottomPill = [&](const juce::Rectangle<float>& rb, const juce::String& label, bool active, juce::Colour accent)
    {
        g.setColour(active ? accent.withAlpha(0.16f) : juce::Colour(0xff0c0c0c));
        g.fillRoundedRectangle(rb, rb.getHeight() * 0.5f);
        g.setColour(active ? accent : juce::Colour(0xff282828));
        g.drawRoundedRectangle(rb.reduced(0.5f), rb.getHeight() * 0.5f, 1.0f);
        g.setColour(active ? juce::Colour(0xffffffff) : juce::Colour(0xff8e8e8e));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle(active ? "Bold" : "Regular")));
        g.drawText(label, rb, juce::Justification::centred, false);
    };
    drawBottomPill(bindBtn.getBounds().toFloat(), "Bind", isBindOn, juce::Colour(0xff72d5e8));
    drawBottomPill(whiteKeysBtn.getBounds().toFloat(), "White Keys", isWhiteKeysOn, juce::Colour(0xffb185db));
    drawBottomPill(voiceLeadBtn.getBounds().toFloat(), "Voice Lead", isVoiceLeadOn, juce::Colour(0xffd97ea8));

    // 5. Bottom-Left History & Bottom-Right Settings Recessed Matte-Black Sockets
    {
        const auto hb = historyBtn.getBounds().toFloat();
        const float hcx = hb.getCentreX(), hcy = hb.getCentreY();
        g.setColour(juce::Colour(0xff040507));
        g.fillEllipse(hb.expanded(2.0f));
        g.setColour(juce::Colour(0xff1e222e));
        g.drawEllipse(hb.expanded(2.0f), 1.4f);

        g.setColour(juce::Colour(0xff0a0b10));
        g.fillEllipse(hb);
        g.setColour(historyBtn.isMouseOver() ? juce::Colour(0xff72d5e8) : juce::Colour(0xff2c3142));
        g.drawEllipse(hb.reduced(0.8f), 1.1f);
        g.setColour(historyBtn.isMouseOver() ? juce::Colour(0xffffffff) : juce::Colour(0xffb4b8c4));
        g.drawEllipse(hcx - 5.0f, hcy - 5.0f, 10.0f, 10.0f, 1.2f);
        g.drawLine(hcx, hcy, hcx, hcy - 3.0f, 1.2f);
        g.drawLine(hcx, hcy, hcx + 2.4f, hcy + 1.2f, 1.2f);

        g.setColour(juce::Colour(0xff8e93a4));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText("HISTORY", static_cast<int>(hb.getRight() + 9.0f), static_cast<int>(hb.getY()),
                   60, static_cast<int>(hb.getHeight()), juce::Justification::centredLeft, false);
    }
    {
        const auto sb = settingsBtn.getBounds().toFloat();
        const float sx = sb.getCentreX(), sy = sb.getCentreY();
        g.setColour(juce::Colour(0xff040507));
        g.fillEllipse(sb.expanded(2.0f));
        g.setColour(juce::Colour(0xff1e222e));
        g.drawEllipse(sb.expanded(2.0f), 1.4f);

        g.setColour(juce::Colour(0xff0a0b10));
        g.fillEllipse(sb);
        g.setColour(settingsBtn.isMouseOver() ? juce::Colour(0xffd97ea8) : juce::Colour(0xff2c3142));
        g.drawEllipse(sb.reduced(0.8f), 1.1f);

        g.setColour(settingsBtn.isMouseOver() ? juce::Colour(0xffffffff) : juce::Colour(0xffb4b8c4));
        for (int i = 0; i < 8; ++i)
        {
            const float a = static_cast<float>(i) * juce::MathConstants<float>::twoPi / 8.0f;
            g.drawLine(sx + std::cos(a) * 3.6f, sy + std::sin(a) * 3.6f,
                       sx + std::cos(a) * 5.6f, sy + std::sin(a) * 5.6f, 1.4f);
        }
        g.drawEllipse(sx - 3.6f, sy - 3.6f, 7.2f, 7.2f, 1.2f);

        g.setColour(juce::Colour(0xff6f7380));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText("v1.0.0", static_cast<int>(sb.getX() - 52.0f), static_cast<int>(sb.getY()),
                   44, static_cast<int>(sb.getHeight()), juce::Justification::centredRight, false);
    }
    {
        const auto pb = powerBtn.getBounds().toFloat();
        const float px = pb.getCentreX(), py = pb.getCentreY();
        const juce::Colour pCol = isPoweredOn ? juce::Colour(0xff72d5e8) : juce::Colour(0xff5a5e6c);

        g.setColour(juce::Colour(0xff040507));
        g.fillEllipse(pb.expanded(2.0f));
        g.setColour(juce::Colour(0xff1e222e));
        g.drawEllipse(pb.expanded(2.0f), 1.4f);

        if (isPoweredOn)
        {
            g.setColour(juce::Colour(0x1c72d5e8));
            g.fillEllipse(pb.expanded(1.0f));
        }
        g.setColour(juce::Colour(0xff0a0b10));
        g.fillEllipse(pb);
        g.setColour(powerBtn.isMouseOver() ? juce::Colour(0xffffffff) : (isPoweredOn ? pCol : juce::Colour(0xff2c3142)));
        g.drawEllipse(pb.reduced(0.8f), 1.1f);

        g.setColour(powerBtn.isMouseOver() ? juce::Colour(0xffffffff) : pCol);
        juce::Path pArc;
        pArc.addCentredArc(px, py, 5.0f, 5.0f, 0.0f, 0.55f, juce::MathConstants<float>::twoPi - 0.55f, true);
        g.strokePath(pArc, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine(px, py - 6.2f, px, py - 1.5f, 1.5f);
    }

    // 6. Drag-and-Drop Overlay
    if (isFileDragHover)
    {
        g.setColour(juce::Colour(0x77000000));
        g.fillAll();
        g.setColour(juce::Colour(0xff72d5e8));
        g.drawRoundedRectangle(bounds.reduced(8.0f), 10.0f, 2.0f);
        g.setColour(juce::Colour(0xffffffff));
        g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
        g.drawText("Drop Audio File (WAV / MP3 / AIFF) to Analyze", bounds, juce::Justification::centred, false);
    }
}

void DetectorAudioProcessorEditor::drawViceCityWings(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    const float w = area.getWidth();
    const float s = juce::jlimit(0.85f, 1.45f, w / 880.0f);
    const float railEdge = 18.0f * s + 10.0f;
    const auto kb = centerKeyTriggerBtn.getBounds().toFloat();
    const float cx = kb.getCentreX();
    const float midY = kb.getCentreY();
    const float outerR = kb.getWidth() * 0.5f + 14.0f * s;

    // Gentle aerodynamic lift when audio is active
    const float lift = (isPoweredOn && isAudioActive)
                           ? std::sin(scanPhase * juce::MathConstants<float>::twoPi) * (4.0f * s + smoothedLevel * 4.0f * s)
                           : 0.0f;

    for (int side = -1; side <= 1; side += 2)
    {
        const float dir = static_cast<float>(side);
        const float attachX = cx + dir * (outerR - 4.0f * s);
        const float tipX    = (side < 0) ? railEdge : (w - railEdge);
        const float wingW   = std::abs(tipX - attachX);

        // Draw 3 overlapping, sculpted 3D wing feather-plates (bottom -> middle -> top)
        for (int tier = 2; tier >= 0; --tier)
        {
            const float tScale  = 1.0f - static_cast<float>(tier) * 0.14f;
            const float yDrop   = static_cast<float>(tier) * 14.0f * s;
            const float tipCurX = attachX + dir * (wingW * tScale);
            const float topY0   = midY - outerR * (0.42f - static_cast<float>(tier) * 0.12f);
            const float tipY    = midY - outerR * (1.00f - static_cast<float>(tier) * 0.36f) + yDrop - lift * (1.3f - static_cast<float>(tier) * 0.25f);
            const float botY0   = midY + outerR * (0.36f - static_cast<float>(tier) * 0.04f) + yDrop * 0.45f;
            const float botTipY = tipY + (36.0f - static_cast<float>(tier) * 6.0f) * s;

            juce::Path plate;
            plate.startNewSubPath(attachX, topY0);
            plate.cubicTo(attachX + dir * wingW * 0.35f * tScale, topY0 - 8.0f * s - lift * 0.5f,
                          attachX + dir * wingW * 0.72f * tScale, tipY + 12.0f * s,
                          tipCurX, tipY);
            plate.lineTo(tipCurX - dir * 10.0f * s, botTipY);
            plate.cubicTo(attachX + dir * wingW * 0.65f * tScale, botTipY + 10.0f * s,
                          attachX + dir * wingW * 0.30f * tScale, botY0 + 4.0f * s,
                          attachX, botY0);
            plate.closeSubPath();

            // 3D Ambient Drop Shadow under each feather-plate
            g.setColour(juce::Colour(0xb0000000));
            g.fillPath(plate, juce::AffineTransform::translation(0.0f, 4.5f * s));

            // Rich Full-Rainbow Soft-Aurora Wing Body (all colors visible!)
            const juce::Colour cIn  = softAuroraAt((side < 0 ? 0.02f : 0.50f) + static_cast<float>(tier) * 0.14f + (isAudioActive ? scanPhase * 0.25f : 0.0f));
            const juce::Colour cMid = softAuroraAt((side < 0 ? 0.22f : 0.70f) + static_cast<float>(tier) * 0.14f + (isAudioActive ? scanPhase * 0.25f : 0.0f));
            const juce::Colour cOut = softAuroraAt((side < 0 ? 0.42f : 0.90f) + static_cast<float>(tier) * 0.14f + (isAudioActive ? scanPhase * 0.25f : 0.0f));

            const float bodyAlpha = isPoweredOn ? (isAudioActive ? (0.34f - tier * 0.05f) : (0.20f - tier * 0.03f)) : 0.06f;
            juce::ColourGradient pGrad(cIn.interpolatedWith(juce::Colour(0xff151515), 0.55f).withAlpha(0.95f), attachX, midY,
                                       cOut.interpolatedWith(juce::Colour(0xff0c0c0c), 0.45f).withAlpha(0.95f), tipCurX, tipY, false);
            pGrad.addColour(0.5, cMid.interpolatedWith(juce::Colour(0xff191919), 0.48f).withAlpha(0.95f));
            g.setGradientFill(pGrad);
            g.fillPath(plate);

            // Vibrant Soft-Aurora Rainbow Rim Glow
            juce::ColourGradient rimG(cIn.withAlpha(isPoweredOn ? (bodyAlpha + 0.45f) : 0.10f), attachX, midY,
                                      cOut.withAlpha(isPoweredOn ? (bodyAlpha + 0.50f) : 0.10f), tipCurX, tipY, false);
            rimG.addColour(0.5, cMid.withAlpha(isPoweredOn ? (bodyAlpha + 0.48f) : 0.10f));
            g.setGradientFill(rimG);
            g.strokePath(plate, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Curved 3D Attachment Collar Bracket hugging the outer circle
        const float colA0 = (side < 0) ? (juce::MathConstants<float>::pi - 0.52f) : -0.52f;
        const float colA1 = (side < 0) ? (juce::MathConstants<float>::pi + 0.52f) :  0.52f;
        juce::Path collar;
        collar.addCentredArc(cx, midY, outerR + 3.0f * s, outerR + 3.0f * s, 0.0f, colA0, colA1, true);
        g.setColour(juce::Colour(0xc0000000));
        g.strokePath(collar, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xcceef2fa));
        g.strokePath(collar, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void DetectorAudioProcessorEditor::drawCenterKeyRing(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    const float s = juce::jlimit(0.85f, 1.45f, area.getWidth() / 880.0f);
    const auto kb = centerKeyTriggerBtn.getBounds().toFloat();
    const float cx = kb.getCentreX();
    const float cy = kb.getCentreY();
    const float r = kb.getWidth() * 0.5f;
    const bool hover = centerKeyTriggerBtn.isMouseOver();

    const float arcR = r + 5.0f * s;

    // 1. Crisp Razor-Sharp Split Half-Arcs with Subtle Slow Audio-Reactive Visualizer (NO blurry halo)
    // JUCE angle convention: 0 = 12 o'clock (top), +pi/2 = 3 o'clock (right), +pi = 6 o'clock (bottom), -pi/2 = 9 o'clock (left)
    {
        const float energy = isPoweredOn ? juce::jlimit(0.0f, 1.0f, smoothedLevel) : 0.0f;
        const float strokeW = (2.8f + energy * 0.9f) * s;

        auto buildReactiveArc = [&](float aStart, float aEnd, float baseR, float phaseDir)
        {
            juce::Path p;
            constexpr int kPts = 32;
            for (int i = 0; i <= kPts; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(kPts);
                const float a = aStart + (aEnd - aStart) * t;
                // Smooth window tapers to 0 at arc ends so left/right gaps stay razor-aligned
                const float win = std::sin(t * juce::MathConstants<float>::pi);
                const float wave = std::sin(t * juce::MathConstants<float>::twoPi * 2.0f + railWavePhase * phaseDir);
                const float disp = energy * win * (2.2f + 2.4f * wave) * s;
                const float rr = baseR + disp;
                // Convert JUCE clock-angle (0 = top) to Cartesian
                const float px = cx + std::sin(a) * rr;
                const float py = cy - std::cos(a) * rr;
                if (i == 0) p.startNewSubPath(px, py);
                else        p.lineTo(px, py);
            }
            return p;
        };

        const juce::Path topArc = buildReactiveArc(-1.32f, 1.32f, arcR,  1.0f);
        const juce::Path botArc = buildReactiveArc( 1.82f, 4.46f, arcR, -1.0f);

        const float coreAlpha = isPoweredOn ? (isAudioActive || isCapturing || hover ? 1.0f : 0.92f) : 0.22f;

        // Top Arc: Bright Cyan (#00f0ff) -> Electric Blue (#2d7eff) -> Vivid Violet (#8b3dff)
        juce::ColourGradient topGrad(juce::Colour(0xff00f0ff), cx - arcR, cy - arcR * 0.25f,
                                     juce::Colour(0xff8b3dff), cx + arcR, cy - arcR * 0.25f, false);
        topGrad.addColour(0.45, juce::Colour(0xff2d7eff));

        // Bottom Arc: Bright Cyan (#00f0ff) -> Electric Blue (#3b82f6) -> Violet (#8b3dff) -> Hot Magenta (#ff2ed1)
        juce::ColourGradient botGrad(juce::Colour(0xff00f0ff), cx - arcR, cy + arcR * 0.25f,
                                     juce::Colour(0xffff2ed1), cx + arcR, cy + arcR * 0.25f, false);
        botGrad.addColour(0.35, juce::Colour(0xff3b82f6));
        botGrad.addColour(0.70, juce::Colour(0xff8b3dff));

        // Crisp core arcs only (zero blurry outer strokes)
        g.setGradientFill(topGrad);
        g.setOpacity(coreAlpha);
        g.strokePath(topArc, juce::PathStrokeType(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        g.setGradientFill(botGrad);
        g.setOpacity(coreAlpha);
        g.strokePath(botArc, juce::PathStrokeType(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        // Subtle inner harmonic filament when audio is playing (ultra-thin 1.1px, slow & clean)
        if (energy > 0.02f)
        {
            const juce::Path topInner = buildReactiveArc(-1.24f, 1.24f, arcR - 5.5f * s, -0.7f);
            const juce::Path botInner = buildReactiveArc( 1.90f, 4.38f, arcR - 5.5f * s,  0.7f);

            g.setGradientFill(topGrad);
            g.setOpacity(0.32f * energy);
            g.strokePath(topInner, juce::PathStrokeType(1.1f * s, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

            g.setGradientFill(botGrad);
            g.setOpacity(0.32f * energy);
            g.strokePath(botInner, juce::PathStrokeType(1.1f * s, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        }

        g.setOpacity(1.0f);
    }

    // 2. Centered White "Detector" Script Logo right in the middle gap (just like the icon)
    if (detectorScriptLogo.isValid())
    {
        const float logoW = arcR * 1.76f;
        const float logoH = arcR * 0.58f;
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(isPoweredOn ? 0.98f : 0.30f);
        g.drawImageWithin(detectorScriptLogo,
                          static_cast<int>(cx - logoW * 0.5f),
                          static_cast<int>(cy - logoH * 0.5f),
                          static_cast<int>(logoW),
                          static_cast<int>(logoH),
                          juce::RectanglePlacement::centred);
        g.setOpacity(1.0f);
    }

    // 3. Thin Ice-White Scale / Single-Note / READY Readout directly above the Power Button
    const bool unlocked = audioProcessor.isUnlockedAndVerified();
    auto formatMidiNoteName = [](int m) -> juce::String
    {
        const auto& names = DetectorParameters::getNoteNames();
        return names[m % 12] + juce::String((m / 12) - 1);
    };

    juce::String scaleLine = !unlocked ? "LOCKED - ACTIVATE"
                                       : (isPoweredOn ? (isAudioActive ? "LISTENING..." : "READY") : "BYPASSED");
    if (unlocked && isPoweredOn)
    {
        if (displayRoot >= 0 && displayRoot < 12)
        {
            scaleLine = DetectorParameters::getNoteNames()[displayRoot] + " " + scaleTypeToString(displayScale).toUpperCase();
            if (displaySingleMidiNote >= 24 && displaySingleMidiNote <= 108)
                scaleLine += "  |  " + formatMidiNoteName(displaySingleMidiNote);
        }
        else if (displaySingleMidiNote >= 24 && displaySingleMidiNote <= 108)
        {
            scaleLine = "NOTE: " + formatMidiNoteName(displaySingleMidiNote);
        }
    }

    relativeScaleChipRect = {};
    const int pbTop = powerBtn.getY();
    const bool hasKey = (unlocked && isPoweredOn && displayRoot >= 0 && displayRoot < 12);
    const int labelH = static_cast<int>(20.0f * s);
    const int labelY = hasKey ? (pbTop - labelH - static_cast<int>(24.0f * s))
                              : (pbTop - labelH - static_cast<int>(10.0f * s));
    const int labelW = static_cast<int>(280.0f * s);
    const auto labelRect = juce::Rectangle<float>(cx - labelW * 0.5f, static_cast<float>(labelY),
                                                  static_cast<float>(labelW), static_cast<float>(labelH));

    g.setFont(juce::Font(juce::FontOptions((unlocked ? 14.5f : 13.0f) * s).withStyle("Regular")));
    if (!unlocked)
        g.setColour(juce::Colour(0xffff66a8));
    else
        g.setColour(juce::Colour(isPoweredOn ? 0xfff2f7ff : 0xff5a5e6c));
    g.drawText(scaleLine, labelRect.toNearestInt(), juce::Justification::centred, true);

    // Clickable Relative Scale Chip directly below the detected Scale (e.g. "REL: B MINOR")
    if (hasKey)
    {
        const auto rel = computeRelativeScale(displayRoot, displayScale);
        if (rel.first >= 0 && rel.first < 12)
        {
            const juce::String relTxt = "REL: " + DetectorParameters::getNoteNames()[rel.first]
                                      + " " + scaleTypeToString(rel.second).toUpperCase();
            const int chipW = juce::jlimit(96, 170, static_cast<int>(relTxt.length() * 6.5f * s + 18.0f));
            const int chipH = static_cast<int>(17.0f * s);
            const int chipY = pbTop - chipH - static_cast<int>(5.0f * s);
            relativeScaleChipRect = juce::Rectangle<int>(static_cast<int>(cx) - chipW / 2, chipY, chipW, chipH);
            const auto cf = relativeScaleChipRect.toFloat();

            g.setColour(juce::Colour(0xff07080b));
            g.fillRoundedRectangle(cf, 5.0f);
            juce::ColourGradient cbGrad(juce::Colour(0xaa00f0ff), cf.getX(), cf.getCentreY(),
                                        juce::Colour(0xaaff2ed1), cf.getRight(), cf.getCentreY(), false);
            cbGrad.addColour(0.5, juce::Colour(0xaa8b3dff));
            g.setGradientFill(cbGrad);
            g.drawRoundedRectangle(cf, 5.0f, 0.9f);

            g.setColour(juce::Colour(0xffcbd5f0));
            g.setFont(juce::Font(juce::FontOptions(9.5f * s).withStyle("Regular")));
            g.drawText(relTxt, relativeScaleChipRect, juce::Justification::centred, true);
        }
    }
}

void DetectorAudioProcessorEditor::drawScaleAndNotesBar(juce::Graphics& g, const juce::Rectangle<float>& /*area*/)
{
    if (scaleBarBounds.isEmpty())
        return;

    const auto b = scaleBarBounds.toFloat();
    g.setColour(juce::Colour(0xff07080b));
    g.fillRoundedRectangle(b, 7.0f);
    {
        juce::ColourGradient sbGrad(juce::Colour(0x9900f0ff), b.getX(), b.getCentreY(),
                                    juce::Colour(0x99ff2ed1), b.getRight(), b.getCentreY(), false);
        sbGrad.addColour(0.35, juce::Colour(0x992d7eff));
        sbGrad.addColour(0.70, juce::Colour(0x998b3dff));
        g.setGradientFill(sbGrad);
        g.drawRoundedRectangle(b, 7.0f, 1.0f);
    }

    if (displayRoot < 0 || displayRoot >= 12)
    {
        g.setColour(juce::Colour(0xff787e90));
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("PLAY AUDIO OR DROP A FILE TO VIEW ACTIVE SCALE & NOTES", b, juce::Justification::centred, false);
        return;
    }

    const auto& noteNames = DetectorParameters::getNoteNames();
    const juce::String scaleName = noteNames[displayRoot] + " " + scaleTypeToString(displayScale);
    const juce::Colour keyAccent = scaleAccentColour(displayRoot, displayScale);

    const auto mask = buildScaleNoteMask(displayRoot, displayScale);
    juce::String notesStr;
    for (int offset = 0; offset < 12; ++offset)
    {
        const int pc = (displayRoot + offset) % 12;
        if (mask[static_cast<size_t>(pc)])
        {
            if (notesStr.isNotEmpty())
                notesStr += "   ";
            notesStr += noteNames[pc];
        }
    }

    const auto relScale = computeRelativeScale(displayRoot, displayScale);
    juce::String scaleLabel = "SCALE:  " + scaleName.toUpperCase();
    if (relScale.first >= 0 && relScale.first < 12)
        scaleLabel += "   |   REL: " + noteNames[relScale.first] + " " + scaleTypeToString(relScale.second).toUpperCase();

    const float cents = audioProcessor.getTelemetry().tuningOffsetCents.load(std::memory_order_relaxed);
    if (std::abs(cents) >= 4.0f)
    {
        const int cInt = static_cast<int>(std::round(cents));
        const int hzEst = static_cast<int>(std::round(440.0 * std::pow(2.0, static_cast<double>(cents) / 1200.0)));
        scaleLabel += "   |   " + juce::String(cInt > 0 ? "+" : "") + juce::String(cInt) + "c (" + juce::String(hzEst) + "Hz)";
    }

    if (displaySingleMidiNote >= 24 && displaySingleMidiNote <= 108)
    {
        const float nCents = audioProcessor.getTelemetry().detectedSingleNoteCents.load(std::memory_order_relaxed);
        const int ncInt = static_cast<int>(std::round(nCents));
        scaleLabel += "   |   NOTE: " + noteNames[displaySingleMidiNote % 12] + juce::String((displaySingleMidiNote / 12) - 1)
                    + " (" + juce::String(ncInt >= 0 ? "+" : "") + juce::String(ncInt) + "c)";
    }

    g.setColour(keyAccent);
    if (scriptTypeface != nullptr)
        g.setFont(juce::Font(juce::FontOptions(scriptTypeface).withHeight(13.0f)).boldened());
    else
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));

    // Signal status micro-dot inside Scale/Notes bar
    g.setColour(isAudioActive ? juce::Colour(0xff38f5b2) : juce::Colour(0xff454954));
    g.fillEllipse(b.getX() + 12.0f, b.getCentreY() - 3.0f, 6.0f, 6.0f);

    g.setColour(keyAccent);
    g.drawText(scaleLabel,
               static_cast<int>(b.getX() + 24.0f), static_cast<int>(b.getY()),
               370, static_cast<int>(b.getHeight()), juce::Justification::centredLeft, true);

    const int confInt = static_cast<int>(std::round(audioProcessor.getTelemetry().confidencePercent.load(std::memory_order_relaxed)));
    g.setColour(juce::Colour(0xff8e94a4));
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText("CONF " + juce::String(confInt) + "%",
               static_cast<int>(b.getRight() - 78.0f), static_cast<int>(b.getY()),
               66, static_cast<int>(b.getHeight()), juce::Justification::centredRight, false);

    g.setColour(juce::Colour(0xffe2e6f0));
    if (scriptTypeface != nullptr)
        g.setFont(juce::Font(juce::FontOptions(scriptTypeface).withHeight(12.5f)).boldened());
    else
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
    g.drawText("NOTES:   " + notesStr,
               static_cast<int>(b.getX() + 400.0f), static_cast<int>(b.getY()),
               static_cast<int>(b.getWidth() - 486.0f), static_cast<int>(b.getHeight()),
               juce::Justification::centredRight, true);
}

void DetectorAudioProcessorEditor::drawScaleChordsStrip(juce::Graphics& g)
{
    for (auto& r : scaleChordSlotRects) r = {};
    currentDiatonicCount = 0;

    if (scaleChordsStripBounds.isEmpty())
        return;

    const auto& noteNames = DetectorParameters::getNoteNames();
    const int bX = scaleChordsStripBounds.getX();
    const int bY = scaleChordsStripBounds.getY();
    const int bH = scaleChordsStripBounds.getHeight();
    const int bW = scaleChordsStripBounds.getWidth();

    int curX = bX;
    g.setColour(showRelativeChords ? juce::Colour(0xff00f0ff) : juce::Colour(0xff7a8090));
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText(showRelativeChords ? "REL CHORDS" : "SCALE CHORDS", curX, bY, 84, bH, juce::Justification::centredLeft, false);
    curX += 88;

    static constexpr const char* kVarNames[5] = { "Triad", "7th", "9th", "1st Inv", "2nd Inv" };
    const int varW = 68;
    const int relW = 36;
    const auto varRect = juce::Rectangle<int>(bX + bW - varW, bY + 3, varW, bH - 6);
    const auto relRect = juce::Rectangle<int>(varRect.getX() - relW - 6, bY + 3, relW, bH - 6);

    relativeModeBtn.setBounds(relRect);
    relativeModeBtn.setAlpha(0.0f);
    g.setColour(showRelativeChords ? juce::Colour(0xff14161f) : juce::Colour(0xff07080b));
    g.fillRoundedRectangle(relRect.toFloat(), 5.0f);
    {
        const auto rf = relRect.toFloat();
        const float rAlpha = showRelativeChords ? 1.0f : 0.65f;
        juce::ColourGradient rbGrad(juce::Colour(0xff00f0ff).withAlpha(rAlpha), rf.getX(), rf.getCentreY(),
                                    juce::Colour(0xffff2ed1).withAlpha(rAlpha), rf.getRight(), rf.getCentreY(), false);
        rbGrad.addColour(0.35, juce::Colour(0xff2d7eff).withAlpha(rAlpha));
        rbGrad.addColour(0.70, juce::Colour(0xff8b3dff).withAlpha(rAlpha));
        g.setGradientFill(rbGrad);
        g.drawRoundedRectangle(rf, 5.0f, 1.0f);
    }
    g.setColour(showRelativeChords ? juce::Colour(0xff00f0ff) : juce::Colour(0xffc0c6d6));
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText("Rel", relRect, juce::Justification::centred, false);

    variationBtn.setBounds(varRect);
    variationBtn.setAlpha(0.0f);
    g.setColour(chordVariationMode > 0 ? juce::Colour(0xff14161f) : juce::Colour(0xff07080b));
    g.fillRoundedRectangle(varRect.toFloat(), 5.0f);
    {
        const auto vf = varRect.toFloat();
        const float vAlpha = (chordVariationMode > 0) ? 0.95f : 0.65f;
        juce::ColourGradient vbGrad(juce::Colour(0xff00f0ff).withAlpha(vAlpha), vf.getX(), vf.getCentreY(),
                                    juce::Colour(0xffff2ed1).withAlpha(vAlpha), vf.getRight(), vf.getCentreY(), false);
        vbGrad.addColour(0.35, juce::Colour(0xff2d7eff).withAlpha(vAlpha));
        vbGrad.addColour(0.70, juce::Colour(0xff8b3dff).withAlpha(vAlpha));
        g.setGradientFill(vbGrad);
        g.drawRoundedRectangle(vf, 5.0f, 1.0f);
    }
    g.setColour(chordVariationMode > 0 ? juce::Colour(0xffffffff) : juce::Colour(0xffc0c6d6));
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText(kVarNames[juce::jlimit(0, 4, chordVariationMode)], varRect, juce::Justification::centred, false);

    if (displayRoot < 0 || displayRoot >= 12)
    {
        g.setColour(juce::Colour(0xff525666));
        g.setFont(juce::Font(juce::FontOptions(10.0f)));
        g.drawText("Detect a key to unlock its 7 compatible scale & relative chords (click to hear, drag to DAW)",
                   curX, bY, bW - 88 - varW - relW - 18, bH, juce::Justification::centredLeft, false);
        return;
    }

    const auto chords = showRelativeChords
                            ? buildRelativeScaleChords(displayRoot, displayScale, chordVariationMode)
                            : buildDiatonicScaleChords(displayRoot, displayScale, chordVariationMode);
    currentDiatonicCount = static_cast<int>(std::min<size_t>(7, chords.size()));
    const int availW = (relRect.getX() - 10) - curX;
    const int pillW = std::min(90, std::max(54, (availW - 6 * 9) / std::max(1, currentDiatonicCount)));

    for (int i = 0; i < currentDiatonicCount; ++i)
    {
        currentDiatonicChords[static_cast<size_t>(i)] = chords[static_cast<size_t>(i)];
        const auto& ch = chords[static_cast<size_t>(i)];
        const juce::String name = formatChordName(ch.rootNote, ch.quality, ch.bassNote, noteNames);
        const auto rect = juce::Rectangle<int>(curX, bY, pillW, bH);
        scaleChordSlotRects[static_cast<size_t>(i)] = rect;

        g.setColour(i == 0 ? juce::Colour(0x1ecbd0dc) : juce::Colour(0xff0f0f0f));
        g.fillRoundedRectangle(rect.toFloat(), 5.5f);
        g.setColour(i == 0 ? juce::Colour(0x68cbd0dc) : juce::Colour(0x28eeeeee));
        g.drawRoundedRectangle(rect.toFloat(), 5.5f, 1.0f);
        g.setColour(juce::Colour(0x14ffffff));
        g.drawHorizontalLine(rect.getY() + 1, static_cast<float>(rect.getX() + 4), static_cast<float>(rect.getRight() - 4));

        g.setColour(i == 0 ? juce::Colour(0xffffffff) : juce::Colour(0xffcfd4e2));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(name, rect.getX() + 2, rect.getY() + 3, rect.getWidth() - 4, 13, juce::Justification::centred, true);

        g.setColour(i == 0 ? juce::Colour(0xffc0c6d4) : juce::Colour(0xff727888));
        g.setFont(juce::Font(juce::FontOptions(8.5f)));
        g.drawText(ch.roman, rect.getX() + 2, rect.getY() + 15, rect.getWidth() - 4, 10, juce::Justification::centred, false);

        curX += pillW + 9;
    }
}

void DetectorAudioProcessorEditor::drawChordsAndRankedStrip(juce::Graphics& g)
{
    for (auto& r : chordSlotRects) r = {};
    for (auto& r : rankedScaleRects) r = {};

    if (chordsStripBounds.isEmpty())
        return;

    const auto& tel = audioProcessor.getTelemetry();
    const auto& noteNames = DetectorParameters::getNoteNames();
    const int bX = chordsStripBounds.getX();
    const int bY = chordsStripBounds.getY();
    const int bH = chordsStripBounds.getHeight();
    const int bW = chordsStripBounds.getWidth();

    // Left Half: Sequential Detected Chords (with Roman numerals & slash bass) + Full Timeline pill
    int curX = bX;
    g.setColour(juce::Colour(0xff787e90));
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("CHORDS", curX, bY, 50, bH, juce::Justification::centredLeft, false);
    curX += 52;

    int rnScaleRoot = displayParentRoot >= 0 ? displayParentRoot : displayRoot;
    const int totalChords = std::min(DetectorTelemetry::kMaxChordSlots, tel.chordCount.load(std::memory_order_relaxed));
    const int cCount = std::min(6, totalChords);
    for (int i = 0; i < cCount; ++i)
    {
        const int rNote = tel.chordHistory[static_cast<size_t>(i)].rootNote.load(std::memory_order_relaxed);
        const int q     = tel.chordHistory[static_cast<size_t>(i)].quality.load(std::memory_order_relaxed);
        const int bNote = tel.chordHistory[static_cast<size_t>(i)].bassNote.load(std::memory_order_relaxed);
        if (rNote < 0 || rNote >= 12) continue;

        const juce::String name = formatChordName(rNote, q, bNote, noteNames);
        const juce::String rn   = toRomanNumeral(rNote, q, rnScaleRoot);
        const int pillW = std::max(44, static_cast<int>(name.length()) * 7 + 14);
        if (curX + pillW + 58 > bX + bW / 2)
            break;

        const auto rect = juce::Rectangle<int>(curX, bY, pillW, bH);
        const auto rf = rect.toFloat();
        chordSlotRects[static_cast<size_t>(i)] = rect;

        const bool isSel = selectedChords[static_cast<size_t>(i)];
        g.setColour(isSel ? juce::Colour(0x30d0d5e2) : (i == 0 ? juce::Colour(0x2272d5e8) : juce::Colour(0xff0f0f0f)));
        g.fillRoundedRectangle(rf, 5.0f);
        g.setColour(isSel ? juce::Colour(0xffd0d5e2) : (i == 0 ? juce::Colour(0x8872d5e8) : juce::Colour(0x28eeeeee)));
        g.drawRoundedRectangle(rf, 5.0f, isSel ? 1.4f : 1.0f);

        if (rn.isNotEmpty())
        {
            g.setColour(i == 0 ? juce::Colour(0xffffffff) : juce::Colour(0xffc0c5d4));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText(name, rect.getX(), rect.getY() + 2, rect.getWidth(), 13, juce::Justification::centred, false);

            g.setColour(i == 0 ? juce::Colour(0xff72d5e8) : juce::Colour(0xff727888));
            g.setFont(juce::Font(juce::FontOptions(8.5f)));
            g.drawText(rn, rect.getX(), rect.getY() + 14, rect.getWidth(), 10, juce::Justification::centred, false);
        }
        else
        {
            g.setColour(i == 0 ? juce::Colour(0xffffffff) : juce::Colour(0xffc0c5d4));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawText(name, rect, juce::Justification::centred, false);
        }

        curX += pillW + 6;
    }

    if (totalChords > 0)
    {
        const juce::String tlLabel = "ALL (" + juce::String(totalChords) + ")";
        const int tlW = 54;
        const auto tlRect = juce::Rectangle<int>(curX + 2, bY + 2, tlW, bH - 4);
        timelineBtn.setBounds(tlRect);
        timelineBtn.setAlpha(0.0f);
        timelineBtn.setVisible(true);

        const bool tlOpen = timelineOverlay.isVisible();
        g.setColour(tlOpen ? juce::Colour(0x28d97ea8) : juce::Colour(0xff101010));
        g.fillRoundedRectangle(tlRect.toFloat(), 5.0f);
        g.setColour(tlOpen ? juce::Colour(0xffd97ea8) : juce::Colour(0x38ffffff));
        g.drawRoundedRectangle(tlRect.toFloat(), 5.0f, 1.0f);
        g.setColour(tlOpen ? juce::Colour(0xffffffff) : juce::Colour(0xff9aa0b0));
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText(tlLabel, tlRect, juce::Justification::centred, false);
    }
    else
    {
        timelineBtn.setVisible(false);
    }

    // Right Half: Top 3 Ranked Compatible Scales with Note-Match (e.g. "C Min 7/7")
    int rightX = bX + bW;
    for (int i = 2; i >= 0; --i)
    {
        const int rNote = tel.topScales[static_cast<size_t>(i)].rootNote.load(std::memory_order_relaxed);
        const int sType = tel.topScales[static_cast<size_t>(i)].scaleType.load(std::memory_order_relaxed);
        const int mCnt  = tel.topScales[static_cast<size_t>(i)].matchedNotes.load(std::memory_order_relaxed);
        const int tCnt  = tel.topScales[static_cast<size_t>(i)].totalNotes.load(std::memory_order_relaxed);
        if (rNote < 0 || rNote >= 12) continue;

        juce::String label = noteNames[rNote] + " " + scaleTypeToString(sType);
        if (tCnt > 0)
            label += " (" + juce::String(mCnt) + "/" + juce::String(tCnt) + ")";

        const int pillW = std::min(152, static_cast<int>(label.length()) * 6 + 18);
        rightX -= pillW;
        if (rightX < bX + bW / 2 + 12)
            break;

        const auto rect = juce::Rectangle<int>(rightX, bY + 2, pillW, bH - 4);
        const auto rf = rect.toFloat();
        rankedScaleRects[static_cast<size_t>(i)] = rect;
        const bool isActive = (rNote == displayRoot && sType == displayScale);

        g.setColour(isActive ? juce::Colour(0x24d97ea8) : juce::Colour(0xff0d0d0d));
        g.fillRoundedRectangle(rf, 5.0f);
        g.setColour(isActive ? juce::Colour(0x90d97ea8) : juce::Colour(0x2aeeeeee));
        g.drawRoundedRectangle(rf, 5.0f, 1.0f);
        g.setColour(isActive ? juce::Colour(0xffffffff) : juce::Colour(0xffb4bac8));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle(isActive ? "Bold" : "Regular")));
        g.drawText(label, rect.reduced(4, 0), juce::Justification::centred, true);

        rightX -= 5;
    }
}

void DetectorAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    midiDragStarted = false;
    dragDiatonicIdx = -1;
    const auto pos = e.getPosition();

    // 1-Click Relative Scale Swap Chip below center Scale readout
    if (!relativeScaleChipRect.isEmpty() && relativeScaleChipRect.contains(pos) && displayRoot >= 0)
    {
        const auto rel = computeRelativeScale(displayRoot, displayScale);
        if (rel.first >= 0 && rel.first < 12)
        {
            audioProcessor.applySelectedScale(rel.first, rel.second);
            repaint();
        }
        return;
    }

    // Scale Chords Palette: left-click to audition (Shift+click adds to progression, right-click opens menu)
    for (int i = 0; i < currentDiatonicCount; ++i)
    {
        if (!scaleChordSlotRects[static_cast<size_t>(i)].isEmpty()
            && scaleChordSlotRects[static_cast<size_t>(i)].contains(pos))
        {
            const auto& ch = currentDiatonicChords[static_cast<size_t>(i)];
            if (e.mods.isShiftDown())
            {
                audioProcessor.getKeyEngine().pushCustomChord(ch.rootNote, ch.quality, ch.bassNote);
                audioProcessor.auditionChord(ch.rootNote, ch.quality, ch.bassNote);
                return;
            }
            if (e.mods.isPopupMenu())
            {
                juce::PopupMenu m;
                m.addItem("Add to Progression (DRAG MIDI)", [this, ch]()
                {
                    audioProcessor.getKeyEngine().pushCustomChord(ch.rootNote, ch.quality, ch.bassNote);
                });
                m.addItem("Audition Chord", [this, ch]()
                {
                    audioProcessor.auditionChord(ch.rootNote, ch.quality, ch.bassNote);
                });
                m.addSeparator();
                m.addItem("Cycle Variation (Triad / 7th / 9th / Inv)", [this]()
                {
                    chordVariationMode = (chordVariationMode + 1) % 5;
                    repaint();
                });
                m.showMenuAsync(juce::PopupMenu::Options());
                return;
            }
            dragDiatonicIdx = i;
            audioProcessor.auditionChord(ch.rootNote, ch.quality, ch.bassNote);
            return;
        }
    }

    // Audition / Select / Delete detected chord slot
    const auto& tel = audioProcessor.getTelemetry();
    for (size_t i = 0; i < chordSlotRects.size(); ++i)
    {
        if (!chordSlotRects[i].isEmpty() && chordSlotRects[i].contains(pos))
        {
            if (e.mods.isCommandDown() || e.mods.isCtrlDown())
            {
                selectedChords[i] = !selectedChords[i];
                repaint();
                return;
            }
            if (e.mods.isPopupMenu())
            {
                const int rNote = tel.chordHistory[i].rootNote.load(std::memory_order_relaxed);
                const int q     = tel.chordHistory[i].quality.load(std::memory_order_relaxed);
                const int bNote = tel.chordHistory[i].bassNote.load(std::memory_order_relaxed);
                const int curDur = static_cast<int>(std::round(audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::chordDuration)->load(std::memory_order_relaxed)));

                juce::PopupMenu m;
                m.addItem("Audition Chord", [this, rNote, q, bNote]() { audioProcessor.auditionChord(rNote, q, bNote); });
                m.addItem("Delete Chord", [this, i]()
                {
                    selectedChords[i] = false;
                    audioProcessor.getKeyEngine().deleteChordAt(static_cast<int>(i));
                });
                m.addItem("Clear All Chords", [this]()
                {
                    selectedChords.fill(false);
                    audioProcessor.getKeyEngine().clearChordHistory();
                });
                m.addSeparator();
                juce::PopupMenu durMenu;
                const auto& durNames = DetectorParameters::getChordDurationNames();
                for (int d = 0; d < durNames.size(); ++d)
                {
                    durMenu.addItem(durNames[d], true, curDur == d, [this, d]()
                    {
                        if (auto* p = audioProcessor.getAPVTS().getParameter(ParameterIDs::chordDuration))
                            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(d)));
                    });
                }
                m.addSubMenu("Export Chord Duration", durMenu);
                m.showMenuAsync(juce::PopupMenu::Options());
                return;
            }
            const int rNote = tel.chordHistory[i].rootNote.load(std::memory_order_relaxed);
            const int q     = tel.chordHistory[i].quality.load(std::memory_order_relaxed);
            const int bNote = tel.chordHistory[i].bassNote.load(std::memory_order_relaxed);
            if (rNote >= 0)
                audioProcessor.auditionChord(rNote, q, bNote);
            return;
        }
    }

    // Switch to clicked ranked compatible scale
    for (size_t i = 0; i < rankedScaleRects.size(); ++i)
    {
        if (!rankedScaleRects[i].isEmpty() && rankedScaleRects[i].contains(pos))
        {
            const int rNote = tel.topScales[i].rootNote.load(std::memory_order_relaxed);
            const int sType = tel.topScales[i].scaleType.load(std::memory_order_relaxed);
            if (rNote >= 0)
                audioProcessor.applySelectedScale(rNote, sType);
            return;
        }
    }
}

void DetectorAudioProcessorEditor::mouseMove(const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();
    uint16_t mask = 0;

    auto setMaskFromChord = [&](int rootNote, int quality, int bassNote)
    {
        if (rootNote < 0 || rootNote >= 12) return;
        std::array<int, 5> iv {};
        const int cnt = getChordIntervals(quality, iv);
        for (int k = 0; k < cnt; ++k)
            mask |= static_cast<uint16_t>(1u << ((rootNote + iv[static_cast<size_t>(k)]) % 12));
        if (bassNote >= 0 && bassNote < 12)
            mask |= static_cast<uint16_t>(1u << bassNote);
    };

    for (int i = 0; i < currentDiatonicCount; ++i)
    {
        if (!scaleChordSlotRects[static_cast<size_t>(i)].isEmpty()
            && scaleChordSlotRects[static_cast<size_t>(i)].contains(pos))
        {
            const auto& ch = currentDiatonicChords[static_cast<size_t>(i)];
            setMaskFromChord(ch.rootNote, ch.quality, ch.bassNote);
            break;
        }
    }

    if (!dragMidiBounds.isEmpty() && dragMidiBounds.contains(pos) && e.mods.isRightButtonDown())
    {
        juce::PopupMenu menu;
        menu.addItem(1, "Export: Notes + Chords (Full Song)", true, midiExportMode == 0);
        menu.addItem(2, "Export: Transcribed Single Notes Only", true, midiExportMode == 1);
        menu.addItem(3, "Export: Detected Chords Only", true, midiExportMode == 2);
        menu.addSeparator();
        menu.addItem(4, "Clear Captured Song MIDI");
        menu.showMenuAsync(juce::PopupMenu::Options(), [this](int res)
        {
            if (res >= 1 && res <= 3)
            {
                midiExportMode = res - 1;
                repaint();
            }
            else if (res == 4)
            {
                audioProcessor.getKeyEngine().clearCapturedNotes();
                audioProcessor.getKeyEngine().clearChordHistory();
                repaint();
            }
        });
        return;
    }

    if (mask == 0)
    {
        const auto& tel = audioProcessor.getTelemetry();
        for (size_t i = 0; i < chordSlotRects.size(); ++i)
        {
            if (!chordSlotRects[i].isEmpty() && chordSlotRects[i].contains(pos))
            {
                setMaskFromChord(tel.chordHistory[i].rootNote.load(std::memory_order_relaxed),
                                 tel.chordHistory[i].quality.load(std::memory_order_relaxed),
                                 tel.chordHistory[i].bassNote.load(std::memory_order_relaxed));
                break;
            }
        }
    }

    pianoLeft.setHoverChordMask(mask);
    pianoRight.setHoverChordMask(mask);
}

void DetectorAudioProcessorEditor::mouseExit(const juce::MouseEvent&)
{
    pianoLeft.setHoverChordMask(0);
    pianoRight.setHoverChordMask(0);
}

void DetectorAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (!midiDragStarted && e.getDistanceFromDragStart() > 4)
    {
        if (dragDiatonicIdx >= 0 && dragDiatonicIdx < currentDiatonicCount)
        {
            midiDragStarted = true;
            const auto& ch = currentDiatonicChords[static_cast<size_t>(dragDiatonicIdx)];
            const auto midiFile = exportSingleChordToTempMidiFile(ch.rootNote, ch.quality, ch.bassNote);
            if (midiFile.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles({ midiFile.getFullPathName() }, false, this);
            return;
        }

        if (!dragMidiBounds.isEmpty() && dragMidiBounds.contains(e.getMouseDownPosition()))
        {
            midiDragStarted = true;
            const auto midiFile = exportChordsToTempMidiFile();
            if (midiFile.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles({ midiFile.getFullPathName() }, false, this);
        }
    }
}

juce::File DetectorAudioProcessorEditor::exportSingleChordToTempMidiFile(int rootNote, int quality, int bassNote) const
{
    if (rootNote < 0 || rootNote >= 12)
        return {};

    juce::MidiMessageSequence seq;
    const double tpq = 960.0;
    std::array<int, 5> iv {};
    const int count = getChordIntervals(quality, iv);
    const int base = 60 + rootNote;
    if (bassNote >= 0 && bassNote < 12 && bassNote != rootNote)
    {
        seq.addEvent(juce::MidiMessage::noteOn(1, 48 + bassNote, static_cast<juce::uint8>(100)), 0.0);
        seq.addEvent(juce::MidiMessage::noteOff(1, 48 + bassNote), tpq * 4.0 - 10.0);
    }
    for (int k = 0; k < count; ++k)
    {
        int n = base + iv[static_cast<size_t>(k)];
        if (iv[static_cast<size_t>(k)] == 2 && count >= 5)
            n += 12;
        seq.addEvent(juce::MidiMessage::noteOn(1, n, static_cast<juce::uint8>(100)), 0.0);
        seq.addEvent(juce::MidiMessage::noteOff(1, n), tpq * 4.0 - 10.0);
    }
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote(static_cast<int>(tpq));
    mf.addTrack(seq);
    const auto outFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("ProducerToy_DETECTOR_ScaleChord.mid");
    outFile.deleteFile();
    juce::FileOutputStream fos(outFile);
    if (fos.openedOk())
        mf.writeTo(fos);
    return outFile;
}

juce::File DetectorAudioProcessorEditor::exportChordsToTempMidiFile() const
{
    const auto& tel = audioProcessor.getTelemetry();
    const int cCount = std::min(DetectorTelemetry::kMaxChordSlots, tel.chordCount.load(std::memory_order_relaxed));
    const auto capturedNotes = audioProcessor.getKeyEngine().getCapturedNotesSnapshot();

    const bool wantNotes  = (midiExportMode == 0 || midiExportMode == 1) && !capturedNotes.empty();
    const bool wantChords = (midiExportMode == 0 || midiExportMode == 2) && (cCount > 0);
    if (!wantNotes && !wantChords)
        return {};

    constexpr int ppq = 960;
    const double tpq = static_cast<double>(ppq);
    double bpm = 120.0;
    if (auto* ph = audioProcessor.getPlayHead())
    {
        if (auto pos = ph->getPosition())
            if (pos->getBpm().hasValue() && *pos->getBpm() > 20.0)
                bpm = *pos->getBpm();
    }
    const int usPerQuarterNote = static_cast<int>(std::llround(60000000.0 / bpm));

    juce::MidiMessageSequence noteSeq;
    if (wantNotes)
    {
        noteSeq.addEvent(juce::MidiMessage::tempoMetaEvent(usPerQuarterNote), 0.0);
        const double baseSec = capturedNotes.front().startSec;
        std::array<double, 128> lastOffTick {};
        lastOffTick.fill(-1.0);

        for (const auto& n : capturedNotes)
        {
            if (n.midiNote < 0 || n.midiNote > 127) continue;
            double t0 = static_cast<double>(std::llround(std::max(0.0, n.startSec - baseSec) * (bpm / 60.0) * tpq));
            double t1 = static_cast<double>(std::llround(std::max(0.02, n.endSec - baseSec) * (bpm / 60.0) * tpq));
            if (lastOffTick[static_cast<size_t>(n.midiNote)] >= t0)
                t0 = lastOffTick[static_cast<size_t>(n.midiNote)] + 1.0;
            if (t1 <= t0)
                t1 = t0 + 24.0;
            lastOffTick[static_cast<size_t>(n.midiNote)] = t1;

            const auto vel = static_cast<juce::uint8>(juce::jlimit(1, 127, n.velocity));
            noteSeq.addEvent(juce::MidiMessage::noteOn(1, n.midiNote, vel), t0);
            noteSeq.addEvent(juce::MidiMessage::noteOff(1, n.midiNote), t1);
        }
        noteSeq.updateMatchedPairs();
    }

    juce::MidiMessageSequence chordSeq;
    if (wantChords)
    {
        chordSeq.addEvent(juce::MidiMessage::tempoMetaEvent(usPerQuarterNote), 0.0);
        double tick = 0.0;
        float centroid = 64.0f;

        const int durIdx = static_cast<int>(std::round(audioProcessor.getAPVTS().getRawParameterValue(ParameterIDs::chordDuration)->load(std::memory_order_relaxed)));
        const double beatsPerChord = (durIdx == 0) ? 1.0 : ((durIdx == 2) ? 4.0 : 2.0);
        const double chordTicks = tpq * beatsPerChord;

        bool anySelected = false;
        for (int i = 0; i < cCount; ++i)
            if (selectedChords[static_cast<size_t>(i)]) { anySelected = true; break; }

        // Export in chronological order (oldest -> newest)
        for (int i = cCount - 1; i >= 0; --i)
        {
            if (anySelected && !selectedChords[static_cast<size_t>(i)])
                continue;
            const int rNote = tel.chordHistory[static_cast<size_t>(i)].rootNote.load(std::memory_order_relaxed);
            const int q     = tel.chordHistory[static_cast<size_t>(i)].quality.load(std::memory_order_relaxed);
            const int bNote = tel.chordHistory[static_cast<size_t>(i)].bassNote.load(std::memory_order_relaxed);
            if (rNote < 0 || rNote >= 12) continue;

            std::array<int, 5> iv {};
            const int count = getChordIntervals(q, iv);
            const int base = 60 + rNote;
            std::vector<int> notes;
            notes.reserve(6);

            if (bNote >= 0 && bNote < 12 && bNote != rNote)
                notes.push_back(48 + bNote);

            float sum = 0.0f;
            for (int k = 0; k < count; ++k)
            {
                int n = base + iv[static_cast<size_t>(k)];
                if (iv[static_cast<size_t>(k)] == 2 && count >= 5)
                    n += 12;

                if (isVoiceLeadOn)
                {
                    int bestN = n;
                    float bestDist = std::abs(static_cast<float>(n) - centroid);
                    for (int shift : { -12, 12 })
                    {
                        const int cand = n + shift;
                        if (cand >= 48 && cand <= 84)
                        {
                            const float d = std::abs(static_cast<float>(cand) - centroid);
                            if (d < bestDist)
                            {
                                bestDist = d;
                                bestN = cand;
                            }
                        }
                    }
                    n = bestN;
                }
                sum += static_cast<float>(n);
                notes.push_back(n);
            }
            if (isVoiceLeadOn && count > 0)
                centroid = 0.5f * centroid + 0.5f * (sum / static_cast<float>(count));

            for (int n : notes)
            {
                chordSeq.addEvent(juce::MidiMessage::noteOn(1, n, static_cast<juce::uint8>(100)), tick);
                chordSeq.addEvent(juce::MidiMessage::noteOff(1, n), tick + chordTicks - 10.0);
            }
            tick += chordTicks;
        }
        chordSeq.updateMatchedPairs();
    }

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote(ppq);
    if (wantNotes)  mf.addTrack(noteSeq);
    if (wantChords) mf.addTrack(chordSeq);

    const auto outFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("ProducerToy_Detector_Song.mid");
    outFile.deleteFile();
    juce::FileOutputStream fos(outFile);
    if (fos.openedOk())
        mf.writeTo(fos);
    return outFile;
}

void DetectorAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    const float s = juce::jlimit(0.85f, 1.45f, static_cast<float>(w) / 880.0f);

    const int sidePad = static_cast<int>(18.0f * s) + 14;

    // Top-right Info (i) (Lock removed per design; DRAG MIDI sits to the left of Info)
    infoBtn.setBounds(w - sidePad - 24, 13, 24, 24);
    infoBtn.setAlpha(0.0f);
    lockBtn.setBounds(0, 0, 0, 0);

    // Bottom strip (History on left, Settings + v1.0.0 on right)
    const int botY = h - 42;
    historyBtn.setBounds(sidePad, botY - 2, 28, 28);
    historyBtn.setAlpha(0.0f);
    settingsBtn.setBounds(w - sidePad - 28, botY - 2, 28, 28);
    settingsBtn.setAlpha(0.0f);

    const float bs = juce::jlimit(0.82f, 1.05f, static_cast<float>(w) / 1020.0f);
    const int modeW  = static_cast<int>(108.0f * bs);
    const int prefW  = static_cast<int>(144.0f * bs);
    const int mmW    = static_cast<int>(148.0f * bs);
    const int bindW  = static_cast<int>(50.0f * bs);
    const int whiteW = static_cast<int>(74.0f * bs);
    const int voiceW = static_cast<int>(74.0f * bs);
    const int gap    = static_cast<int>(10.0f * bs);
    const int totalCenterW = modeW + prefW + mmW + bindW + whiteW + voiceW + gap * 5;
    int cx = w / 2 - totalCenterW / 2;

    modeSelector.setBounds(cx, botY, modeW, 24);        cx += modeW + gap;
    scalePrefBox.setBounds(cx, botY, prefW, 24);        cx += prefW + gap;
    majorMinorSelector.setBounds(cx, botY, mmW, 24);    cx += mmW + gap;
    bindBtn.setBounds(cx, botY, bindW, 24);             bindBtn.setAlpha(0.0f);      cx += bindW + gap;
    whiteKeysBtn.setBounds(cx, botY, whiteW, 24);       whiteKeysBtn.setAlpha(0.0f); cx += whiteW + gap;
    voiceLeadBtn.setBounds(cx, botY, voiceW, 24);       voiceLeadBtn.setAlpha(0.0f);

    // Spacious Bottom Deck: 12px vertical gaps & 28px crisp pill rows
    scaleBarBounds         = juce::Rectangle<int>(sidePad, botY - 42, w - sidePad * 2, 28);
    chordsStripBounds      = juce::Rectangle<int>(sidePad, botY - 82, w - sidePad * 2, 28);
    scaleChordsStripBounds = juce::Rectangle<int>(sidePad, botY - 122, w - sidePad * 2, 28);

    // Upper Stage: Center Key Ring + Symmetrical Left & Right 1-Octave Split Pianos
    const int hdrBot   = static_cast<int>(54.0f * s);
    const int deckTopY = scaleChordsStripBounds.getY() - static_cast<int>(16.0f * s);
    const int stageH   = std::max(160, deckTopY - hdrBot);
    const int dialSize = juce::jlimit(116, 168, static_cast<int>(126.0f * s));
    const int ringCY   = hdrBot + static_cast<int>(stageH * 0.42f);

    centerKeyTriggerBtn.setBounds(w / 2 - dialSize / 2, ringCY - dialSize / 2, dialSize, dialSize);
    centerKeyTriggerBtn.setAlpha(0.0f);
    ringRepaintBounds = centerKeyTriggerBtn.getBounds().expanded(static_cast<int>(44.0f * s));
    const int railStripW = static_cast<int>(std::ceil(18.0f * s)) + 2;
    leftRailBounds  = juce::Rectangle<int>(0, 0, railStripW, h);
    rightRailBounds = juce::Rectangle<int>(w - railStripW, 0, railStripW, h);
    staticBackdrop = {};

    const int ringGap = static_cast<int>(30.0f * s);
    const int pianoH  = juce::jlimit(96, 148, static_cast<int>(dialSize * 0.96f));
    const int pianoY  = ringCY - pianoH / 2;
    const int leftPianoW  = std::max(140, (centerKeyTriggerBtn.getX() - ringGap) - sidePad);
    const int rightPianoX = centerKeyTriggerBtn.getRight() + ringGap;
    const int rightPianoW = std::max(140, (w - sidePad) - rightPianoX);
    const int symW = std::min(leftPianoW, rightPianoW);

    pianoLeft.setBounds(centerKeyTriggerBtn.getX() - ringGap - symW, pianoY, symW, pianoH);
    pianoRight.setBounds(rightPianoX, pianoY, symW, pianoH);

    // Power button positioned lower with breathing room beneath the thin ice-white Scale readout
    const int arcBotY = centerKeyTriggerBtn.getBottom() + static_cast<int>(16.0f * s);
    const int powerY = juce::jmin(deckTopY - 38, juce::jmax(arcBotY + static_cast<int>(38.0f * s), (arcBotY + deckTopY - 28) / 2 + static_cast<int>(18.0f * s)));
    powerBtn.setBounds(w / 2 - 14, powerY, 28, 28);
    powerBtn.setAlpha(0.0f);

    // Popovers
    const int ovW = 400;
    const int ovH = 340;
    advancedOverlay.setBounds(w / 2 - ovW / 2, h / 2 - ovH / 2, ovW, ovH);
    historyOverlay.setBounds(14, botY - 204, 252, 192);
    timelineOverlay.setBounds(w / 2 - 330, scaleChordsStripBounds.getY() - 236, 660, 228);
    fifthsOverlay.setBounds(w / 2 - 150, h / 2 - 145, 300, 290);
    searchOverlay.setBounds(w / 2 - 260, h / 2 - 165, 520, 330);
    infoOverlay.setBounds(w / 2 - 245, h / 2 - 125, 490, 250);
    if (licenseOverlay != nullptr)
        licenseOverlay->setBounds(0, 0, w, h);
}

bool DetectorAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        const auto ext = juce::File(f).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".mp3" || ext == ".aiff" || ext == ".aif" || ext == ".flac" || ext == ".ogg"
            || ext == ".mid" || ext == ".midi")
            return true;
    }
    return false;
}

void DetectorAudioProcessorEditor::fileDragEnter(const juce::StringArray&, int, int)
{
    isFileDragHover = true;
    repaint();
}

void DetectorAudioProcessorEditor::fileDragExit(const juce::StringArray&)
{
    isFileDragHover = false;
    repaint();
}

void DetectorAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int)
{
    isFileDragHover = false;
    repaint();

    if (!audioProcessor.isUnlockedAndVerified())
    {
        if (licenseOverlay != nullptr)
        {
            licenseOverlay->refreshState();
            licenseOverlay->setVisible(true);
            licenseOverlay->toFront(true);
        }
        return;
    }

    for (const auto& path : files)
    {
        juce::File file(path);
        if (!file.existsAsFile())
            continue;

        const auto ext = file.getFileExtension().toLowerCase();
        if (ext == ".mid" || ext == ".midi")
        {
            juce::FileInputStream stream(file);
            juce::MidiFile midiFile;
            if (stream.openedOk() && midiFile.readFrom(stream))
            {
                std::array<float, 12> mChroma {};
                std::array<float, 12> mBass {};
                for (int t = 0; t < midiFile.getNumTracks(); ++t)
                {
                    if (const auto* track = midiFile.getTrack(t))
                    {
                        for (int e = 0; e < track->getNumEvents(); ++e)
                        {
                            const auto& msg = track->getEventPointer(e)->message;
                            if (msg.isNoteOn())
                            {
                                const int n = msg.getNoteNumber();
                                mChroma[static_cast<size_t>(n % 12)] += 1.0f;
                                if (n < 60)
                                    mBass[static_cast<size_t>(n % 12)] += 1.0f;
                            }
                        }
                    }
                }
                audioProcessor.getKeyEngine().analyzeChromaDirect(mChroma, mBass, audioProcessor.getCurrentConfig());
            }
            break;
        }

        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        if (reader == nullptr || reader->lengthInSamples <= 0)
            continue;

        const juce::int64 maxWindow = static_cast<juce::int64>(reader->sampleRate * 60.0);
        const juce::int64 startSample = (reader->lengthInSamples > maxWindow)
                                            ? ((reader->lengthInSamples - maxWindow) / 2)
                                            : 0;
        const int maxSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples - startSample, maxWindow));
        const int numCh = static_cast<int>(std::min<unsigned int>(2u, reader->numChannels));
        juce::AudioBuffer<float> buf(numCh, maxSamples);
        reader->read(&buf, 0, maxSamples, startSample, true, numCh > 1);

        std::vector<float> mono(static_cast<size_t>(maxSamples), 0.0f);
        const float* ch0 = buf.getReadPointer(0);
        const float* ch1 = (numCh > 1) ? buf.getReadPointer(1) : ch0;
        for (int i = 0; i < maxSamples; ++i)
            mono[static_cast<size_t>(i)] = 0.5f * (ch0[i] + ch1[i]);

        const auto& apvts = audioProcessor.getAPVTS();
        KeyDetectionConfig cfg;
        cfg.scalePreference  = static_cast<int>(std::round(apvts.getRawParameterValue(ParameterIDs::scalePreference)->load()));
        cfg.majorMinorFilter = static_cast<int>(std::round(apvts.getRawParameterValue(ParameterIDs::majorMinorFilter)->load()));
        cfg.sensitivity      = apvts.getRawParameterValue(ParameterIDs::sensitivity)->load();
        cfg.windowSizeIdx    = static_cast<int>(std::round(apvts.getRawParameterValue(ParameterIDs::windowSize)->load()));

        const auto res = audioProcessor.getKeyEngine().analyzeOfflineBuffer(mono.data(), maxSamples, reader->sampleRate, cfg);
        if (res.valid && res.rootNote >= 0)
            audioProcessor.getKeyEngine().commitTelemetryResult(res, true);
        break;
    }
}

} // namespace detector

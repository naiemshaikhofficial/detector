#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/DetectorTelemetry.h"
#include "../Parameters/DetectorParameters.h"
#include <array>
#include <cmath>
#include <functional>

namespace detector
{

/**
 * Central Futuristic Circular Key Detection Display.
 * - Flanking ambient spectrum bars on left & right
 * - Calibrated radial tick ring + illuminated confidence arc + top calibration marker
 * - Glossy obsidian dome displaying:
 *     "DETECTED KEY"
 *     "C Major" (largest element)
 *     "C • Major" pill
 *     Subtle 24-band live frequency spectrum
 * - Large overlapping "Analyze" pill button at the bottom
 */
class CentralDetectionDisplay : public juce::Component
{
public:
    explicit CentralDetectionDisplay(DetectorTelemetry& telemetryRef)
        : telemetry(telemetryRef)
    {
        analyzeBtn.setButtonText("");
        analyzeBtn.onClick = [this]()
        {
            if (onAnalyzeClicked)
                onAnalyzeClicked();
        };
        addAndMakeVisible(analyzeBtn);
    }

    std::function<void()> onAnalyzeClicked;

    void setManualMode(bool manual)
    {
        if (isManualMode != manual)
        {
            isManualMode = manual;
            repaint();
        }
    }

    void updateTelemetry()
    {
        const int root = telemetry.detectedRootNote.load(std::memory_order_relaxed);
        const int scale = telemetry.detectedScaleType.load(std::memory_order_relaxed);
        const float conf = telemetry.confidencePercent.load(std::memory_order_relaxed);
        const bool lowTonal = telemetry.isLowTonalContent.load(std::memory_order_relaxed);
        const bool active = telemetry.isAudioActive.load(std::memory_order_relaxed);
        const bool capturing = telemetry.isManualCapturing.load(std::memory_order_relaxed);
        const float mProg = telemetry.manualProgress.load(std::memory_order_relaxed);

        smoothedConfidence += 0.22f * (conf - smoothedConfidence);

        bool changed = (root != displayRoot || scale != displayScale || lowTonal != isLowTonal ||
                        active != isAudioActive || capturing != isCapturing ||
                        std::abs(mProg - manualProgress) > 0.01f ||
                        std::abs(conf - smoothedConfidence) > 0.25f);

        displayRoot = root;
        displayScale = scale;
        isLowTonal = lowTonal;
        isAudioActive = active;
        isCapturing = capturing;
        manualProgress = mProg;

        for (int i = 0; i < DetectorTelemetry::kNumSpectrumBands; ++i)
        {
            const float target = telemetry.spectrumBands[static_cast<size_t>(i)].load(std::memory_order_relaxed);
            if (std::abs(target - smoothedSpectrum[static_cast<size_t>(i)]) > 0.005f)
                changed = true;
            smoothedSpectrum[static_cast<size_t>(i)] =
                smoothedSpectrum[static_cast<size_t>(i)] * 0.65f + target * 0.35f;
        }

        if (isCapturing || isAudioActive)
        {
            pulsePhase += 0.09f;
            if (pulsePhase > juce::MathConstants<float>::twoPi)
                pulsePhase -= juce::MathConstants<float>::twoPi;
            changed = true;
        }

        if (changed)
            repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        if (bounds.isEmpty())
            return;

        const float cx = bounds.getCentreX();
        const float cy = bounds.getY() + bounds.getHeight() * 0.46f;
        const float diameter = juce::jmin(bounds.getWidth() * 0.64f, bounds.getHeight() * 0.78f);
        const float radius = diameter * 0.5f;

        // 1. Flanking Ambient Spectrum Lines (Left & Right)
        drawFlankingSpectrum(g, cx, cy, radius, bounds);

        // 2. Outer Calibrated Tick Ring
        drawCalibratedTickRing(g, cx, cy, radius + 14.0f);

        // 3. Illuminated Confidence / Manual Progress Arc
        drawIlluminatedRing(g, cx, cy, radius);

        // 4. Glossy Obsidian Dome
        drawCentralDome(g, cx, cy, radius - 10.0f);
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        const auto b = analyzeBtn.getBounds().toFloat();
        const bool hover = analyzeBtn.isMouseOver();
        const bool down = analyzeBtn.isMouseButtonDown();

        // Outer soft white halo
        g.setColour(juce::Colour(hover ? 0x35ffffff : 0x1cffffff));
        g.fillRoundedRectangle(b.expanded(3.0f), (b.getHeight() + 6.0f) * 0.5f);

        // Dark glossy button body
        juce::ColourGradient btnGrad(
            down ? juce::Colour(0xff262934) : (hover ? juce::Colour(0xff1c1e27) : juce::Colour(0xff13151c)),
            b.getX(), b.getY(),
            juce::Colour(0xff090a0d),
            b.getX(), b.getBottom(), false);
        g.setGradientFill(btnGrad);
        g.fillRoundedRectangle(b, b.getHeight() * 0.5f);

        // Bright white metallic border
        g.setColour(juce::Colour(hover ? 0xffffffff : 0xffd4d8e2));
        g.drawRoundedRectangle(b.reduced(0.8f), b.getHeight() * 0.5f, 1.8f);

        // Manual capture progress overlay
        if (isCapturing && manualProgress > 0.01f)
        {
            auto progRect = b.reduced(3.0f);
            progRect.setWidth(progRect.getWidth() * manualProgress);
            g.setColour(juce::Colour(0x28ffffff));
            g.fillRoundedRectangle(progRect, progRect.getHeight() * 0.5f);
        }

        // Waveform icon + "Analyze" text
        const float iconX = b.getCentreX() - 44.0f;
        const float iconY = b.getCentreY();
        g.setColour(juce::Colour(0xfff4f5f8));
        const float bars[4] = { 6.0f, 12.0f, 8.0f, 10.0f };
        for (int i = 0; i < 4; ++i)
            g.fillRoundedRectangle(iconX + static_cast<float>(i) * 4.0f, iconY - bars[i] * 0.5f, 2.2f, bars[i], 1.0f);

        g.setFont(juce::Font(juce::FontOptions(17.5f).withStyle("Bold")));
        g.drawText(isCapturing ? "Analyzing..." : "Analyze",
                   b.withTrimmedLeft(18.0f),
                   juce::Justification::centred, false);
    }

    void resized() override
    {
        const auto bounds = getLocalBounds();
        const float cy = static_cast<float>(bounds.getY()) + static_cast<float>(bounds.getHeight()) * 0.46f;
        const float diameter = juce::jmin(static_cast<float>(bounds.getWidth()) * 0.64f,
                                          static_cast<float>(bounds.getHeight()) * 0.78f);
        const float radius = diameter * 0.5f;

        const int btnW = 190;
        const int btnH = 44;
        analyzeBtn.setBounds(bounds.getCentreX() - btnW / 2,
                             static_cast<int>(cy + radius - btnH * 0.48f),
                             btnW, btnH);
    }

private:
    void drawFlankingSpectrum(juce::Graphics& g, float cx, float cy, float radius, const juce::Rectangle<float>& bounds)
    {
        const float spacing = 5.5f;
        const float startL = cx - radius - 22.0f;
        const float startR = cx + radius + 22.0f;
        const float maxH = radius * 0.65f;

        for (int i = 0; i < 14; ++i)
        {
            const float val = smoothedSpectrum[static_cast<size_t>(i)];
            const float env = 1.0f - (static_cast<float>(i) / 14.0f);
            const float h = std::max(4.0f, val * maxH * env + 4.0f * env);
            const float alpha = juce::jlimit(0.06f, 0.42f, val * 0.6f + 0.07f);

            g.setColour(juce::Colour(0xffb4b8c4).withAlpha(alpha));
            const float xl = startL - static_cast<float>(i) * spacing;
            if (xl > bounds.getX() + 4.0f)
                g.fillRoundedRectangle(xl, cy - h * 0.5f, 2.2f, h, 1.0f);

            const float xr = startR + static_cast<float>(i) * spacing;
            if (xr < bounds.getRight() - 4.0f)
                g.fillRoundedRectangle(xr, cy - h * 0.5f, 2.2f, h, 1.0f);
        }
    }

    void drawCalibratedTickRing(juce::Graphics& g, float cx, float cy, float tickRadius)
    {
        constexpr int kTicks = 72;
        for (int i = 0; i < kTicks; ++i)
        {
            const float angle = static_cast<float>(i) * juce::MathConstants<float>::twoPi / static_cast<float>(kTicks);
            const bool major = (i % 6 == 0);
            const float specVal = smoothedSpectrum[static_cast<size_t>(i % DetectorTelemetry::kNumSpectrumBands)];
            const float rIn = tickRadius - (major ? 6.0f : 3.5f);
            const float rOut = tickRadius + (isAudioActive ? specVal * 8.0f : 0.0f);

            g.setColour(juce::Colour(major ? 0x65ffffff : 0x26ffffff));
            g.drawLine(cx + std::cos(angle) * rIn, cy + std::sin(angle) * rIn,
                       cx + std::cos(angle) * rOut, cy + std::sin(angle) * rOut,
                       major ? 1.5f : 1.0f);
        }

        // Subtle futuristic HUD scanner arc when actively analyzing
        if (isAudioActive || isCapturing)
        {
            juce::Path scanArc;
            scanArc.addCentredArc(cx, cy, tickRadius + 7.0f, tickRadius + 7.0f, 0.0f,
                                  pulsePhase, pulsePhase + 0.85f, true);
            g.setColour(juce::Colour(isCapturing ? 0x90ffffff : 0x45ffffff));
            g.strokePath(scanArc, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    void drawIlluminatedRing(juce::Graphics& g, float cx, float cy, float radius)
    {
        // Deep outer shadow
        g.setColour(juce::Colour(0x90000000));
        g.fillEllipse(cx - radius - 4.0f, cy - radius - 2.0f, (radius + 4.0f) * 2.0f, (radius + 6.0f) * 2.0f);

        // Metallic outer bezel
        juce::ColourGradient bezel(juce::Colour(0xff2a2c35), cx, cy - radius,
                                   juce::Colour(0xff101116), cx, cy + radius, false);
        g.setGradientFill(bezel);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Illuminated Confidence / Progress Arc
        const float arcRadius = radius - 5.0f;
        const float startAngle = 0.0f;
        const float progressFrac = isCapturing ? manualProgress
                                               : (displayRoot >= 0 ? juce::jlimit(0.08f, 1.0f, smoothedConfidence / 100.0f) : 0.0f);

        // Track background
        juce::Path track;
        track.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
        g.setColour(juce::Colour(0xff1b1d24));
        g.strokePath(track, juce::PathStrokeType(4.0f));

        if (progressFrac > 0.01f)
        {
            const float endAngle = startAngle + progressFrac * juce::MathConstants<float>::twoPi;
            juce::Path activeArc;
            activeArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);

            // Soft white glow under arc
            g.setColour(juce::Colour(0x30ffffff));
            g.strokePath(activeArc, juce::PathStrokeType(8.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            g.setColour(isLowTonal ? juce::Colour(0xff8e929e) : juce::Colour(0xfff6f7fa));
            g.strokePath(activeArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Top calibration needle marker
        g.setColour(juce::Colour(0xffffffff));
        g.fillRoundedRectangle(cx - 1.5f, cy - radius - 8.0f, 3.0f, 16.0f, 1.5f);
    }

    void drawCentralDome(juce::Graphics& g, float cx, float cy, float domeRadius)
    {
        // Glossy obsidian sphere
        juce::ColourGradient domeGrad(juce::Colour(0xff181a22), cx, cy - domeRadius,
                                      juce::Colour(0xff060709), cx, cy + domeRadius, false);
        g.setGradientFill(domeGrad);
        g.fillEllipse(cx - domeRadius, cy - domeRadius, domeRadius * 2.0f, domeRadius * 2.0f);

        // Subtle glass reflection at top
        juce::ColourGradient glassGrad(juce::Colour(0x16ffffff), cx, cy - domeRadius,
                                       juce::Colour(0x00ffffff), cx, cy, false);
        g.setGradientFill(glassGrad);
        g.fillEllipse(cx - domeRadius * 0.85f, cy - domeRadius * 0.94f, domeRadius * 1.7f, domeRadius * 0.95f);

        g.setColour(juce::Colour(0xff252732));
        g.drawEllipse(cx - domeRadius, cy - domeRadius, domeRadius * 2.0f, domeRadius * 2.0f, 1.2f);

        // Subtle inner spectrum bars along bottom of dome
        const int numDomeBars = 18;
        const float barSpacing = 6.5f;
        const float totalBarW = static_cast<float>(numDomeBars - 1) * barSpacing;
        const float barBaseY = cy + domeRadius * 0.56f;
        for (int i = 0; i < numDomeBars; ++i)
        {
            const float val = smoothedSpectrum[static_cast<size_t>(i % DetectorTelemetry::kNumSpectrumBands)];
            const float h = 3.0f + val * 26.0f;
            const float x = cx - totalBarW * 0.5f + static_cast<float>(i) * barSpacing;
            g.setColour(juce::Colour(0xff9ea2ae).withAlpha(0.18f + val * 0.35f));
            g.fillRoundedRectangle(x, barBaseY - h, 3.0f, h, 1.2f);
        }

        // "DETECTED KEY" label
        g.setColour(juce::Colour(0xff8e929e));
        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText(isCapturing ? "ANALYZING AUDIO" : "DETECTED KEY",
                   static_cast<int>(cx - domeRadius * 0.8f),
                   static_cast<int>(cy - domeRadius * 0.52f),
                   static_cast<int>(domeRadius * 1.6f), 20,
                   juce::Justification::centred, false);

        // Main Key Text (Largest Element) — always display detected key when available
        juce::String keyTitle = "--";
        juce::String subPill  = isManualMode ? "Click Analyze" : "Listening...";

        if (displayRoot >= 0 && displayRoot < 12)
        {
            const auto& noteNames = DetectorParameters::getNoteNames();
            const juce::String rootStr = noteNames[displayRoot];
            const juce::String scaleStr = scaleTypeToString(displayScale);
            keyTitle = rootStr + " " + scaleStr;
            subPill  = rootStr + "  •  " + scaleStr;
        }

        g.setColour(juce::Colour(0xffffffff));
        const float mainFontSize = (keyTitle.length() > 11) ? 26.0f : 38.0f;
        g.setFont(juce::Font(juce::FontOptions(mainFontSize).withStyle("Bold")));
        g.drawText(keyTitle,
                   static_cast<int>(cx - domeRadius * 0.88f),
                   static_cast<int>(cy - 22.0f),
                   static_cast<int>(domeRadius * 1.76f), 46,
                   juce::Justification::centred, true);

        // Root • Scale Pill
        const float pillW = 132.0f;
        const float pillH = 24.0f;
        const auto pillRect = juce::Rectangle<float>(cx - pillW * 0.5f, cy + 30.0f, pillW, pillH);
        g.setColour(juce::Colour(0xff14161d));
        g.fillRoundedRectangle(pillRect, pillH * 0.5f);
        g.setColour(juce::Colour(0xff2b2e3a));
        g.drawRoundedRectangle(pillRect, pillH * 0.5f, 1.0f);

        g.setColour(juce::Colour(0xffd4d8e2));
        g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
        g.drawText(subPill, pillRect, juce::Justification::centred, false);
    }

    DetectorTelemetry& telemetry;
    juce::TextButton analyzeBtn;

    int displayRoot { -1 };
    int displayScale { 0 };
    float smoothedConfidence { 0.0f };
    float manualProgress { 0.0f };
    float pulsePhase { 0.0f };
    bool isManualMode { false };
    bool isLowTonal { false };
    bool isAudioActive { false };
    bool isCapturing { false };
    std::array<float, DetectorTelemetry::kNumSpectrumBands> smoothedSpectrum {};
};

} // namespace detector

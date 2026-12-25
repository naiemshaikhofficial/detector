#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include <functional>

namespace detector
{

/**
 * Converts dark charcoal branding PNGs into crisp metallic white/silver
 * so the Producer Toy mascot & wordmark pop on the obsidian chassis.
 */
inline juce::Image makeBrightBrandingImage(const juce::Image& src)
{
    if (!src.isValid())
        return {};

    juce::Image out = src.convertedToFormat(juce::Image::ARGB);
    juce::Image::BitmapData bd(out, juce::Image::BitmapData::readWrite);

    for (int y = 0; y < out.getHeight(); ++y)
    {
        for (int x = 0; x < out.getWidth(); ++x)
        {
            auto px = bd.getPixelColour(x, y);
            const uint8_t a = px.getAlpha();
            if (a > 8)
            {
                // Invert dark charcoal tones to crisp bright silver-white while preserving highlights
                const float lum = (0.299f * px.getRed() + 0.587f * px.getGreen() + 0.114f * px.getBlue()) / 255.0f;
                const float bright = juce::jlimit(0.72f, 1.0f, 1.0f - lum * 0.28f);
                const uint8_t v = static_cast<uint8_t>(std::round(bright * 255.0f));
                bd.setPixelColour(x, y, juce::Colour::fromRGBA(v, v, static_cast<uint8_t>(std::min(255, v + 3)), a));
            }
        }
    }
    return out;
}

/**
 * Futuristic Top Header Bar:
 * - Left: Crisp White Producer Toy Mascot + Wordmark
 * - Center-Left: HUD Reticle + "DETECTOR"
 * - Right: Settings, Info, Version
 */
class HeaderBarComponent : public juce::Component
{
public:
    HeaderBarComponent()
    {
        logoImage = makeBrightBrandingImage(
            juce::ImageCache::getFromMemory(BinaryData::producertoy_logo_png,
                                            BinaryData::producertoy_logo_pngSize))
                        .rescaled(300, 88, juce::Graphics::highResamplingQuality);
        mascotImage = juce::ImageCache::getFromMemory(BinaryData::producertoy_mascot_png,
                                                     BinaryData::producertoy_mascot_pngSize)
                          .rescaled(96, 96, juce::Graphics::highResamplingQuality);
        detectorLogoImage = juce::ImageCache::getFromMemory(BinaryData::detector_logo_png,
                                                           BinaryData::detector_logo_pngSize)
                                .rescaled(320, 64, juce::Graphics::highResamplingQuality);

        setBufferedToImage(true);

        settingsBtn.setButtonText("");
        settingsBtn.setTooltip("Advanced Settings");
        settingsBtn.onClick = [this]() { if (onSettingsClicked) onSettingsClicked(); };
        addAndMakeVisible(settingsBtn);

        infoBtn.setButtonText("");
        infoBtn.setTooltip("About DETECTOR");
        infoBtn.onClick = [this]() { if (onInfoClicked) onInfoClicked(); };
        addAndMakeVisible(infoBtn);
    }

    std::function<void()> onSettingsClicked;
    std::function<void()> onInfoClicked;

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        juce::ColourGradient bgGrad(juce::Colour(0xff13151c), 0.0f, 0.0f,
                                    juce::Colour(0xff0a0b0f), 0.0f, bounds.getBottom(), false);
        g.setGradientFill(bgGrad);
        g.fillRoundedRectangle(bounds, 10.0f);

        g.setColour(juce::Colour(0xff252834));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);

        g.setColour(juce::Colour(0x20ffffff));
        g.drawHorizontalLine(1, bounds.getX() + 18.0f, bounds.getRight() - 18.0f);

        float cursorX = bounds.getX() + 14.0f;
        const float cy = bounds.getCentreY();

        if (mascotImage.isValid())
        {
            const float mascotSize = bounds.getHeight() - 14.0f;
            g.drawImageWithin(mascotImage,
                              static_cast<int>(cursorX),
                              static_cast<int>(cy - mascotSize * 0.5f),
                              static_cast<int>(mascotSize),
                              static_cast<int>(mascotSize),
                              juce::RectanglePlacement::centred);
            cursorX += mascotSize + 8.0f;
        }

        if (logoImage.isValid())
        {
            const float logoH = bounds.getHeight() - 18.0f;
            const float aspect = static_cast<float>(logoImage.getWidth()) / static_cast<float>(std::max(1, logoImage.getHeight()));
            const float logoW = std::min(150.0f, logoH * aspect);
            g.drawImageWithin(logoImage,
                              static_cast<int>(cursorX),
                              static_cast<int>(cy - logoH * 0.5f),
                              static_cast<int>(logoW),
                              static_cast<int>(logoH),
                              juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid);
            cursorX += logoW + 14.0f;
        }

        // HUD Divider
        g.setColour(juce::Colour(0xff2e3240));
        g.drawVerticalLine(static_cast<int>(cursorX), bounds.getY() + 12.0f, bounds.getBottom() - 12.0f);
        cursorX += 18.0f;

        // Futuristic Reticle + Chrome DETECTOR Logo
        drawTargetIcon(g, cursorX + 10.0f, cy, 8.5f);
        cursorX += 26.0f;

        if (detectorLogoImage.isValid())
        {
            const float dH = 22.0f;
            const float dAspect = static_cast<float>(detectorLogoImage.getWidth()) / static_cast<float>(std::max(1, detectorLogoImage.getHeight()));
            const float dW = std::min(165.0f, dH * dAspect);
            g.drawImageWithin(detectorLogoImage,
                              static_cast<int>(cursorX),
                              static_cast<int>(cy - dH * 0.5f),
                              static_cast<int>(dW),
                              static_cast<int>(dH),
                              juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid);
        }
        else
        {
            g.setColour(juce::Colour(0xffffffff));
            g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
            g.drawText("DETECTOR", static_cast<int>(cursorX), 0, 180, static_cast<int>(bounds.getHeight()),
                       juce::Justification::centredLeft, false);
        }

        g.setColour(juce::Colour(0xff787c88));
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("v1.0.0", static_cast<int>(bounds.getRight() - 70.0f), 0, 54, static_cast<int>(bounds.getHeight()),
                   juce::Justification::centredRight, false);
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        {
            const auto b = settingsBtn.getBounds().toFloat();
            const float cx = b.getCentreX();
            const float cy = b.getCentreY();
            g.setColour(settingsBtn.isMouseOver() ? juce::Colour(0xffffffff) : juce::Colour(0xffb4b8c4));
            const float rOuter = 7.0f, rInner = 4.6f;
            for (int i = 0; i < 8; ++i)
            {
                const float a = static_cast<float>(i) * juce::MathConstants<float>::twoPi / 8.0f;
                g.drawLine(cx + std::cos(a) * rInner, cy + std::sin(a) * rInner,
                           cx + std::cos(a) * rOuter, cy + std::sin(a) * rOuter, 1.9f);
            }
            g.drawEllipse(cx - rInner, cy - rInner, rInner * 2.0f, rInner * 2.0f, 1.7f);
            g.fillEllipse(cx - 1.7f, cy - 1.7f, 3.4f, 3.4f);
        }

        {
            const auto b = infoBtn.getBounds().toFloat();
            const float cx = b.getCentreX();
            const float cy = b.getCentreY();
            g.setColour(infoBtn.isMouseOver() ? juce::Colour(0xffffffff) : juce::Colour(0xffb4b8c4));
            g.drawEllipse(cx - 7.8f, cy - 7.8f, 15.6f, 15.6f, 1.4f);
            g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
            g.drawText("i", b, juce::Justification::centred, false);
        }
    }

    void resized() override
    {
        const auto bounds = getLocalBounds();
        const int btnSize = 28;
        const int cy = bounds.getCentreY();
        infoBtn.setBounds(bounds.getRight() - 104, cy - btnSize / 2, btnSize, btnSize);
        settingsBtn.setBounds(bounds.getRight() - 140, cy - btnSize / 2, btnSize, btnSize);
    }

private:
    static void drawTargetIcon(juce::Graphics& g, float cx, float cy, float r)
    {
        g.setColour(juce::Colour(0xffe0e4ee));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.4f);
        g.drawLine(cx - r - 3.0f, cy, cx + r + 3.0f, cy, 1.3f);
        g.drawLine(cx, cy - r - 3.0f, cx, cy + r + 3.0f, 1.3f);
        g.fillEllipse(cx - 2.0f, cy - 2.0f, 4.0f, 4.0f);
    }

    juce::Image logoImage;
    juce::Image mascotImage;
    juce::Image detectorLogoImage;
    juce::TextButton settingsBtn;
    juce::TextButton infoBtn;
};

} // namespace detector

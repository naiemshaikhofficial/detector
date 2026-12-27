#include "DetectorLookAndFeel.h"

namespace detector
{

const juce::Colour DetectorLookAndFeel::backgroundDark  = juce::Colour(0xff08090c);
const juce::Colour DetectorLookAndFeel::panelBackground = juce::Colour(0xff101116);
const juce::Colour DetectorLookAndFeel::panelElevated   = juce::Colour(0xff16181f);
const juce::Colour DetectorLookAndFeel::panelBorder     = juce::Colour(0xff23252e);
const juce::Colour DetectorLookAndFeel::knobDark        = juce::Colour(0xff15161b);
const juce::Colour DetectorLookAndFeel::knobBezel       = juce::Colour(0xff2e303a);
const juce::Colour DetectorLookAndFeel::knobPointer     = juce::Colour(0xfff4f5f8);
const juce::Colour DetectorLookAndFeel::accentWhite     = juce::Colour(0xffffffff);
const juce::Colour DetectorLookAndFeel::accentSilver    = juce::Colour(0xffc8cbd4);
const juce::Colour DetectorLookAndFeel::textMuted       = juce::Colour(0xff787c88);

DetectorLookAndFeel::DetectorLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, backgroundDark);
    setColour(juce::ComboBox::backgroundColourId, panelElevated);
    setColour(juce::ComboBox::textColourId, accentWhite);
    setColour(juce::ComboBox::outlineColourId, panelBorder);
    setColour(juce::ComboBox::arrowColourId, accentSilver);
    setColour(juce::PopupMenu::backgroundColourId, panelBackground);
    setColour(juce::PopupMenu::textColourId, accentWhite);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff22252e));
    setColour(juce::PopupMenu::highlightedTextColourId, accentWhite);
    setColour(juce::TextButton::buttonColourId, panelElevated);
    setColour(juce::TextButton::textColourOffId, accentSilver);
    setColour(juce::TextButton::textColourOnId, accentWhite);
}

void DetectorLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPosProportional,
                                           float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const bool enabled = slider.isEnabled();
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(4.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto cx = bounds.getCentreX();
    const auto cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Outer track background
    juce::Path trackBg;
    trackBg.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(enabled ? juce::Colour(0xff1e2028) : juce::Colour(0xff131418));
    g.strokePath(trackBg, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active illuminated arc
    if (enabled && sliderPosProportional > 0.002f)
    {
        juce::Path trackActive;
        trackActive.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(accentWhite.withAlpha(0.92f));
        g.strokePath(trackActive, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3D Drop Shadow
    const float knobRadius = radius - 9.0f;
    g.setColour(juce::Colour(0x75000000));
    g.fillEllipse(cx - knobRadius + 1.0f, cy - knobRadius + 2.5f, knobRadius * 2.0f, knobRadius * 2.0f);

    // Metallic Bezel
    juce::ColourGradient bezelGrad(
        enabled ? juce::Colour(0xff3c3f4b) : juce::Colour(0xff202228), cx - knobRadius, cy - knobRadius,
        enabled ? juce::Colour(0xff14151a) : juce::Colour(0xff0f1014), cx + knobRadius, cy + knobRadius, false);
    g.setGradientFill(bezelGrad);
    g.fillEllipse(cx - knobRadius, cy - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

    // Brushed Dark Metallic Cap
    const float innerRadius = knobRadius - 2.5f;
    juce::ColourGradient faceGrad(
        enabled ? juce::Colour(0xff23252d) : juce::Colour(0xff15161a), cx, cy - innerRadius,
        enabled ? juce::Colour(0xff0f1014) : juce::Colour(0xff0b0c0e), cx, cy + innerRadius, false);
    g.setGradientFill(faceGrad);
    g.fillEllipse(cx - innerRadius, cy - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);

    // Subtle specular rim
    g.setColour(enabled ? juce::Colour(0x35ffffff) : juce::Colour(0x12ffffff));
    g.drawEllipse(cx - innerRadius, cy - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 1.0f);

    // Precision pointer needle
    juce::Path pointer;
    const float pLen = innerRadius * 0.72f;
    pointer.addRoundedRectangle(-1.2f, -innerRadius + 3.0f, 2.4f, pLen, 1.2f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(enabled ? knobPointer : juce::Colour(0xff464954));
    g.fillPath(pointer);

    // Center jewel pin
    g.setColour(juce::Colour(0xff0a0b0e));
    g.fillEllipse(cx - 2.8f, cy - 2.8f, 5.6f, 5.6f);
    g.setColour(juce::Colour(0x50ffffff));
    g.drawEllipse(cx - 2.8f, cy - 2.8f, 5.6f, 5.6f, 0.9f);
}

void DetectorLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                                           const juce::Slider::SliderStyle /*style*/,
                                           juce::Slider& slider)
{
    const auto trackBounds = juce::Rectangle<float>(static_cast<float>(x) + 4.0f,
                                                    static_cast<float>(y) + static_cast<float>(height) * 0.5f - 3.0f,
                                                    static_cast<float>(width) - 8.0f,
                                                    6.0f);

    g.setColour(juce::Colour(0xff0a0b0e));
    g.fillRoundedRectangle(trackBounds, 3.0f);
    g.setColour(panelBorder);
    g.drawRoundedRectangle(trackBounds, 3.0f, 1.0f);

    const float fillW = juce::jlimit(0.0f, trackBounds.getWidth(), sliderPos - trackBounds.getX());
    if (fillW > 1.0f)
    {
        auto fillRect = trackBounds.withWidth(fillW);
        juce::ColourGradient fillGrad(accentSilver, fillRect.getX(), fillRect.getCentreY(),
                                      accentWhite, fillRect.getRight(), fillRect.getCentreY(), false);
        g.setGradientFill(fillGrad);
        g.fillRoundedRectangle(fillRect, 3.0f);
    }

    // Metallic thumb
    const float thumbX = juce::jlimit(trackBounds.getX() + 4.0f, trackBounds.getRight() - 4.0f, sliderPos);
    const float thumbY = trackBounds.getCentreY();
    g.setColour(juce::Colour(0x70000000));
    g.fillEllipse(thumbX - 6.0f, thumbY - 5.0f, 12.0f, 12.0f);
    g.setColour(slider.isEnabled() ? accentWhite : textMuted);
    g.fillEllipse(thumbX - 5.5f, thumbY - 5.5f, 11.0f, 11.0f);
}

void DetectorLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                       int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                       juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(0.5f);
    const float corner = 7.0f;

    juce::ColourGradient bgGrad(
        isButtonDown ? juce::Colour(0xff111218) : juce::Colour(0xff090a0e), 0.0f, 0.0f,
        juce::Colour(0xff050608), 0.0f, static_cast<float>(height), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, corner);

    const float bAlpha = box.hasKeyboardFocus(true) ? 1.0f : 0.65f;
    juce::ColourGradient cbBorder(juce::Colour(0xff00f0ff).withAlpha(bAlpha), bounds.getX(), bounds.getCentreY(),
                                  juce::Colour(0xffff2ed1).withAlpha(bAlpha), bounds.getRight(), bounds.getCentreY(), false);
    cbBorder.addColour(0.35, juce::Colour(0xff2d7eff).withAlpha(bAlpha));
    cbBorder.addColour(0.70, juce::Colour(0xff8b3dff).withAlpha(bAlpha));
    g.setGradientFill(cbBorder);
    g.drawRoundedRectangle(bounds, corner, 1.0f);

    // Subtle top bevel highlight
    g.setColour(juce::Colour(0x18ffffff));
    g.drawHorizontalLine(1, bounds.getX() + corner, bounds.getRight() - corner);

    // Chevron arrow
    const float arrowX = static_cast<float>(width) - 16.0f;
    const float arrowY = static_cast<float>(height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(arrowX - 4.0f, arrowY - 2.0f);
    arrow.lineTo(arrowX, arrowY + 2.5f);
    arrow.lineTo(arrowX + 4.0f, arrowY - 2.0f);
    g.setColour(accentSilver);
    g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void DetectorLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const bool isOn = button.getToggleState();

    const float pillW = 36.0f;
    const float pillH = 20.0f;
    const auto pillRect = juce::Rectangle<float>(bounds.getRight() - pillW,
                                                 bounds.getCentreY() - pillH * 0.5f,
                                                 pillW, pillH);

    g.setColour(isOn ? juce::Colour(0xffe6e8ef) : juce::Colour(0xff14161c));
    g.fillRoundedRectangle(pillRect, pillH * 0.5f);

    g.setColour(isOn ? accentWhite : (shouldDrawButtonAsHighlighted ? accentSilver : panelBorder));
    g.drawRoundedRectangle(pillRect, pillH * 0.5f, 1.1f);

    const float knobD = pillH - 4.0f;
    const float knobX = isOn ? (pillRect.getRight() - knobD - 2.0f) : (pillRect.getX() + 2.0f);
    g.setColour(isOn ? juce::Colour(0xff0b0c10) : accentSilver);
    g.fillEllipse(knobX, pillRect.getY() + 2.0f, knobD, knobD);
}

void DetectorLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& /*backgroundColour*/,
                                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = 6.0f;

    juce::Colour bg = juce::Colour(0xff15171e);
    if (shouldDrawButtonAsDown) bg = juce::Colour(0xff232632);
    else if (shouldDrawButtonAsHighlighted) bg = juce::Colour(0xff1d2029);

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(shouldDrawButtonAsHighlighted ? accentSilver.withAlpha(0.6f) : panelBorder);
    g.drawRoundedRectangle(bounds, corner, 1.0f);
}

void DetectorLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(panelBackground);
    g.setColour(panelBorder);
    g.drawRect(0, 0, width, height, 1);
}

void DetectorLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                            bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                                            bool /*hasSubMenu*/, const juce::String& text,
                                            const juce::String& /*shortcutKeyText*/,
                                            const juce::Drawable* /*icon*/, const juce::Colour* /*textColour*/)
{
    if (isSeparator)
    {
        g.setColour(panelBorder);
        g.fillRect(area.reduced(8, 0).withHeight(1));
        return;
    }

    auto r = area.reduced(4, 2);
    if (isHighlighted && isActive)
    {
        g.setColour(juce::Colour(0xff232631));
        g.fillRoundedRectangle(r.toFloat(), 4.0f);
    }

    g.setColour(isActive ? (isTicked ? accentWhite : accentSilver) : textMuted);
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle(isTicked ? "Bold" : "Regular")));
    g.drawText(text, r.reduced(10, 0), juce::Justification::centredLeft, true);

    if (isTicked)
    {
        g.setColour(accentWhite);
        g.fillEllipse(static_cast<float>(r.getRight() - 14), static_cast<float>(r.getCentreY()) - 2.5f, 5.0f, 5.0f);
    }
}

} // namespace detector

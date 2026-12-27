#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <functional>

namespace detector
{

/**
 * Theme-matched Segmented Pill Selector (Charcoal Black + Soft Aurora Accents).
 * Supports per-segment accent colors (e.g. Major = warm champagne, Minor = soft ice-cyan).
 */
class SegmentedPillComponent : public juce::Component
{
public:
    SegmentedPillComponent(const juce::StringArray& segmentLabels,
                           juce::AudioProcessorValueTreeState& apvts,
                           const juce::String& paramId,
                           const std::vector<int>& paramValues,
                           std::vector<juce::Colour> segmentAccents = {})
        : labels(segmentLabels),
          state(apvts),
          parameterId(paramId),
          values(paramValues),
          accents(std::move(segmentAccents))
    {
        for (int i = 0; i < labels.size(); ++i)
        {
            auto btn = std::make_unique<juce::TextButton>(labels[i]);
            btn->setClickingTogglesState(false);
            btn->setConnectedEdges(0);
            btn->onClick = [this, i]() { selectSegment(i, true); };
            addAndMakeVisible(*btn);
            buttons.push_back(std::move(btn));
        }

        updateFromParameter();
    }

    std::function<void(int)> onSelectionChanged;

    void selectSegment(int index, bool notify)
    {
        if (index >= 0 && index < labels.size())
        {
            selectedSegment = index;
            if (notify && index < static_cast<int>(values.size()))
            {
                if (auto* p = state.getParameter(parameterId))
                    p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(values[static_cast<size_t>(index)])));
            }
            if (onSelectionChanged)
                onSelectionChanged(selectedSegment);
            repaint();
        }
    }

    void updateFromParameter()
    {
        if (auto* param = state.getRawParameterValue(parameterId))
        {
            const int currentVal = static_cast<int>(std::round(param->load()));
            for (size_t i = 0; i < values.size(); ++i)
            {
                if (values[i] == currentVal)
                {
                    if (selectedSegment != static_cast<int>(i))
                    {
                        selectedSegment = static_cast<int>(i);
                        if (onSelectionChanged)
                            onSelectionChanged(selectedSegment);
                        repaint();
                    }
                    break;
                }
            }
        }
    }

    int getSelectedSegment() const noexcept { return selectedSegment; }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff07080b));
        g.fillRoundedRectangle(bounds, bounds.getHeight() * 0.5f);
        juce::ColourGradient pillBorder(juce::Colour(0x9900f0ff), bounds.getX(), bounds.getCentreY(),
                                        juce::Colour(0x99ff2ed1), bounds.getRight(), bounds.getCentreY(), false);
        pillBorder.addColour(0.35, juce::Colour(0x992d7eff));
        pillBorder.addColour(0.70, juce::Colour(0x998b3dff));
        g.setGradientFill(pillBorder);
        g.drawRoundedRectangle(bounds, bounds.getHeight() * 0.5f, 1.0f);
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        const int count = static_cast<int>(buttons.size());
        for (int i = 0; i < count; ++i)
        {
            const auto btnBounds = buttons[static_cast<size_t>(i)]->getBounds().toFloat().reduced(2.5f);
            const bool isActive = (i == selectedSegment);

            if (isActive)
            {
                const juce::Colour accentA = (i < static_cast<int>(accents.size()))
                                               ? accents[static_cast<size_t>(i)]
                                               : juce::Colour(0xff72d5e8);
                const juce::Colour accentB = (i < static_cast<int>(accents.size()))
                                               ? accents[static_cast<size_t>(i)].interpolatedWith(juce::Colour(0xffb185db), 0.35f)
                                               : juce::Colour(0xffb185db);

                juce::ColourGradient grad(accentA.withAlpha(0.22f), btnBounds.getX(), btnBounds.getCentreY(),
                                          accentB.withAlpha(0.22f), btnBounds.getRight(), btnBounds.getCentreY(), false);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(btnBounds, btnBounds.getHeight() * 0.5f);

                juce::ColourGradient borderGrad(accentA.withAlpha(0.85f), btnBounds.getX(), btnBounds.getCentreY(),
                                                accentB.withAlpha(0.85f), btnBounds.getRight(), btnBounds.getCentreY(), false);
                g.setGradientFill(borderGrad);
                g.drawRoundedRectangle(btnBounds, btnBounds.getHeight() * 0.5f, 1.1f);

                g.setColour(juce::Colour(0xfff4f6fb));
                g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
            }
            else
            {
                g.setColour(juce::Colour(0xff787e90));
                g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Regular")));
            }

            g.drawText(labels[i], btnBounds, juce::Justification::centred, false);
        }
    }

    void resized() override
    {
        const auto bounds = getLocalBounds();
        const int count = static_cast<int>(buttons.size());
        if (count == 0) return;

        const float segW = static_cast<float>(bounds.getWidth()) / static_cast<float>(count);
        for (int i = 0; i < count; ++i)
        {
            buttons[static_cast<size_t>(i)]->setBounds(
                static_cast<int>(std::round(static_cast<float>(i) * segW)),
                0,
                static_cast<int>(std::round(segW)),
                bounds.getHeight());
            buttons[static_cast<size_t>(i)]->setAlpha(0.0f);
        }
    }

private:
    juce::StringArray labels;
    juce::AudioProcessorValueTreeState& state;
    juce::String parameterId;
    std::vector<int> values;
    std::vector<juce::Colour> accents;
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    int selectedSegment { 0 };
};

} // namespace detector

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/DetectorTelemetry.h"
#include "../Parameters/DetectorParameters.h"
#include <vector>

namespace detector
{

struct KeyHistoryEntry
{
    juce::String keyName;
    juce::String timestamp;
    int confidence { 0 };
};

/**
 * Bottom-Left Key History Panel:
 * - Clock icon + "Key History" + "Clear" button
 * - Displays previously detected keys with timestamps
 */
class KeyHistoryComponent : public juce::Component
{
public:
    KeyHistoryComponent()
    {
        clearBtn.setButtonText("Clear");
        clearBtn.onClick = [this]()
        {
            entries.clear();
            repaint();
        };
        addAndMakeVisible(clearBtn);
    }

    void addEntryIfChanged(int rootNote, int scaleType, float confidence)
    {
        if (rootNote < 0 || rootNote >= 12)
            return;

        const juce::String keyStr = DetectorParameters::getNoteNames()[rootNote] + " " + scaleTypeToString(scaleType);
        if (!entries.empty() && entries.front().keyName == keyStr)
            return;

        const auto now = juce::Time::getCurrentTime();
        const juce::String timeStr = now.formatted("%H:%M:%S");

        entries.insert(entries.begin(), { keyStr, timeStr, static_cast<int>(std::round(confidence)) });
        if (entries.size() > 16)
            entries.resize(16);

        repaint();
    }

    void clearHistory()
    {
        entries.clear();
        repaint();
    }

    const std::vector<KeyHistoryEntry>& getEntries() const noexcept { return entries; }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Header: Clock icon + "Key History"
        const float hx = bounds.getX() + 12.0f;
        const float hy = bounds.getY() + 16.0f;
        drawClockIcon(g, hx + 6.0f, hy);

        g.setColour(juce::Colour(0xffd8dce6));
        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText("Key History", static_cast<int>(hx + 20.0f), static_cast<int>(hy - 10.0f),
                   120, 20, juce::Justification::centredLeft, false);

        // Entries list
        const float listTop = bounds.getY() + 36.0f;
        const float rowH = 26.0f;
        const int maxRows = std::max(1, static_cast<int>((bounds.getBottom() - listTop - 6.0f) / rowH));

        if (entries.empty())
        {
            g.setColour(juce::Colour(0xff5a5e6b));
            g.setFont(juce::Font(juce::FontOptions(12.0f)));
            g.drawText("No keys recorded yet",
                       static_cast<int>(bounds.getX() + 12.0f),
                       static_cast<int>(listTop + 14.0f),
                       static_cast<int>(bounds.getWidth() - 24.0f), 22,
                       juce::Justification::centredLeft, false);
            return;
        }

        for (int i = 0; i < std::min(static_cast<int>(entries.size()), maxRows); ++i)
        {
            const auto& entry = entries[static_cast<size_t>(i)];
            const auto rowRect = juce::Rectangle<float>(bounds.getX() + 10.0f,
                                                        listTop + static_cast<float>(i) * rowH,
                                                        bounds.getWidth() - 20.0f,
                                                        rowH - 3.0f);

            g.setColour(i == 0 ? juce::Colour(0xff1a1a1a) : juce::Colour(0xff111111));
            g.fillRoundedRectangle(rowRect, 6.0f);
            g.setColour(i == 0 ? juce::Colour(0xff303030) : juce::Colour(0xff1f1f1f));
            g.drawRoundedRectangle(rowRect, 6.0f, 1.0f);

            g.setColour(i == 0 ? juce::Colour(0xffffffff) : juce::Colour(0xff9a9ea9));
            g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle(i == 0 ? "Bold" : "Regular")));
            g.drawText(entry.keyName, rowRect.reduced(10.0f, 0.0f), juce::Justification::centredLeft, true);

            g.setColour(juce::Colour(0xff6f7380));
            g.setFont(juce::Font(juce::FontOptions(11.5f)));
            g.drawText(entry.timestamp, rowRect.reduced(10.0f, 0.0f), juce::Justification::centredRight, false);
        }
    }

    void resized() override
    {
        const auto b = getLocalBounds();
        clearBtn.setBounds(b.getRight() - 56, b.getY() + 6, 48, 22);
    }

private:
    static void drawClockIcon(juce::Graphics& g, float cx, float cy)
    {
        g.setColour(juce::Colour(0xffb4b8c4));
        g.drawEllipse(cx - 6.5f, cy - 6.5f, 13.0f, 13.0f, 1.3f);
        g.drawLine(cx, cy, cx, cy - 3.8f, 1.3f);
        g.drawLine(cx, cy, cx + 3.0f, cy + 1.5f, 1.3f);
    }

    juce::TextButton clearBtn;
    std::vector<KeyHistoryEntry> entries;
};

} // namespace detector

 #pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/DetectorTelemetry.h"
#include "../Parameters/DetectorParameters.h"
#include <array>
#include <cmath>

namespace detector
{

/**
 * Studio-Grade Soft-Aurora 2-Octave Piano Keyboard.
 * - Sleek dark graphite & obsidian keys with 3D bevels (mature, never childish)
 * - Soft, eye-friendly pastel-aurora LED accents on active scale notes
 * - Pearlescent white + soft aqua highlight on the detected Root Note
 */
class PianoKeyboardComponent : public juce::Component
{
public:
    explicit PianoKeyboardComponent(DetectorTelemetry& telemetryRef, int startMidi = 60, int octaves = 2)
        : telemetry(telemetryRef), baseMidiNote(startMidi), numOctaves(octaves)
    {
        targetKeyGlow.fill(0.0f);
        currentKeyGlow.fill(0.0f);
        liveNoteLevel.fill(0.0f);
    }

    void setOctaveRange(int startMidi, int octaves) noexcept
    {
        baseMidiNote = startMidi;
        numOctaves = juce::jlimit(1, 2, octaves);
        repaint();
    }

    void setHoverChordMask(uint16_t mask) noexcept
    {
        if (hoverChordMask != mask)
        {
            hoverChordMask = mask;
            repaint();
        }
    }

    std::function<void(int)> onNotePressed;
    std::function<void(int)> onNoteReleased;

    void mouseDown(const juce::MouseEvent& e) override
    {
        const int midi = hitTestMidiNote(e.position);
        if (midi >= 0)
        {
            pressedMidiNote = midi;
            if (onNotePressed) onNotePressed(midi);
            repaint();
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (pressedMidiNote >= 0)
        {
            if (onNoteReleased) onNoteReleased(pressedMidiNote);
            pressedMidiNote = -1;
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const int midi = hitTestMidiNote(e.position);
        if (midi != pressedMidiNote)
        {
            if (pressedMidiNote >= 0 && onNoteReleased)
                onNoteReleased(pressedMidiNote);
            pressedMidiNote = midi;
            if (pressedMidiNote >= 0 && onNotePressed)
                onNotePressed(pressedMidiNote);
            repaint();
        }
    }

    void updateTelemetry()
    {
        const int root = telemetry.detectedRootNote.load(std::memory_order_relaxed);
        const uint16_t mask = telemetry.scaleNoteMask.load(std::memory_order_relaxed);
        const bool audioActive = telemetry.isAudioActive.load(std::memory_order_relaxed);

        detectedRoot = root;
        const bool scaleNowActive = (mask != 0 && root >= 0);
        bool needsRepaint = (scaleNowActive != hasActiveScale);
        hasActiveScale = scaleNowActive;

        // Read real-time chroma energy (currently playing notes in audio/MIDI)
        std::array<float, 12> rawChroma {};
        float maxChroma = 0.0f;
        for (int pc = 0; pc < 12; ++pc)
        {
            const float c = telemetry.chromaEnergy[static_cast<size_t>(pc)].load(std::memory_order_relaxed);
            rawChroma[static_cast<size_t>(pc)] = c;
            if (c > maxChroma) maxChroma = c;
        }

        for (int pc = 0; pc < 12; ++pc)
        {
            const bool inScale = (mask & (1u << pc)) != 0;
            const bool isRoot = (root == pc);
            targetKeyGlow[static_cast<size_t>(pc)] = isRoot ? 1.0f : (inScale ? 0.55f : 0.0f);

            const float diff = targetKeyGlow[static_cast<size_t>(pc)] - currentKeyGlow[static_cast<size_t>(pc)];
            if (std::abs(diff) > 0.01f)
            {
                currentKeyGlow[static_cast<size_t>(pc)] += diff * 0.35f;
                needsRepaint = true;
            }
            else if (currentKeyGlow[static_cast<size_t>(pc)] != targetKeyGlow[static_cast<size_t>(pc)])
            {
                currentKeyGlow[static_cast<size_t>(pc)] = targetKeyGlow[static_cast<size_t>(pc)];
                needsRepaint = true;
            }

            // Highlight notes that are genuinely sounding right now (>= 42% of peak chroma)
            float targetLive = 0.0f;
            if ((audioActive || maxChroma > 0.08f) && maxChroma > 0.05f)
            {
                const float norm = rawChroma[static_cast<size_t>(pc)] / maxChroma;
                if (norm >= 0.42f)
                    targetLive = juce::jlimit(0.0f, 1.0f, (norm - 0.38f) / 0.62f);
            }

            const float prevLive = liveNoteLevel[static_cast<size_t>(pc)];
            const float coeff = (targetLive > prevLive) ? 0.55f : 0.28f;
            const float nextLive = prevLive + (targetLive - prevLive) * coeff;
            if (std::abs(nextLive - prevLive) > 0.015f)
            {
                liveNoteLevel[static_cast<size_t>(pc)] = (nextLive < 0.02f && targetLive == 0.0f) ? 0.0f : nextLive;
                needsRepaint = true;
            }
        }

        if (needsRepaint)
            repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        if (bounds.isEmpty())
            return;

        // Borderless floating 3D keys with top light-trail headroom & bottom stage reflection
        const auto keyBed = bounds.reduced(4.0f, 2.0f).withTrimmedTop(10.0f).withTrimmedBottom(6.0f);
        const int numWhiteKeys = numOctaves * 7;
        const float whiteW = keyBed.getWidth() / static_cast<float>(numWhiteKeys);
        const float whiteH = keyBed.getHeight();
        const float blackW = whiteW * 0.58f;
        const float blackH = whiteH * 0.58f;

        static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };

        // Vivid, pop-bright aurora palette on pure charcoal (rich saturation, crisp contrast)
        static constexpr uint32_t softNoteColors[12] = {
            0xff2ef2ff, // C  - Pop Electric Cyan
            0xff4ca8ff, // C# - Pop Cobalt Sky
            0xff6c7cff, // D  - Pop Indigo Blue
            0xff9f68ff, // D# - Pop Vivid Iris
            0xffcb62ff, // E  - Pop Neon Violet
            0xffff5ce0, // F  - Pop Hot Magenta
            0xffff549a, // F# - Pop Rose Pink
            0xffff6678, // G  - Pop Coral Red
            0xffff8f4c, // G# - Pop Tangerine
            0xffffcb47, // A  - Pop Solar Gold
            0xffc8f24b, // A# - Pop Electric Lime
            0xff38f5b2  // B  - Pop Emerald Mint
        };

        // 1. White Keys
        for (int w = 0; w < numWhiteKeys; ++w)
        {
            const int oct = w / 7;
            const int pc = whiteSemitones[w % 7];
            const int midiNote = baseMidiNote + oct * 12 + pc;
            const bool isPressed = (pressedMidiNote == midiNote);
            const bool isHoveredChord = ((hoverChordMask & (1u << pc)) != 0);
            const float live = isPressed ? 1.0f : std::max(liveNoteLevel[static_cast<size_t>(pc)], isHoveredChord ? 0.65f : 0.0f);
            const float glow = currentKeyGlow[static_cast<size_t>(pc)];
            const bool isRoot = (detectedRoot == pc);
            const bool isDisabled = (hasActiveScale && !isRoot && glow <= 0.12f && live <= 0.15f);
            const juce::Colour softCol(softNoteColors[pc]);

            // Physical 3D press sink (2.6px down when live/pressed)
            const float pressSink = live * 2.6f;
            const auto rect = juce::Rectangle<float>(
                keyBed.getX() + static_cast<float>(w) * whiteW + 2.0f,
                keyBed.getY() + (isDisabled ? 3.0f : pressSink),
                whiteW - 4.0f,
                whiteH - (isDisabled ? 6.0f : 3.0f));

            // Under-key ambient stage reflection when live/hovered
            if (live > 0.15f)
            {
                const auto refl = juce::Rectangle<float>(rect.getX() - 2.0f, rect.getBottom() + 1.0f, rect.getWidth() + 4.0f, 6.0f);
                g.setColour(softCol.withAlpha(0.32f * live));
                g.fillEllipse(refl);

                // Rising Soft-Aurora Light Trail above the active key
                const auto trail = juce::Rectangle<float>(rect.getX() + 3.0f, rect.getY() - 10.0f * live, rect.getWidth() - 6.0f, 10.0f * live + 2.0f);
                juce::ColourGradient trailGrad(softCol.withAlpha(0.0f), trail.getCentreX(), trail.getY(),
                                               softCol.withAlpha(0.52f * live), trail.getCentreX(), trail.getBottom(), false);
                g.setGradientFill(trailGrad);
                g.fillRoundedRectangle(trail, 2.0f);
            }

            if (!isDisabled)
            {
                const float shadowOff = 3.5f - pressSink * 0.7f;
                g.setColour(juce::Colour(0xa0000000));
                g.fillRoundedRectangle(rect.translated(0.0f, shadowOff), 4.5f);
            }

            if (live > 0.18f)
            {
                const juce::Colour hiCol = isRoot ? juce::Colour(0xffffffff)
                                                  : softCol.interpolatedWith(juce::Colour(0xffffffff), 0.42f * live);
                juce::ColourGradient grad(hiCol, rect.getCentreX(), rect.getY(),
                                          softCol.interpolatedWith(juce::Colour(0xff2a2d3a), 0.20f * (1.0f - live)),
                                          rect.getCentreX(), rect.getBottom(), false);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(rect, 4.5f);

                // 3D front thickness lip
                g.setColour(softCol.darker(0.45f).withAlpha(0.85f));
                g.fillRoundedRectangle(rect.getX(), rect.getBottom() - 3.5f, rect.getWidth(), 3.5f, 3.0f);

                // Top specular glass sheen
                g.setColour(juce::Colour(0x66ffffff));
                g.fillRect(rect.getX() + 3.0f, rect.getY() + 0.8f, rect.getWidth() - 6.0f, 1.2f);

                // Out-of-Scale / Borrowed Note Radar dot when an out-of-scale note sounds live
                if (hasActiveScale && !isRoot && glow <= 0.12f)
                {
                    g.setColour(juce::Colour(0xffff6644));
                    g.fillEllipse(rect.getCentreX() - 3.2f, rect.getY() + 5.0f, 6.4f, 6.4f);
                }
            }
            else if (isRoot)
            {
                juce::ColourGradient grad(juce::Colour(0xff383c4a), rect.getCentreX(), rect.getY(),
                                          juce::Colour(0xff262a36), rect.getCentreX(), rect.getBottom(), false);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(rect, 4.5f);
                g.setColour(juce::Colour(0xff1a1d26));
                g.fillRoundedRectangle(rect.getX(), rect.getBottom() - 3.5f, rect.getWidth(), 3.5f, 3.0f);
                g.setColour(juce::Colour(0x40ffffff));
                g.fillRect(rect.getX() + 3.0f, rect.getY() + 0.8f, rect.getWidth() - 6.0f, 1.0f);

                g.setColour(juce::Colour(0xfff4f8ff));
                g.fillRoundedRectangle(rect.getX() + 4.0f, rect.getBottom() - 7.5f,
                                       rect.getWidth() - 8.0f, 3.5f, 1.5f);
            }
            else if (glow > 0.12f)
            {
                juce::ColourGradient grad(juce::Colour(0xff272933).interpolatedWith(softCol, 0.14f),
                                          rect.getCentreX(), rect.getY(),
                                          juce::Colour(0xff1b1d24).interpolatedWith(softCol, 0.24f),
                                          rect.getCentreX(), rect.getBottom(), false);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(rect, 4.5f);
                g.setColour(juce::Colour(0xff121318));
                g.fillRoundedRectangle(rect.getX(), rect.getBottom() - 3.5f, rect.getWidth(), 3.5f, 3.0f);
                g.setColour(juce::Colour(0x28ffffff));
                g.fillRect(rect.getX() + 3.0f, rect.getY() + 0.8f, rect.getWidth() - 6.0f, 1.0f);

                g.setColour(softCol.withAlpha(0.95f));
                g.fillRoundedRectangle(rect.getX() + 5.0f, rect.getBottom() - 7.0f,
                                       rect.getWidth() - 10.0f, 3.0f, 1.4f);
            }
            else if (isDisabled)
            {
                g.setColour(juce::Colour(0xff080808));
                g.fillRoundedRectangle(rect, 4.5f);
            }
            else
            {
                juce::ColourGradient grad(juce::Colour(0xff222222), rect.getCentreX(), rect.getY(),
                                          juce::Colour(0xff141414), rect.getCentreX(), rect.getBottom(), false);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(rect, 4.5f);
                g.setColour(juce::Colour(0xff0d0d0d));
                g.fillRoundedRectangle(rect.getX(), rect.getBottom() - 3.0f, rect.getWidth(), 3.0f, 2.5f);
                g.setColour(juce::Colour(0x1cffffff));
                g.fillRect(rect.getX() + 3.0f, rect.getY() + 0.8f, rect.getWidth() - 6.0f, 1.0f);
            }

            // Note label
            const juce::Colour lblCol = (live > 0.25f) ? juce::Colour(0xff080808)
                                      : (isRoot ? juce::Colour(0xffffffff)
                                      : (glow > 0.12f ? softCol.withAlpha(0.96f)
                                      : (isDisabled ? juce::Colour(0xff222222) : juce::Colour(0xff5a5a5a))));
            g.setColour(lblCol);
            g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle((live > 0.25f || isRoot || glow > 0.12f) ? "Bold" : "Regular")));
            g.drawText(DetectorParameters::getNoteNames()[pc],
                       juce::Rectangle<float>(rect.getX(), rect.getBottom() - 20.0f, rect.getWidth(), 12.0f),
                       juce::Justification::centred, false);
        }

        // 2. Black Keys (Raised 3D Obsidian)
        static constexpr int blackOffsets[5] = { 0, 1, 3, 4, 5 };
        static constexpr int blackSemitones[5] = { 1, 3, 6, 8, 10 };

        for (int oct = 0; oct < numOctaves; ++oct)
        {
            for (int b = 0; b < 5; ++b)
            {
                const int pc = blackSemitones[b];
                const int midiNote = baseMidiNote + oct * 12 + pc;
                const bool isPressed = (pressedMidiNote == midiNote);
                const bool isHoveredChord = ((hoverChordMask & (1u << pc)) != 0);
                const float live = isPressed ? 1.0f : std::max(liveNoteLevel[static_cast<size_t>(pc)], isHoveredChord ? 0.65f : 0.0f);
                const float glow = currentKeyGlow[static_cast<size_t>(pc)];
                const bool isRoot = (detectedRoot == pc);
                const bool isDisabled = (hasActiveScale && !isRoot && glow <= 0.12f && live <= 0.15f);
                const juce::Colour softCol(softNoteColors[pc]);

                const int whiteIdx = oct * 7 + blackOffsets[b];
                const float bx = keyBed.getX() + (static_cast<float>(whiteIdx) + 1.0f) * whiteW - blackW * 0.5f;
                const float pressSink = live * 2.2f;
                const auto rect = juce::Rectangle<float>(bx, keyBed.getY() + (isDisabled ? 1.5f : pressSink), blackW, blackH);

                if (live > 0.15f)
                {
                    const auto trail = juce::Rectangle<float>(rect.getX() + 2.0f, rect.getY() - 9.0f * live, rect.getWidth() - 4.0f, 9.0f * live + 2.0f);
                    juce::ColourGradient trailGrad(softCol.withAlpha(0.0f), trail.getCentreX(), trail.getY(),
                                                   softCol.withAlpha(0.55f * live), trail.getCentreX(), trail.getBottom(), false);
                    g.setGradientFill(trailGrad);
                    g.fillRoundedRectangle(trail, 2.0f);
                }

                if (!isDisabled)
                {
                    g.setColour(juce::Colour(0xc0000000));
                    g.fillRoundedRectangle(rect.translated(0.8f, 3.5f - pressSink * 0.6f), 3.8f);
                }

                if (live > 0.18f)
                {
                    const juce::Colour hiCol = isRoot ? juce::Colour(0xffffffff) : softCol.interpolatedWith(juce::Colour(0xffffffff), 0.42f * live);
                    juce::ColourGradient grad(hiCol, rect.getCentreX(), rect.getY(),
                                              softCol, rect.getCentreX(), rect.getBottom(), false);
                    g.setGradientFill(grad);
                    g.fillRoundedRectangle(rect, 3.8f);
                    g.setColour(juce::Colour(0x60ffffff));
                    g.fillRect(rect.getX() + 2.5f, rect.getY() + 0.8f, rect.getWidth() - 5.0f, 1.0f);
                    if (hasActiveScale && !isRoot && glow <= 0.12f)
                    {
                        g.setColour(juce::Colour(0xffff6644));
                        g.fillEllipse(rect.getCentreX() - 2.6f, rect.getY() + 4.5f, 5.2f, 5.2f);
                    }
                }
                else if (isRoot)
                {
                    juce::ColourGradient grad(juce::Colour(0xff303542), rect.getCentreX(), rect.getY(),
                                              juce::Colour(0xff20242f), rect.getCentreX(), rect.getBottom(), false);
                    g.setGradientFill(grad);
                    g.fillRoundedRectangle(rect, 3.8f);
                    g.setColour(juce::Colour(0xffffffff));
                    g.fillEllipse(rect.getCentreX() - 3.0f, rect.getBottom() - 9.0f, 6.0f, 6.0f);
                }
                else if (glow > 0.12f)
                {
                    juce::ColourGradient grad(juce::Colour(0xff21232c), rect.getCentreX(), rect.getY(),
                                              juce::Colour(0xff171920), rect.getCentreX(), rect.getBottom(), false);
                    g.setGradientFill(grad);
                    g.fillRoundedRectangle(rect, 3.8f);
                    g.setColour(softCol.withAlpha(0.95f));
                    g.fillEllipse(rect.getCentreX() - 2.6f, rect.getBottom() - 8.5f, 5.2f, 5.2f);
                }
                else if (isDisabled)
                {
                    g.setColour(juce::Colour(0xff060606));
                    g.fillRoundedRectangle(rect, 3.8f);
                }
                else
                {
                    juce::ColourGradient grad(juce::Colour(0xff171717), rect.getCentreX(), rect.getY(),
                                              juce::Colour(0xff0c0c0c), rect.getCentreX(), rect.getBottom(), false);
                    g.setGradientFill(grad);
                    g.fillRoundedRectangle(rect, 3.8f);
                }
            }
        }
    }

private:
    int hitTestMidiNote(juce::Point<float> pos) const noexcept
    {
        const auto keyBed = getLocalBounds().toFloat().reduced(4.0f, 2.0f).withTrimmedTop(10.0f).withTrimmedBottom(6.0f);
        if (!keyBed.contains(pos))
            return -1;

        const int numWhiteKeys = numOctaves * 7;
        const float whiteW = keyBed.getWidth() / static_cast<float>(numWhiteKeys);
        const float blackW = whiteW * 0.58f;
        const float blackH = keyBed.getHeight() * 0.58f;

        static constexpr int blackOffsets[5] = { 0, 1, 3, 4, 5 };
        static constexpr int blackSemitones[5] = { 1, 3, 6, 8, 10 };
        for (int oct = 0; oct < numOctaves; ++oct)
        {
            for (int b = 0; b < 5; ++b)
            {
                const int whiteIdx = oct * 7 + blackOffsets[b];
                const float bx = keyBed.getX() + (static_cast<float>(whiteIdx) + 1.0f) * whiteW - blackW * 0.5f;
                if (juce::Rectangle<float>(bx, keyBed.getY(), blackW, blackH).contains(pos))
                    return baseMidiNote + oct * 12 + blackSemitones[b];
            }
        }

        static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const int wIdx = juce::jlimit(0, numWhiteKeys - 1, static_cast<int>((pos.x - keyBed.getX()) / whiteW));
        const int oct = wIdx / 7;
        return baseMidiNote + oct * 12 + whiteSemitones[wIdx % 7];
    }

    DetectorTelemetry& telemetry;
    int baseMidiNote { 60 };
    int numOctaves { 2 };
    int detectedRoot { -1 };
    int pressedMidiNote { -1 };
    uint16_t hoverChordMask { 0 };
    bool hasActiveScale { false };
    std::array<float, 12> targetKeyGlow {};
    std::array<float, 12> currentKeyGlow {};
    std::array<float, 12> liveNoteLevel {};
};

} // namespace detector

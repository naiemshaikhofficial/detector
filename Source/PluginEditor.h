#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "UI/DetectorLookAndFeel.h"
#include "UI/SegmentedPillComponent.h"
#include "UI/KeyHistoryComponent.h"
#include "UI/PianoKeyboardComponent.h"
#include "UI/AdvancedSettingsPanel.h"
#include "UI/LicensePanel.h"
#include <array>

namespace detector
{

/**
 * Vice-City Neon + Charcoal-Black Minimalistic UI for Producer Toy DETECTOR.
 * - Top Header: Producer Toy Mascot + Wordmark (Left), Cursive "Detector" Logo (Center), Info + Power On/Off (Right)
 * - Center: Strictly-clipped Vice-City Rainbow Neon Wings + Circular Neon Key Display ("C Minor" / "C Major")
 * - Scale & Notes Bar + Colorful 2-Octave Neon Piano Keyboard
 * - Theme-matched bottom controls
 */
class DetectorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     public juce::FileDragAndDropTarget,
                                     private juce::Timer
{
public:
    explicit DetectorAudioProcessorEditor(DetectorAudioProcessor&);
    ~DetectorAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void rebuildStaticBackdrop();
    void drawViceCityWings(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawCenterKeyRing(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawScaleAndNotesBar(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawScaleChordsStrip(juce::Graphics& g);
    void drawChordsAndRankedStrip(juce::Graphics& g);
    juce::File exportChordsToTempMidiFile() const;
    juce::File exportSingleChordToTempMidiFile(int rootNote, int quality, int bassNote) const;

    class ChordTimelineOverlay : public juce::Component
    {
    public:
        ChordTimelineOverlay(DetectorAudioProcessor& proc) : processor(proc)
        {
            clearBtn.setButtonText("Clear");
            clearBtn.onClick = [this]()
            {
                processor.getKeyEngine().clearChordHistory();
                repaint();
            };
            closeBtn.setButtonText("Close");
            closeBtn.onClick = [this]() { setVisible(false); };
            addAndMakeVisible(clearBtn);
            addAndMakeVisible(closeBtn);
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            g.setColour(juce::Colour(0xec080808));
            g.fillRoundedRectangle(b, 10.0f);
            g.setColour(juce::Colour(0xff2c2c2c));
            g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.1f);

            const auto& tel = processor.getTelemetry();
            const int cCount = std::min(DetectorTelemetry::kMaxChordSlots,
                                        tel.chordCount.load(std::memory_order_relaxed));

            g.setColour(juce::Colour(0xffffffff));
            g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
            g.drawText("CHORD TIMELINE (" + juce::String(cCount) + " / " + juce::String(DetectorTelemetry::kMaxChordSlots) + ")",
                       16, 12, 260, 22, juce::Justification::centredLeft, false);

            slotRects.clear();
            if (cCount == 0)
            {
                g.setColour(juce::Colour(0xff787e90));
                g.setFont(juce::Font(juce::FontOptions(12.0f)));
                g.drawText("Play audio or drop a file to record the song's chord timeline.",
                           getLocalBounds().reduced(16, 48), juce::Justification::centred, false);
                return;
            }

            const auto& noteNames = DetectorParameters::getNoteNames();
            int scaleRoot = tel.parentRootNote.load(std::memory_order_relaxed);
            if (scaleRoot < 0)
                scaleRoot = tel.detectedRootNote.load(std::memory_order_relaxed);

            const int cols = 8;
            const int padX = 16;
            const int topY = 46;
            const int gap = 6;
            const int cellW = (getWidth() - padX * 2 - gap * (cols - 1)) / cols;
            const int cellH = 42;

            // Chronological order: oldest (cCount - 1) -> newest (0)
            int idx = 0;
            for (int i = cCount - 1; i >= 0; --i)
            {
                const int rNote = tel.chordHistory[static_cast<size_t>(i)].rootNote.load(std::memory_order_relaxed);
                const int q     = tel.chordHistory[static_cast<size_t>(i)].quality.load(std::memory_order_relaxed);
                const int bNote = tel.chordHistory[static_cast<size_t>(i)].bassNote.load(std::memory_order_relaxed);
                if (rNote < 0 || rNote >= 12) continue;

                const int col = idx % cols;
                const int row = idx / cols;
                const auto rect = juce::Rectangle<int>(padX + col * (cellW + gap), topY + row * (cellH + gap), cellW, cellH);
                slotRects.push_back({ rect, rNote, q, bNote });

                const bool isLatest = (i == 0);
                g.setColour(isLatest ? juce::Colour(0x2272d5e8) : juce::Colour(0xff121212));
                g.fillRoundedRectangle(rect.toFloat(), 6.0f);
                g.setColour(isLatest ? juce::Colour(0x8872d5e8) : juce::Colour(0xff282828));
                g.drawRoundedRectangle(rect.toFloat(), 6.0f, 1.0f);

                const juce::String name = formatChordName(rNote, q, bNote, noteNames);
                const juce::String rn   = toRomanNumeral(rNote, q, scaleRoot);

                g.setColour(juce::Colour(0xff6f7380));
                g.setFont(juce::Font(juce::FontOptions(9.0f)));
                g.drawText(juce::String(idx + 1), rect.getX() + 5, rect.getY() + 3, 18, 12, juce::Justification::centredLeft, false);

                g.setColour(isLatest ? juce::Colour(0xffffffff) : juce::Colour(0xffd0d4e0));
                g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
                g.drawText(name, rect.getX() + 2, rect.getY() + 9, rect.getWidth() - 4, 18, juce::Justification::centred, true);

                if (rn.isNotEmpty())
                {
                    g.setColour(juce::Colour(0xff72d5e8).withAlpha(0.8f));
                    g.setFont(juce::Font(juce::FontOptions(9.5f)));
                    g.drawText(rn, rect.getX() + 2, rect.getY() + 26, rect.getWidth() - 4, 13, juce::Justification::centred, false);
                }
                ++idx;
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            for (const auto& s : slotRects)
            {
                if (s.rect.contains(e.getPosition()))
                {
                    processor.auditionChord(s.root, s.quality, s.bass);
                    return;
                }
            }
        }

        void resized() override
        {
            closeBtn.setBounds(getWidth() - 74, 10, 60, 24);
            clearBtn.setBounds(getWidth() - 140, 10, 58, 24);
        }

    private:
        struct SlotHit { juce::Rectangle<int> rect; int root; int quality; int bass; };
        DetectorAudioProcessor& processor;
        std::vector<SlotHit> slotRects;
        juce::TextButton clearBtn;
        juce::TextButton closeBtn;
    };

    class CircleOfFifthsOverlay : public juce::Component
    {
    public:
        explicit CircleOfFifthsOverlay(DetectorAudioProcessor& proc) : processor(proc)
        {
            closeBtn.setButtonText("Close");
            closeBtn.onClick = [this]() { setVisible(false); };
            addAndMakeVisible(closeBtn);
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            juce::ColourGradient cardGrad(juce::Colour(0xf4141414), b.getCentreX(), b.getCentreY(),
                                          juce::Colour(0xf4070707), b.getCentreX(), b.getBottom(), true);
            g.setGradientFill(cardGrad);
            g.fillRoundedRectangle(b, 12.0f);
            g.setColour(juce::Colour(0xff040404));
            g.drawRoundedRectangle(b.reduced(0.5f), 12.0f, 2.0f);
            g.setColour(juce::Colour(0x48eeeeee));
            g.drawRoundedRectangle(b.reduced(1.2f), 11.5f, 1.0f);

            g.setColour(juce::Colour(0xffffffff));
            g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
            g.drawText("CIRCLE OF FIFTHS", 16, 12, 200, 22, juce::Justification::centredLeft, false);

            const auto& tel = processor.getTelemetry();
            const int activeRoot = tel.detectedRootNote.load(std::memory_order_relaxed);
            const int activeScale = tel.detectedScaleType.load(std::memory_order_relaxed);
            const bool activeIsMinor = (activeScale == static_cast<int>(ScaleType::Minor)
                                     || activeScale == static_cast<int>(ScaleType::HarmonicMinor)
                                     || activeScale == static_cast<int>(ScaleType::MelodicMinor)
                                     || activeScale == static_cast<int>(ScaleType::Dorian)
                                     || activeScale == static_cast<int>(ScaleType::Phrygian)
                                     || activeScale == static_cast<int>(ScaleType::Asavari)
                                     || activeScale == static_cast<int>(ScaleType::Nahawand));

            static constexpr int kMajorOrder[12] = { 0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5 };
            static constexpr int kMinorOrder[12] = { 9, 4, 11, 6, 1, 8, 3, 10, 5, 0, 7, 2 };
            static constexpr uint32_t kAuroraWedge[12] = {
                0xff2ef2ff, 0xff4ca8ff, 0xff6c7cff, 0xff9f68ff, 0xffcb62ff, 0xffff5ce0,
                0xffff549a, 0xffff6678, 0xffff8f4c, 0xffffcb47, 0xffc8f24b, 0xff38f5b2
            };
            const auto& noteNames = DetectorParameters::getNoteNames();

            const float cx = b.getCentreX();
            const float cy = b.getCentreY() + 14.0f;
            const float rOuter = 104.0f;
            const float rMid   = 68.0f;
            const float rInner = 34.0f;

            // Subtle 3D outer ring shadow & bevel around the wheel
            g.setColour(juce::Colour(0xa0000000));
            g.drawEllipse(cx - rOuter - 2.0f, cy - rOuter - 2.0f, (rOuter + 2.0f) * 2.0f, (rOuter + 2.0f) * 2.0f, 4.0f);
            g.setColour(juce::Colour(0x30ffffff));
            g.drawEllipse(cx - rOuter - 1.0f, cy - rOuter - 1.0f, (rOuter + 1.0f) * 2.0f, (rOuter + 1.0f) * 2.0f, 1.0f);

            int activeStep = -1;
            for (int i = 0; i < 12; ++i)
            {
                if ((!activeIsMinor && kMajorOrder[i] == activeRoot) || (activeIsMinor && kMinorOrder[i] == activeRoot))
                {
                    activeStep = i;
                    break;
                }
            }

            hitZones.clear();
            const float stepAngle = juce::MathConstants<float>::twoPi / 12.0f;

            for (int i = 0; i < 12; ++i)
            {
                const float a0 = -juce::MathConstants<float>::halfPi + (static_cast<float>(i) - 0.5f) * stepAngle;
                const float a1 = a0 + stepAngle;
                const float aMid = 0.5f * (a0 + a1);
                const juce::Colour wedgeCol(kAuroraWedge[i]);

                const bool isNeighbor = (activeStep >= 0) && ((i == (activeStep + 1) % 12) || (i == (activeStep + 11) % 12));
                const bool majSel = (activeRoot == kMajorOrder[i] && !activeIsMinor);
                const bool minSel = (activeRoot == kMinorOrder[i] && activeIsMinor);
                const bool relMaj = (activeRoot == kMinorOrder[i] && activeIsMinor);
                const bool relMin = (activeRoot == kMajorOrder[i] && !activeIsMinor);

                // Outer Major Wedge
                {
                    juce::Path p;
                    p.addCentredArc(cx, cy, rOuter, rOuter, 0.0f, a0 + 0.025f, a1 - 0.025f, true);
                    p.addCentredArc(cx, cy, rMid + 2.0f, rMid + 2.0f, 0.0f, a1 - 0.025f, a0 + 0.025f, false);
                    p.closeSubPath();

                    const juce::Colour fill = majSel ? wedgeCol.withAlpha(0.32f)
                                            : (relMaj ? wedgeCol.withAlpha(0.16f)
                                            : (isNeighbor ? juce::Colour(0xff191919).interpolatedWith(wedgeCol, 0.08f)
                                                          : juce::Colour(0xff101010)));
                    g.setColour(fill);
                    g.fillPath(p);
                    g.setColour(majSel ? wedgeCol : (relMaj ? wedgeCol.withAlpha(0.65f) : juce::Colour(0xff232323)));
                    g.strokePath(p, juce::PathStrokeType(majSel ? 1.4f : 0.8f));

                    const float tx = cx + std::cos(aMid - juce::MathConstants<float>::halfPi) * ((rOuter + rMid) * 0.5f);
                    const float ty = cy + std::sin(aMid - juce::MathConstants<float>::halfPi) * ((rOuter + rMid) * 0.5f);
                    g.setColour(majSel ? juce::Colour(0xffffffff) : (isNeighbor ? wedgeCol.withAlpha(0.9f) : juce::Colour(0xffc8ccd8)));
                    g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle(majSel ? "Bold" : "Regular")));
                    g.drawText(noteNames[kMajorOrder[i]], static_cast<int>(tx - 16), static_cast<int>(ty - 9), 32, 18, juce::Justification::centred, false);
                    hitZones.push_back({ juce::Rectangle<float>(tx - 16, ty - 14, 32, 28), kMajorOrder[i], 0 });
                }

                // Inner Minor Wedge
                {
                    juce::Path p;
                    p.addCentredArc(cx, cy, rMid - 2.0f, rMid - 2.0f, 0.0f, a0 + 0.025f, a1 - 0.025f, true);
                    p.addCentredArc(cx, cy, rInner, rInner, 0.0f, a1 - 0.025f, a0 + 0.025f, false);
                    p.closeSubPath();

                    const juce::Colour fill = minSel ? wedgeCol.withAlpha(0.32f)
                                            : (relMin ? wedgeCol.withAlpha(0.16f)
                                            : (isNeighbor ? juce::Colour(0xff151515).interpolatedWith(wedgeCol, 0.06f)
                                                          : juce::Colour(0xff0b0b0b)));
                    g.setColour(fill);
                    g.fillPath(p);
                    g.setColour(minSel ? wedgeCol : (relMin ? wedgeCol.withAlpha(0.65f) : juce::Colour(0xff1e1e1e)));
                    g.strokePath(p, juce::PathStrokeType(minSel ? 1.4f : 0.8f));

                    const float tx = cx + std::cos(aMid - juce::MathConstants<float>::halfPi) * ((rMid + rInner) * 0.5f);
                    const float ty = cy + std::sin(aMid - juce::MathConstants<float>::halfPi) * ((rMid + rInner) * 0.5f);
                    g.setColour(minSel ? juce::Colour(0xffffffff) : (isNeighbor ? wedgeCol.withAlpha(0.85f) : juce::Colour(0xff8e94a4)));
                    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle(minSel ? "Bold" : "Regular")));
                    g.drawText(noteNames[kMinorOrder[i]] + "m", static_cast<int>(tx - 15), static_cast<int>(ty - 8), 30, 16, juce::Justification::centred, false);
                    hitZones.push_back({ juce::Rectangle<float>(tx - 14, ty - 11, 28, 22), kMinorOrder[i], 1 });
                }
            }

            // Center charcoal hub matching main detector ring
            g.setColour(juce::Colour(0xff090909));
            g.fillEllipse(cx - rInner + 2.0f, cy - rInner + 2.0f, (rInner - 2.0f) * 2.0f, (rInner - 2.0f) * 2.0f);
            g.setColour(juce::Colour(0x38ffffff));
            g.drawEllipse(cx - rInner + 2.0f, cy - rInner + 2.0f, (rInner - 2.0f) * 2.0f, (rInner - 2.0f) * 2.0f, 1.0f);

            if (activeRoot >= 0)
            {
                g.setColour(juce::Colour(0xffffffff));
                g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
                g.drawText(noteNames[activeRoot] + (activeIsMinor ? "m" : ""),
                           static_cast<int>(cx - 28), static_cast<int>(cy - 10), 56, 20, juce::Justification::centred, false);
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            const auto pt = e.position;
            for (const auto& hz : hitZones)
            {
                if (hz.area.contains(pt))
                {
                    processor.applySelectedScale(hz.root, hz.scaleType);
                    processor.auditionChord(hz.root, hz.scaleType == 1 ? static_cast<int>(ChordQuality::Minor)
                                                                       : static_cast<int>(ChordQuality::Major));
                    repaint();
                    return;
                }
            }
        }

        void resized() override
        {
            closeBtn.setBounds(getWidth() - 74, 10, 60, 24);
        }

    private:
        struct HitZone { juce::Rectangle<float> area; int root; int scaleType; };
        DetectorAudioProcessor& processor;
        std::vector<HitZone> hitZones;
        juce::TextButton closeBtn;
    };

    class ScaleSearchOverlay : public juce::Component
    {
    public:
        explicit ScaleSearchOverlay(DetectorAudioProcessor& proc) : processor(proc)
        {
            searchBox.setTextToShowWhenEmpty("Search scale (e.g. Dorian, Bhairav, Hijaz)...", juce::Colour(0xff6f7380));
            searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff101010));
            searchBox.setColour(juce::TextEditor::textColourId, juce::Colour(0xffffffff));
            searchBox.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff2c2c2c));
            searchBox.onTextChange = [this]() { repaint(); };
            addAndMakeVisible(searchBox);

            closeBtn.setButtonText("Close");
            closeBtn.onClick = [this]() { setVisible(false); };
            addAndMakeVisible(closeBtn);
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            g.setColour(juce::Colour(0xf2080808));
            g.fillRoundedRectangle(b, 12.0f);
            g.setColour(juce::Colour(0xff2c2c2c));
            g.drawRoundedRectangle(b.reduced(0.5f), 12.0f, 1.2f);

            g.setColour(juce::Colour(0xffffffff));
            g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
            g.drawText("SCALE SEARCH & PICKER (31 SCALES)", 16, 12, 280, 22, juce::Justification::centredLeft, false);

            // 12 Root Note pills
            const auto& noteNames = DetectorParameters::getNoteNames();
            rootRects.clear();
            const int pillW = 34;
            for (int r = 0; r < 12; ++r)
            {
                const auto rr = juce::Rectangle<int>(16 + r * (pillW + 4), 42, pillW, 24);
                rootRects.push_back(rr);
                const bool sel = (selectedRoot == r);
                g.setColour(sel ? juce::Colour(0x322ef2ff) : juce::Colour(0xff111111));
                g.fillRoundedRectangle(rr.toFloat(), 5.0f);
                g.setColour(sel ? juce::Colour(0xff2ef2ff) : juce::Colour(0xff282828));
                g.drawRoundedRectangle(rr.toFloat(), 5.0f, 1.0f);
                g.setColour(sel ? juce::Colour(0xffffffff) : juce::Colour(0xffb4b8c4));
                g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle(sel ? "Bold" : "Regular")));
                g.drawText(noteNames[r], rr, juce::Justification::centred, false);
            }

            // Filtered Scale Grid (up to 31 scales)
            scaleHits.clear();
            const juce::String q = searchBox.getText().trim().toLowerCase();
            int idx = 0;
            const int cols = 3;
            const int cellW = (getWidth() - 32 - (cols - 1) * 6) / cols;
            const int cellH = 22;
            const int startY = 108;

            for (int sIdx = 0; sIdx <= 30; ++sIdx)
            {
                const juce::String sName = scaleTypeToString(sIdx);
                if (q.isNotEmpty() && !sName.toLowerCase().contains(q))
                    continue;
                const int col = idx % cols;
                const int row = idx / cols;
                if (startY + (row + 1) * (cellH + 4) > getHeight() - 10)
                    break;
                const auto sr = juce::Rectangle<int>(16 + col * (cellW + 6), startY + row * (cellH + 4), cellW, cellH);
                scaleHits.push_back({ sr, sIdx });

                g.setColour(juce::Colour(0xff111111));
                g.fillRoundedRectangle(sr.toFloat(), 4.5f);
                g.setColour(juce::Colour(0xff242424));
                g.drawRoundedRectangle(sr.toFloat(), 4.5f, 1.0f);
                g.setColour(juce::Colour(0xffd0d4e0));
                g.setFont(juce::Font(juce::FontOptions(10.0f)));
                g.drawText(noteNames[selectedRoot] + " " + sName, sr.reduced(6, 0), juce::Justification::centredLeft, true);
                ++idx;
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            const auto pos = e.getPosition();
            for (int r = 0; r < static_cast<int>(rootRects.size()); ++r)
            {
                if (rootRects[static_cast<size_t>(r)].contains(pos))
                {
                    selectedRoot = r;
                    repaint();
                    return;
                }
            }
            for (const auto& sh : scaleHits)
            {
                if (sh.rect.contains(pos))
                {
                    processor.applySelectedScale(selectedRoot, sh.scaleType);
                    processor.auditionChord(selectedRoot, 0);
                    setVisible(false);
                    return;
                }
            }
        }

        void resized() override
        {
            closeBtn.setBounds(getWidth() - 74, 10, 60, 24);
            searchBox.setBounds(16, 74, getWidth() - 32, 26);
        }

    private:
        struct ScaleHit { juce::Rectangle<int> rect; int scaleType; };
        DetectorAudioProcessor& processor;
        int selectedRoot { 0 };
        juce::TextEditor searchBox;
        juce::TextButton closeBtn;
        std::vector<juce::Rectangle<int>> rootRects;
        std::vector<ScaleHit> scaleHits;
    };

    class InfoOverlay : public juce::Component
    {
    public:
        InfoOverlay()
        {
            closeBtn.setButtonText("Close");
            closeBtn.onClick = [this]() { setVisible(false); };
            addAndMakeVisible(closeBtn);
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            g.setColour(juce::Colour(0xd8050608));
            g.fillRoundedRectangle(b, 12.0f);

            const auto card = b.reduced(12.0f);
            juce::ColourGradient grad(juce::Colour(0xff0b0c10), card.getX(), card.getY(),
                                      juce::Colour(0xff050608), card.getX(), card.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(card, 12.0f);

            juce::ColourGradient borderGrad(juce::Colour(0xff00f0ff), card.getX(), card.getY(),
                                            juce::Colour(0xffff2ed1), card.getRight(), card.getBottom(), false);
            borderGrad.addColour(0.35, juce::Colour(0xff2d7eff));
            borderGrad.addColour(0.70, juce::Colour(0xff8b3dff));
            g.setGradientFill(borderGrad);
            g.drawRoundedRectangle(card, 12.0f, 1.3f);

            g.setColour(juce::Colour(0xffffffff));
            g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
            g.drawText("PRODUCER TOY  |  DETECTOR v1.0.0  -  USER GUIDE",
                       static_cast<int>(card.getX() + 18.0f),
                       static_cast<int>(card.getY() + 14.0f),
                       380, 24, juce::Justification::centredLeft, false);

            g.setColour(juce::Colour(0xffc0c4d2));
            g.setFont(juce::Font(juce::FontOptions(11.5f)));
            g.drawFittedText(
                "1. DETECT: Play audio/MIDI, click the center ring to rescan, click the split piano keys, or drop WAV/MP3/AIFF/FLAC/OGG/MID files.\n"
                "2. SCALE SEARCH & 5THS: Click 'Search' to pick any of 31 Western, Indian Raga & Arabic Maqam scales, or '5ths' for Circle of Fifths.\n"
                "3. SCALE CHORDS & TIMELINE: Left-click to hear, Shift/Right-click to add to progression or delete chords, Ctrl-click to multi-select.\n"
                "4. PERFORMANCE: 'Bind' (1-finger chords, right-click for Scale/Prog), 'White Keys' (play in-key), 'Voice Lead' (Smooth/Open/Drop 2).\n"
                "5. DRAG MIDI: Drag the 'DRAG MIDI' pill or any Scale Chord directly into your DAW Piano Roll.",
                card.reduced(18.0f, 46.0f).toNearestInt(),
                juce::Justification::topLeft, 12);
        }

        void resized() override
        {
            const auto card = getLocalBounds().reduced(12);
            closeBtn.setBounds(card.getRight() - 78, card.getY() + 14, 62, 24);
        }

    private:
        juce::TextButton closeBtn;
    };

    DetectorAudioProcessor& audioProcessor;
    DetectorLookAndFeel customLookAndFeel;

    juce::Image mascotImage;
    juce::Image producerToyLogo;
    juce::Image detectorScriptLogo;
    juce::Typeface::Ptr scriptTypeface;

    juce::TextButton powerBtn;
    juce::TextButton settingsBtn;
    juce::TextButton infoBtn;
    juce::TextButton lockBtn;
    juce::TextButton historyBtn;
    juce::TextButton centerKeyTriggerBtn;
    juce::TextButton bindBtn;
    juce::TextButton whiteKeysBtn;
    juce::TextButton voiceLeadBtn;
    juce::TextButton timelineBtn;
    juce::TextButton fifthsBtn;
    juce::TextButton searchBtn;
    juce::TextButton licenseBtn;
    juce::TextButton soundBtn;
    juce::TextButton relativeModeBtn;
    juce::TextButton variationBtn;

    SegmentedPillComponent modeSelector;
    juce::ComboBox scalePrefBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scalePrefAttach;
    SegmentedPillComponent majorMinorSelector;

    PianoKeyboardComponent pianoLeft;
    PianoKeyboardComponent pianoRight;
    KeyHistoryComponent historyOverlay;
    AdvancedDrawerOverlay advancedOverlay;
    ChordTimelineOverlay timelineOverlay;
    CircleOfFifthsOverlay fifthsOverlay;
    ScaleSearchOverlay searchOverlay;
    InfoOverlay infoOverlay;
    std::unique_ptr<detector::ui::LicensePanel> licenseOverlay;

    juce::Rectangle<int> scaleBarBounds;
    juce::Rectangle<int> chordsStripBounds;
    juce::Rectangle<int> scaleChordsStripBounds;
    juce::Rectangle<int> dragMidiBounds;
    juce::Rectangle<int> relativeScaleChipRect;
    juce::Rectangle<int> ringRepaintBounds;
    juce::Rectangle<int> leftRailBounds;
    juce::Rectangle<int> rightRailBounds;
    juce::Image staticBackdrop;
    std::array<juce::Rectangle<int>, 6> chordSlotRects {};
    std::array<juce::Rectangle<int>, 7> scaleChordSlotRects {};
    std::array<DiatonicChordInfo, 7> currentDiatonicChords {};
    int currentDiatonicCount { 0 };
    int chordVariationMode { 0 }; // 0=Triad, 1=7th, 2=9th, 3=Inv1, 4=Inv2
    bool showRelativeChords { false };
    int midiExportMode { 0 };     // 0=Notes+Chords, 1=Notes Only, 2=Chords Only
    int displaySingleMidiNote { -1 };
    int dragDiatonicIdx { -1 };
    std::array<bool, DetectorTelemetry::kMaxChordSlots> selectedChords {};
    std::array<juce::Rectangle<int>, 3> rankedScaleRects {};
    int displayRoot { -1 };
    int displayScale { 0 };
    int displayParentRoot { -1 };
    int displayParentScale { 0 };
    float smoothedLevel { 0.0f };
    float smoothedLevelL { 0.0f };
    float smoothedLevelR { 0.0f };
    float railWavePhase { 0.0f };
    float scanPhase { 0.0f };
    float scanAngle { 0.0f };
    float handleExtend { 0.25f };
    float dotClockAccum { 0.0f };
    int dotStep { 0 };
    bool isRootLocked { false };
    bool isPoweredOn { true };
    bool isBindOn { false };
    bool isWhiteKeysOn { false };
    bool isVoiceLeadOn { false };
    bool isAudioActive { false };
    bool isCapturing { false };
    bool isFileDragHover { false };
    bool midiDragStarted { false };
    uint32_t lastSeenGeneration { 0 };
    uint32_t lastSeenChordGen { 0 };
    std::array<float, DetectorTelemetry::kNumSpectrumBands> smoothedSpectrum {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DetectorAudioProcessorEditor)
};

} // namespace detector

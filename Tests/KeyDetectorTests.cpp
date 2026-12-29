#include "../Source/DSP/KeyDetectorEngine.h"
#include "../Source/Parameters/DetectorParameters.h"
#include <cmath>
#include <iostream>
#include <vector>
#include <random>

using namespace detector;

namespace
{
    float midiToFreq(int midi)
    {
        return 440.0f * std::pow(2.0f, (static_cast<float>(midi) - 69.0f) / 12.0f);
    }

    void addHarmonicTone(std::vector<float>& buf, int startSample, int numSamples, double sr,
                         float freq, float amp, int numHarmonics, bool vibrato = false)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const int idx = startSample + i;
            if (idx >= static_cast<int>(buf.size())) break;

            const double t = static_cast<double>(i) / sr;
            const double env = std::min(1.0, t / 0.02) * std::min(1.0, static_cast<double>(numSamples - i) / (0.04 * sr));
            const float vib = vibrato ? (1.0f + 0.008f * std::sin(2.0f * 3.14159265f * 5.5f * static_cast<float>(t))) : 1.0f;

            float s = 0.0f;
            for (int h = 1; h <= numHarmonics; ++h)
            {
                const float hAmp = 1.0f / static_cast<float>(h);
                s += hAmp * std::sin(2.0f * 3.14159265f * (freq * vib * static_cast<float>(h)) * static_cast<float>(t));
            }
            buf[static_cast<size_t>(idx)] += static_cast<float>(env) * amp * s;
        }
    }

    void addChord(std::vector<float>& buf, int startSample, int numSamples, double sr,
                  const std::vector<int>& midiNotes, float amp, int harmonics = 4)
    {
        for (int m : midiNotes)
            addHarmonicTone(buf, startSample, numSamples, sr, midiToFreq(m), amp / static_cast<float>(midiNotes.size()), harmonics);
    }

    void addPercussionLoop(std::vector<float>& buf, double sr, float amp)
    {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        const int beatSamples = static_cast<int>(sr * 0.5);

        for (size_t i = 0; i < buf.size(); ++i)
        {
            const int beatPos = static_cast<int>(i % static_cast<size_t>(beatSamples));
            const float t = static_cast<float>(beatPos) / static_cast<float>(sr);

            // Kick pitch drop + snare/hat broadband noise
            const float kickEnv = std::exp(-t * 28.0f);
            const float kickFreq = 50.0f + 110.0f * std::exp(-t * 40.0f);
            const float kick = kickEnv * std::sin(2.0f * 3.14159265f * kickFreq * t);

            const float hatEnv = std::exp(-static_cast<float>(i % static_cast<size_t>(beatSamples / 2)) / static_cast<float>(sr) * 45.0f);
            const float noise = dist(rng) * hatEnv * 0.7f;

            buf[i] += amp * (kick * 0.6f + noise * 0.8f);
        }
    }

    bool checkKey(const char* testName, const KeyAnalysisResult& res, int expectedRoot, int expectedScale)
    {
        const auto& notes = DetectorParameters::getNoteNames();
        const juce::String got = (res.rootNote >= 0) ? (notes[res.rootNote] + " " + scaleTypeToString(res.scaleType)) : "None";
        const juce::String exp = notes[expectedRoot] + " " + scaleTypeToString(expectedScale);

        const bool pass = res.valid && !res.isLowTonalContent && (res.rootNote == expectedRoot) && (res.scaleType == expectedScale);
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] " << testName
                  << " | Expected: " << exp
                  << " | Got: " << got
                  << " | Conf: " << static_cast<int>(res.confidencePercent) << "%"
                  << " | Tonality: " << res.tonalityScore << "\n";
        return pass;
    }
} // namespace

int main()
{
    constexpr double sr = 44100.0;
    constexpr int numSamples = static_cast<int>(sr * 2.5);
    DetectorTelemetry telemetry;
    KeyDetectorEngine engine(telemetry);
    KeyDetectionConfig cfg;

    int failures = 0;

    // 1. Solo Vocals (A Minor: A4, C5, B4, E5, D5, C5, A4)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int melody[6] = { 69, 72, 71, 76, 74, 69 }; // A4, C5, B4, E5, D5, A4
        const int step = numSamples / 6;
        for (int i = 0; i < 6; ++i)
            addHarmonicTone(buf, i * step, step, sr, midiToFreq(melody[i]), 0.45f, 5, true);
        if (!checkKey("1. Solo Vocals (A Minor)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 9, 1))
            ++failures;
    }

    // 2. Piano Chords (C Major: C - F - G - C)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int step = numSamples / 4;
        addChord(buf, 0 * step, step, sr, { 48, 60, 64, 67 }, 0.6f, 6); // C
        addChord(buf, 1 * step, step, sr, { 53, 65, 69, 72 }, 0.6f, 6); // F
        addChord(buf, 2 * step, step, sr, { 55, 67, 71, 74 }, 0.6f, 6); // G
        addChord(buf, 3 * step, step, sr, { 48, 60, 64, 67 }, 0.6f, 6); // C
        if (!checkKey("2. Piano Chords (C Major)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 0, 0))
            ++failures;
    }

    // 3. Guitar Recordings (G Major: G - C - D - G)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int step = numSamples / 4;
        addChord(buf, 0 * step, step, sr, { 43, 55, 59, 62, 67 }, 0.6f, 5); // G
        addChord(buf, 1 * step, step, sr, { 48, 55, 60, 64 }, 0.6f, 5);     // C
        addChord(buf, 2 * step, step, sr, { 50, 57, 62, 66 }, 0.6f, 5);     // D
        addChord(buf, 3 * step, step, sr, { 43, 55, 59, 62, 67 }, 0.6f, 5); // G
        if (!checkKey("3. Guitar Chords (G Major)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 7, 0))
            ++failures;
    }

    // 4. Bass Recordings (F# Minor bassline: F#1, A1, C#2, E2, F#1)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int bass[5] = { 30, 33, 37, 40, 30 }; // F#1, A1, C#2, E2, F#1
        const int step = numSamples / 5;
        for (int i = 0; i < 5; ++i)
            addHarmonicTone(buf, i * step, step, sr, midiToFreq(bass[i]), 0.55f, 4, false);
        if (!checkKey("4. Bass Recording (F# Minor)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 6, 1))
            ++failures;
    }

    // 5. Synth Melodies (D Minor: Dm - Bb - C - Dm)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int step = numSamples / 4;
        addChord(buf, 0 * step, step, sr, { 50, 62, 65, 69 }, 0.55f, 7); // Dm
        addChord(buf, 1 * step, step, sr, { 46, 58, 62, 65 }, 0.55f, 7); // Bb
        addChord(buf, 2 * step, step, sr, { 48, 60, 64, 67 }, 0.55f, 7); // C
        addChord(buf, 3 * step, step, sr, { 50, 62, 65, 69 }, 0.55f, 7); // Dm
        if (!checkKey("5. Synth Melody (D Minor)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 2, 1))
            ++failures;
    }

    // 6. Full Musical Mix (E Major: E - B - C#m - A + light percussion)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int step = numSamples / 4;
        addChord(buf, 0 * step, step, sr, { 40, 52, 56, 59, 64 }, 0.55f, 5); // E
        addChord(buf, 1 * step, step, sr, { 47, 54, 59, 63 }, 0.55f, 5);     // B
        addChord(buf, 2 * step, step, sr, { 49, 56, 61, 64 }, 0.55f, 5);     // C#m
        addChord(buf, 3 * step, step, sr, { 45, 52, 57, 61 }, 0.55f, 5);     // A
        addPercussionLoop(buf, sr, 0.15f);
        if (!checkKey("6. Full Musical Mix (E Major)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 4, 0))
            ++failures;
    }

    // 7. Drum Loops (must still report low confidence without crashing or faking 90%+)
    {
        std::vector<float> buf(numSamples, 0.0f);
        addPercussionLoop(buf, sr, 0.8f);
        const auto res = engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg);
        const bool pass = res.valid && res.isLowTonalContent && (res.confidencePercent < 50.0f);
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 7. Drum Loop (Low Confidence)"
                  << " | isLowTonal: " << (res.isLowTonalContent ? "true" : "false")
                  << " | Conf: " << static_cast<int>(res.confidencePercent) << "%"
                  << " | Tonality: " << res.tonalityScore << "\n";
        if (!pass) ++failures;
    }

    // 8. Silence / No-Input (must report invalid / no key)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const auto res = engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg);
        const bool pass = !res.valid && (res.rootNote == -1);
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 8. Silent Audio (No Input)"
                  << " | valid: " << (res.valid ? "true" : "false")
                  << " | root: " << res.rootNote << "\n";
        if (!pass) ++failures;
    }

    // 9. Quiet Breathy Solo Flute (-33 dB, C Minor: C5, Eb5, D5, G5, F5, Eb5, C5)
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int fluteNotes[7] = { 72, 75, 74, 79, 77, 75, 72 };
        const int step = numSamples / 7;
        for (int i = 0; i < 7; ++i)
            addHarmonicTone(buf, i * step, step, sr, midiToFreq(fluteNotes[i]), 0.022f, 2, true); // ~-33 dB
        // Add subtle breath air noise
        std::mt19937 rng(123);
        std::uniform_real_distribution<float> breath(-0.0015f, 0.0015f);
        for (float& s : buf) s += breath(rng);
        if (!checkKey("9. Quiet Breathy Flute (-33 dB C Minor)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 0, 1))
            ++failures;
    }

    // 10. All World Scales: D Hijaz (D, Eb, F#, G, A, Bb, C, D) with tonic emphasis on D
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int hijaz[8] = { 62, 63, 66, 62, 67, 69, 70, 62 }; // D-centered Hijaz phrase
        const int step = numSamples / 8;
        for (int i = 0; i < 8; ++i)
            addHarmonicTone(buf, i * step, step, sr, midiToFreq(hijaz[i]), 0.45f, 4, false);
        KeyDetectionConfig worldCfg = cfg;
        worldCfg.scalePreference = 1; // All World Scales
        if (!checkKey("10. World Scale (D Hijaz)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, worldCfg), 2, static_cast<int>(ScaleType::Hijaz)))
            ++failures;
    }

    // 11. Real-Time Background Thread Test (Auto mode + Manual Analyze via pushAudioSamples)
    {
        DetectorTelemetry rtTel;
        KeyDetectorEngine rtEngine(rtTel);
        rtEngine.prepare(sr, 512);
        KeyDetectionConfig rtCfg;
        rtCfg.detectionMode = 0; // Auto
        rtEngine.updateConfig(rtCfg);

        std::vector<float> buf(numSamples, 0.0f);
        const int step = numSamples / 4;
        addChord(buf, 0 * step, step, sr, { 49, 61, 64, 68 }, 0.55f, 5); // C#m
        addChord(buf, 1 * step, step, sr, { 45, 57, 61, 64 }, 0.55f, 5); // A
        addChord(buf, 2 * step, step, sr, { 47, 59, 63, 66 }, 0.55f, 5); // B
        addChord(buf, 3 * step, step, sr, { 49, 61, 64, 68 }, 0.55f, 5); // C#m

        // Feed in 512-sample blocks like a real DAW
        for (int pos = 0; pos < numSamples; pos += 512)
        {
            const int n = std::min(512, numSamples - pos);
            rtEngine.pushAudioSamples(buf.data() + pos, n);
        }

        // Wait up to 500ms for background thread
        for (int w = 0; w < 20 && rtTel.detectedRootNote.load() < 0; ++w)
            juce::Thread::sleep(25);

        const int autoRoot = rtTel.detectedRootNote.load();
        const int autoScale = rtTel.detectedScaleType.load();

        // Now test Manual Analyze on the buffered audio
        rtCfg.detectionMode = 1; // Manual
        rtEngine.updateConfig(rtCfg);
        rtTel.detectedRootNote.store(-1);
        rtEngine.triggerManualAnalysis();

        for (int w = 0; w < 20 && rtTel.detectedRootNote.load() < 0; ++w)
            juce::Thread::sleep(25);

        const int manRoot = rtTel.detectedRootNote.load();
        const int manScale = rtTel.detectedScaleType.load();
        const bool pass = (autoRoot == 1 && autoScale == 1 && manRoot == 1 && manScale == 1);
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 11. Real-Time Thread (C# Minor Auto & Manual)"
                  << " | Auto: " << autoRoot << "/" << autoScale
                  << " | Manual: " << manRoot << "/" << manScale << "\n";
        if (!pass) ++failures;
    }

    // 12. Detuned +25 cents (A4 = 446.4 Hz) C Minor Melody
    {
        std::vector<float> buf(numSamples, 0.0f);
        const int notes[6] = { 60, 63, 62, 67, 65, 60 }; // C4, Eb4, D4, G4, F4, C4
        const int step = numSamples / 6;
        const float detuneRatio = std::pow(2.0f, 0.25f / 12.0f); // +25 cents sharp
        for (int i = 0; i < 6; ++i)
            addHarmonicTone(buf, i * step, step, sr, midiToFreq(notes[i]) * detuneRatio, 0.45f, 5, true);
        if (!checkKey("12. Detuned +25 cents (C Minor)", engine.analyzeOfflineBuffer(buf.data(), numSamples, sr, cfg), 0, 1))
            ++failures;
    }

    // 13. Direct MIDI Chroma + Top Ranked Compatible Scales (C Minor / Eb Major)
    {
        std::array<float, 12> mChroma {};
        std::array<float, 12> mBass {};
        // C, D, Eb, F, G, Ab, Bb
        for (int pc : { 0, 2, 3, 5, 7, 8, 10 })
            mChroma[static_cast<size_t>(pc)] = 1.0f;
        mChroma[0] = 1.4f;
        mBass[0]   = 1.0f;
        const auto res = engine.analyzeChromaDirect(mChroma, mBass, cfg);
        const bool pass = res.valid && res.rootNote == 0 && res.scaleType == 1
                       && res.topScales[0].rootNote == 0
                       && res.topScales[1].rootNote >= 0;
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 13. MIDI Chroma & Top Ranked Scales (C Minor)"
                  << " | #1: " << res.topScales[0].rootNote << "/" << res.topScales[0].scaleType
                  << " (" << res.topScales[0].matchedNotes << "/" << res.topScales[0].totalNotes << ")"
                  << " | #2: " << res.topScales[1].rootNote << "/" << res.topScales[1].scaleType << "\n";
        if (!pass) ++failures;
    }

    // 14. Indian Ragas: Raga Bhairav in C (C, Db, E, F, G, Ab, B) -> Parent Root: C Major
    {
        std::array<float, 12> rChroma {};
        std::array<float, 12> rBass {};
        for (int pc : { 0, 1, 4, 5, 7, 8, 11 })
            rChroma[static_cast<size_t>(pc)] = 1.0f;
        rChroma[0] = 1.4f;
        rBass[0] = 1.0f;
        KeyDetectionConfig ragaCfg = cfg;
        ragaCfg.scalePreference = 3; // Indian Ragas
        const auto res = engine.analyzeChromaDirect(rChroma, rBass, ragaCfg);
        const bool pass = res.valid && res.rootNote == 0 && res.scaleType == static_cast<int>(ScaleType::Bhairav)
                       && res.parentRootNote == 0 && res.parentScaleType == 0;
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 14. Indian Ragas (C Bhairav -> Root C Major)"
                  << " | Got: " << res.rootNote << "/" << res.scaleType
                  << " | Root: " << res.parentRootNote << "/" << res.parentScaleType << "\n";
        if (!pass) ++failures;
    }

    // 15. Arabic Maqams: G Hijaz (G, Ab, B, C, D, Eb, F) -> Parent Root: C Minor
    {
        std::array<float, 12> aChroma {};
        std::array<float, 12> aBass {};
        for (int pc : { 7, 8, 11, 0, 2, 3, 5 })
            aChroma[static_cast<size_t>(pc)] = 1.0f;
        aChroma[7] = 1.4f;
        aBass[7] = 1.0f;
        KeyDetectionConfig arabCfg = cfg;
        arabCfg.scalePreference = 4; // Arabic Maqams
        const auto res = engine.analyzeChromaDirect(aChroma, aBass, arabCfg);
        const bool pass = res.valid && res.rootNote == 7 && res.scaleType == static_cast<int>(ScaleType::Hijaz)
                       && res.parentRootNote == 0 && res.parentScaleType == 1;
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 15. Arabic Maqams (G Hijaz -> Root C Minor)"
                  << " | Got: " << res.rootNote << "/" << res.scaleType
                  << " | Root: " << res.parentRootNote << "/" << res.parentScaleType << "\n";
        if (!pass) ++failures;
    }

    // 16. Global Root Scale Locking: B Major loop (B - E - G#m - F# - B) must lock B Major (11/0) and stay locked
    {
        DetectorTelemetry lockTel;
        KeyDetectorEngine lockEngine(lockTel);
        lockEngine.prepare(sr, 512);
        KeyDetectionConfig lockCfg = cfg;
        lockCfg.detectionMode = 0; // Auto
        lockEngine.updateConfig(lockCfg);

        std::vector<float> loopBuf(numSamples, 0.0f);
        const int step = numSamples / 5;
        addChord(loopBuf, 0 * step, step, sr, { 47, 59, 63, 66 }, 0.60f, 5); // B
        addChord(loopBuf, 1 * step, step, sr, { 40, 52, 56, 59 }, 0.55f, 5); // E
        addChord(loopBuf, 2 * step, step, sr, { 44, 56, 59, 63 }, 0.50f, 5); // G#m (passing relative minor)
        addChord(loopBuf, 3 * step, step, sr, { 42, 54, 58, 61 }, 0.55f, 5); // F#
        addChord(loopBuf, 4 * step, step, sr, { 47, 59, 63, 66 }, 0.60f, 5); // B

        for (int passIdx = 0; passIdx < 2; ++passIdx)
        {
            for (int pos = 0; pos < numSamples; pos += 512)
                lockEngine.pushAudioSamples(loopBuf.data() + pos, std::min(512, numSamples - pos));
        }

        for (int w = 0; w < 30 && lockTel.parentRootNote.load() < 0; ++w)
            juce::Thread::sleep(25);

        const int lockedRoot  = lockTel.parentRootNote.load();
        const int lockedScale = lockTel.parentScaleType.load();

        // Feed a brief 0.5s G#m passing chord; locked Global Root Scale must STAY B Major (11/0)
        std::vector<float> passingBuf(static_cast<int>(sr * 0.5), 0.0f);
        addChord(passingBuf, 0, static_cast<int>(passingBuf.size()), sr, { 44, 56, 59, 63 }, 0.55f, 5);
        for (int pos = 0; pos < static_cast<int>(passingBuf.size()); pos += 512)
            lockEngine.pushAudioSamples(passingBuf.data() + pos, std::min(512, static_cast<int>(passingBuf.size()) - pos));
        juce::Thread::sleep(120);

        const int afterRoot  = lockTel.parentRootNote.load();
        const int afterScale = lockTel.parentScaleType.load();
        const bool pass = (lockedRoot == 11 && lockedScale == 0 && afterRoot == 11 && afterScale == 0);
        std::cout << "[" << (pass ? "PASS" : "FAIL") << "] 16. Global Root Scale Lock (B Major Loop)"
                  << " | Locked: " << lockedRoot << "/" << lockedScale
                  << " | After Passing G#m: " << afterRoot << "/" << afterScale << "\n";
        if (!pass) ++failures;

        // 17. New Loop After 0.7s Silence Gap -> must reset & lock fresh C Minor (0/1)
        std::vector<float> silBuf(static_cast<int>(sr * 0.75), 0.0f);
        for (int pos = 0; pos < static_cast<int>(silBuf.size()); pos += 512)
            lockEngine.pushAudioSamples(silBuf.data() + pos, std::min(512, static_cast<int>(silBuf.size()) - pos));
        juce::Thread::sleep(80);

        std::vector<float> cmBuf(numSamples, 0.0f);
        const int cStep = numSamples / 4;
        addChord(cmBuf, 0 * cStep, cStep, sr, { 48, 60, 63, 67 }, 0.60f, 5); // Cm
        addChord(cmBuf, 1 * cStep, cStep, sr, { 41, 53, 56, 60 }, 0.55f, 5); // Fm
        addChord(cmBuf, 2 * cStep, cStep, sr, { 43, 55, 58, 62 }, 0.55f, 5); // Gm
        addChord(cmBuf, 3 * cStep, cStep, sr, { 48, 60, 63, 67 }, 0.60f, 5); // Cm
        for (int pos = 0; pos < numSamples; pos += 512)
            lockEngine.pushAudioSamples(cmBuf.data() + pos, std::min(512, numSamples - pos));

        for (int w = 0; w < 30 && lockTel.parentRootNote.load() != 0; ++w)
            juce::Thread::sleep(25);

        const int freshRoot  = lockTel.parentRootNote.load();
        const int freshScale = lockTel.parentScaleType.load();
        const bool pass17 = (freshRoot == 0 && freshScale == 1);
        std::cout << "[" << (pass17 ? "PASS" : "FAIL") << "] 17. Fresh Root After Silence Gap (C Minor)"
                  << " | Fresh Root: " << freshRoot << "/" << freshScale << "\n";
        if (!pass17) ++failures;
    }

    // 18. Rich Chords & Slash Bass Inversion Detection (G/B & Cmaj9)
    {
        DetectorTelemetry cTel;
        KeyDetectorEngine cEng(cTel);
        cEng.prepare(sr, 512);
        KeyDetectionConfig cCfg;
        cCfg.detectionMode = 0;
        cCfg.scalePreference = 0;
        cCfg.windowSizeIdx = 2;
        cCfg.smoothingIdx = 0;
        cEng.updateConfig(cCfg);

        // G/B: warm B2 (47) bass + clear G4(67), B4(71), D5(74) upper triad
        std::vector<float> gbBuf(static_cast<int>(sr * 1.2), 0.0f);
        addHarmonicTone(gbBuf, 0, static_cast<int>(gbBuf.size()), sr, midiToFreq(47), 0.35f, 2);
        addChord(gbBuf, 0, static_cast<int>(gbBuf.size()), sr, { 67, 71, 74 }, 0.65f, 4);
        for (int pos = 0; pos < static_cast<int>(gbBuf.size()); pos += 512)
            cEng.pushAudioSamples(gbBuf.data() + pos, std::min(512, static_cast<int>(gbBuf.size()) - pos));

        for (int w = 0; w < 30 && cTel.chordHistory[0].bassNote.load() < 0; ++w)
            juce::Thread::sleep(25);

        const int cRoot = cTel.chordHistory[0].rootNote.load();
        const int cBass = cTel.chordHistory[0].bassNote.load();
        const bool pass18 = (cTel.chordCount.load() > 0 && cRoot == 7 && cBass == 11);
        std::cout << "[" << (pass18 ? "PASS" : "FAIL") << "] 18. Slash Chord Detection (G/B)"
                  << " | Root: " << cRoot << " | Bass: " << cBass << "\n";
        if (!pass18) ++failures;
    }

    // 19. Roman Numerals & Slash Chord Name Formatting
    {
        const auto& nn = DetectorParameters::getNoteNames();
        const juce::String slashName = formatChordName(7, static_cast<int>(ChordQuality::Major), 11, nn);
        const juce::String rnI   = toRomanNumeral(0, static_cast<int>(ChordQuality::Major), 0);
        const juce::String rnvi  = toRomanNumeral(9, static_cast<int>(ChordQuality::Minor), 0);
        const juce::String rnIV  = toRomanNumeral(5, static_cast<int>(ChordQuality::Major), 0);
        const juce::String rnV7  = toRomanNumeral(7, static_cast<int>(ChordQuality::Dom7), 0);
        const juce::String rniio = toRomanNumeral(2, static_cast<int>(ChordQuality::Dim), 0);
        const bool pass19 = (slashName == "G/B" && rnI == "I" && rnvi == "vi"
                             && rnIV == "IV" && rnV7 == "V7" && rniio == "iio");
        std::cout << "[" << (pass19 ? "PASS" : "FAIL") << "] 19. Roman Numerals & Slash Formatting"
                  << " | " << slashName << " | " << rnI << " " << rnvi << " " << rnIV << " " << rnV7 << " " << rniio << "\n";
        if (!pass19) ++failures;
    }

    // 20. Diatonic Scale Chords Palette (All 5 Variations + World Scales)
    {
        const auto cTriads = buildDiatonicScaleChords(0, static_cast<int>(ScaleType::Major), 0);
        const auto cSev    = buildDiatonicScaleChords(0, static_cast<int>(ScaleType::Major), 1);
        const auto cInv1   = buildDiatonicScaleChords(0, static_cast<int>(ScaleType::Major), 3);
        const auto bhairav = buildDiatonicScaleChords(0, static_cast<int>(ScaleType::Bhairav), 0);
        const auto hijaz   = buildDiatonicScaleChords(2, static_cast<int>(ScaleType::Hijaz), 0);

        const bool pass20 = (cTriads.size() == 7
                             && cTriads[0].rootNote == 0 && cTriads[0].quality == static_cast<int>(ChordQuality::Major)
                             && cTriads[1].rootNote == 2 && cTriads[1].quality == static_cast<int>(ChordQuality::Minor)
                             && cTriads[6].rootNote == 11 && cTriads[6].quality == static_cast<int>(ChordQuality::Dim)
                             && cSev[4].quality == static_cast<int>(ChordQuality::Dom7)
                             && cInv1[0].bassNote == 4
                             && bhairav.size() == 7 && hijaz.size() == 7);
        std::cout << "[" << (pass20 ? "PASS" : "FAIL") << "] 20. Diatonic Scale Chords Palette (Triad/7th/Inv/World)"
                  << " | Cmaj7s: " << cSev.size() << " | Inv1 bass: " << cInv1[0].bassNote << "\n";
        if (!pass20) ++failures;
    }

    // 21. Custom Chord Timeline Editing (pushCustomChord, deleteChordAt, 32-slot capacity)
    {
        DetectorTelemetry tTel;
        KeyDetectorEngine tEng(tTel);
        for (int i = 0; i < 32; ++i)
            tEng.pushCustomChord(i % 12, i % 4, -1);
        const int fullCnt = tTel.chordCount.load();
        tEng.deleteChordAt(0);
        const int afterDelCnt = tTel.chordCount.load();
        const bool pass21 = (fullCnt == 32 && afterDelCnt == 31);
        std::cout << "[" << (pass21 ? "PASS" : "FAIL") << "] 21. 32-Chord Timeline Push & Delete"
                  << " | Full: " << fullCnt << " | After Delete: " << afterDelCnt << "\n";
        if (!pass21) ++failures;
    }

    // 22. Live Tuning Offset Cents (+25c detuned signal)
    {
        DetectorTelemetry dTel;
        KeyDetectorEngine dEng(dTel);
        dEng.prepare(sr, 512);
        KeyDetectionConfig dCfg;
        dCfg.detectionMode = 0;
        dCfg.windowSizeIdx = 1;
        dCfg.smoothingIdx = 0;
        dEng.updateConfig(dCfg);

        const double numS = sr * 1.5;
        std::vector<float> sharpBuf(static_cast<size_t>(numS), 0.0f);
        const float shiftRatio = std::pow(2.0f, 25.0f / 1200.0f);
        for (int m : { 48, 60, 63, 67 })
            addHarmonicTone(sharpBuf, 0, static_cast<int>(numS), sr, midiToFreq(m) * shiftRatio, 0.25f, 4);
        for (int pos = 0; pos < static_cast<int>(sharpBuf.size()); pos += 512)
            dEng.pushAudioSamples(sharpBuf.data() + pos, std::min(512, static_cast<int>(sharpBuf.size()) - pos));

        for (int w = 0; w < 30 && dTel.tuningOffsetCents.load() < 5.0f; ++w)
            juce::Thread::sleep(25);

        const float cents = dTel.tuningOffsetCents.load();
        const bool pass22 = (cents > 5.0f);
        std::cout << "[" << (pass22 ? "PASS" : "FAIL") << "] 22. Live Tuning Offset Cents (+25c)"
                  << " | Measured Cents: " << cents << "\n";
        if (!pass22) ++failures;
    }

    // 23. All 31 World Scales Mask & Parent Root Integrity
    {
        bool allOk = true;
        for (int sIdx = 0; sIdx <= 30; ++sIdx)
        {
            const auto mask = buildScaleNoteMask(0, sIdx);
            int cnt = 0;
            for (bool b : mask) if (b) ++cnt;
            const auto parent = computeParentRootScale(0, sIdx);
            if (cnt < 5 || parent.first < 0 || scaleTypeToString(sIdx).isEmpty())
                allOk = false;
        }
        std::cout << "[" << (allOk ? "PASS" : "FAIL") << "] 23. All 31 World Scales Mask & Parent Integrity\n";
        if (!allOk) ++failures;
    }

    // 24. Single-Note YIN Pitch + Octave Accuracy (E2, A3, C4, F#5)
    {
        bool allNotesOk = true;
        for (int targetMidi : { 40, 57, 60, 78 })
        {
            DetectorTelemetry nTel;
            KeyDetectorEngine nEng(nTel);
            nEng.prepare(sr, 512);
            std::vector<float> noteBuf(static_cast<size_t>(sr * 0.4), 0.0f);
            addHarmonicTone(noteBuf, 0, static_cast<int>(noteBuf.size()), sr, midiToFreq(targetMidi), 0.35f, 4);
            KeyDetectionConfig nCfg;
            nCfg.windowSizeIdx = 1;
            nEng.analyzeOfflineBuffer(noteBuf.data(), static_cast<int>(noteBuf.size()), sr, nCfg);
            const int gotMidi = nTel.detectedSingleMidiNote.load();
            if (gotMidi != targetMidi)
                allNotesOk = false;
        }
        std::cout << "[" << (allNotesOk ? "PASS" : "FAIL") << "] 24. Single-Note YIN Pitch + Octave (E2/A3/C4/F#5)\n";
        if (!allNotesOk) ++failures;
    }

    // 25. Full-Song Audio-to-MIDI Transcription (Single-Note Melody -> CapturedMidiNotes)
    {
        DetectorTelemetry sTel;
        KeyDetectorEngine sEng(sTel);
        sEng.prepare(sr, 512);
        std::vector<float> songBuf(static_cast<size_t>(sr * 1.8), 0.0f);
        addHarmonicTone(songBuf, 0, static_cast<int>(sr * 0.5), sr, midiToFreq(60), 0.35f, 4); // C4
        addHarmonicTone(songBuf, static_cast<int>(sr * 0.6), static_cast<int>(sr * 1.1), sr, midiToFreq(64), 0.35f, 4); // E4
        addHarmonicTone(songBuf, static_cast<int>(sr * 1.2), static_cast<int>(sr * 1.7), sr, midiToFreq(67), 0.35f, 4); // G4

        KeyDetectionConfig sCfg;
        sCfg.windowSizeIdx = 1;
        sEng.analyzeOfflineBuffer(songBuf.data(), static_cast<int>(songBuf.size()), sr, sCfg);
        const auto notes = sEng.getCapturedNotesSnapshot();
        bool foundC = false, foundE = false, foundG = false;
        for (const auto& n : notes)
        {
            if (n.midiNote == 60) foundC = true;
            if (n.midiNote == 64) foundE = true;
            if (n.midiNote == 67) foundG = true;
        }
        const bool pass25 = (foundC && foundE && foundG);
        std::cout << "[" << (pass25 ? "PASS" : "FAIL") << "] 25. Full-Song Audio-to-MIDI Transcription"
                  << " | Captured: " << notes.size() << " notes (C4=" << foundC << " E4=" << foundE << " G4=" << foundG << ")\n";
        if (!pass25) ++failures;
    }

    // 26. Relative Scale & Relative Chords Accuracy (C Major -> A Minor, G Minor -> Bb Major)
    {
        const auto relC = computeRelativeScale(0, static_cast<int>(ScaleType::Major));
        const auto relG = computeRelativeScale(7, static_cast<int>(ScaleType::Minor));
        const auto cRelTriads = buildRelativeScaleChords(0, static_cast<int>(ScaleType::Major), 0);
        const auto cRel7ths   = buildRelativeScaleChords(0, static_cast<int>(ScaleType::Major), 1);
        const auto gRel7ths   = buildRelativeScaleChords(7, static_cast<int>(ScaleType::Minor), 1);

        const bool pass26 = (relC.first == 9 && relC.second == static_cast<int>(ScaleType::Minor)
                             && relG.first == 10 && relG.second == static_cast<int>(ScaleType::Major)
                             && cRelTriads.size() == 7
                             && cRelTriads[0].rootNote == 9 && cRelTriads[0].quality == static_cast<int>(ChordQuality::Minor) // Am
                             && cRel7ths[1].rootNote == 4 && cRel7ths[1].quality == static_cast<int>(ChordQuality::Dom7)     // E7 (V/vi)
                             && gRel7ths[0].rootNote == 10 && gRel7ths[0].quality == static_cast<int>(ChordQuality::Maj7)    // Bbmaj7
                             && gRel7ths[1].rootNote == 5 && gRel7ths[1].quality == static_cast<int>(ChordQuality::Dom7));   // F7 (V/III)
        std::cout << "[" << (pass26 ? "PASS" : "FAIL") << "] 26. Relative Scale & Relative Chords Accuracy\n";
        if (!pass26) ++failures;
    }

    // 27. Complex Jazz Chord Extensions (C6, Cm11, G13, E7#9, G7b9) via real audio
    {
        auto testJazzAudio = [&](std::initializer_list<int> midiNotes) -> std::pair<int, int>
        {
            DetectorTelemetry jTel;
            KeyDetectorEngine jEng(jTel);
            jEng.prepare(sr, 512);
            KeyDetectionConfig jCfg;
            jCfg.windowSizeIdx = 2;
            jCfg.smoothingIdx = 0;
            std::vector<float> jBuf(static_cast<size_t>(sr * 1.2), 0.0f);
            addChord(jBuf, 0, static_cast<int>(jBuf.size()), sr, midiNotes, 0.55f, 2);
            jEng.analyzeOfflineBuffer(jBuf.data(), static_cast<int>(jBuf.size()), sr, jCfg);
            if (jTel.chordCount.load() <= 0)
                return { -1, -1 };
            return { jTel.chordHistory[0].rootNote.load(), jTel.chordHistory[0].quality.load() };
        };

        const auto c6   = testJazzAudio({ 48, 60, 64, 67, 69 });     // C6
        const auto cm11 = testJazzAudio({ 48, 60, 63, 67, 70, 77 }); // Cm11
        const auto g13  = testJazzAudio({ 43, 59, 65, 69, 76 });     // G13 (R, 3, b7, 9, 13)
        const auto e7s9 = testJazzAudio({ 40, 56, 59, 62, 67 });     // E7#9
        const auto g7b9 = testJazzAudio({ 43, 59, 62, 65, 68 });     // G7b9

        const bool pass27 = (c6.first == 0 && c6.second == static_cast<int>(ChordQuality::Sixth)
                             && cm11.first == 0 && cm11.second == static_cast<int>(ChordQuality::MinorEleventh)
                             && g13.first == 7 && g13.second == static_cast<int>(ChordQuality::Thirteenth)
                             && e7s9.first == 4 && e7s9.second == static_cast<int>(ChordQuality::Dom7Sharp9)
                             && g7b9.first == 7 && g7b9.second == static_cast<int>(ChordQuality::Dom7Flat9));

        std::cout << "[" << (pass27 ? "PASS" : "FAIL") << "] 27. Complex Jazz Extensions"
                  << " | C6=" << c6.first << "/" << c6.second
                  << " Cm11=" << cm11.first << "/" << cm11.second
                  << " G13=" << g13.first << "/" << g13.second
                  << " E7#9=" << e7s9.first << "/" << e7s9.second
                  << " G7b9=" << g7b9.first << "/" << g7b9.second << "\n";
        if (!pass27) ++failures;
    }

    std::cout << "\nTotal failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}

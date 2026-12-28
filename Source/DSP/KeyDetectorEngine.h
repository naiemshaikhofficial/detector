#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_core/juce_core.h>
#include "DetectorTelemetry.h"
#include <array>
#include <atomic>
#include <vector>

namespace detector
{

struct KeyDetectionConfig
{
    int   detectionMode    { 0 };     // 0 = Auto, 1 = Manual
    int   scalePreference  { 0 };     // 0 = Any Scale, 1 = Major & Minor, 2 = Modal
    int   majorMinorFilter { 0 };     // 0 = Both, 1 = Major Only, 2 = Minor Only
    float sensitivity      { 65.0f }; // 0..100
    int   windowSizeIdx    { 2 };     // 0 = 2048, 1 = 4096, 2 = 8192
    int   smoothingIdx     { 2 };     // 0 = Off, 1 = Low, 2 = Medium, 3 = High
    int   fftResolutionIdx { 1 };     // 0 = Standard, 1 = High, 2 = Ultra
    int   analysisDurIdx   { 1 };     // 0 = 1.5s, 1 = 3.0s, 2 = 5.0s
    int   stereoModeIdx    { 0 };     // 0 = Mid, 1 = Sum, 2 = Left, 3 = Right
};

struct KeyAnalysisResult
{
    struct RankedScale
    {
        int rootNote     { -1 };
        int scaleType    { 0 };
        int matchedNotes { 0 };
        int totalNotes   { 0 };
        float score      { -2.0f };
    };

    int   rootNote          { -1 };
    int   scaleType         { 0 };
    int   parentRootNote    { -1 };
    int   parentScaleType   { 0 };
    float confidencePercent { 0.0f };
    float tonalityScore     { 0.0f };
    bool  isLowTonalContent { false };
    bool  valid             { false };
    std::array<RankedScale, 4> topScales {};
};

/**
 * Real-time-safe Key & Scale Detection Engine.
 * - Audio thread pushes mono-downmixed samples into a lock-free AbstractFifo ring buffer.
 * - Background juce::Thread processes overlapping Hann-windowed FFT frames, computes
 *   spectral flatness (tonality), harmonic-weighted 12-bin chromagram, and correlates
 *   against Krumhansl-Schmuckler / Temperley key profiles.
 * - Also exposes analyzeOfflineBuffer() for deterministic unit testing.
 */
class KeyDetectorEngine : private juce::Thread
{
public:
    explicit KeyDetectorEngine(DetectorTelemetry& telemetryRef);
    ~KeyDetectorEngine() override;

    void prepare(double newSampleRate, int maxBlockSize);
    void setSampleRate(double sr) noexcept { if (sr > 8000.0) sampleRate.store(sr, std::memory_order_relaxed); }
    double getSampleRate() const noexcept { return sampleRate.load(std::memory_order_relaxed); }
    void reset();

    // Real-time audio thread entry point (lock-free, allocation-free)
    void pushAudioSamples(const float* monoSamples, int numSamples) noexcept;

    // Configuration updates (thread-safe via atomics)
    void updateConfig(const KeyDetectionConfig& cfg) noexcept;

    // Manual analysis trigger (called from UI thread)
    void triggerManualAnalysis() noexcept;

    // Deterministic synchronous analysis for automated DSP tests & dropped audio files
    KeyAnalysisResult analyzeOfflineBuffer(const float* samples, int numSamples, double sr, const KeyDetectionConfig& cfg);
    void commitTelemetryResult(const KeyAnalysisResult& res, bool bumpGeneration) noexcept;
    void clearChordHistory() noexcept;
    void deleteChordAt(int slotIndex) noexcept;
    void pushCustomChord(int rootNote, int quality, int bassNote) noexcept;

    // Transcribed song notes (YIN single-note + harmonic-comb polyphonic)
    std::vector<CapturedMidiNote> getCapturedNotesSnapshot() const;
    void clearCapturedNotes();

    // Direct 12-bin chroma analysis for live MIDI input & dropped .mid files
    KeyAnalysisResult analyzeChromaDirect(const std::array<float, 12>& chroma,
                                            const std::array<float, 12>& bassChroma,
                                            const KeyDetectionConfig& cfg);

private:
    void run() override;
    void processFrame(const float* frameSamples, int fftSize, double sr, const KeyDetectionConfig& cfg, bool isManualFrame);
    void detectMonophonicPitchYIN(const float* frameSamples, int winSize, double sr, float rmsDb);
    void transcribeFrameNotes(int fftSize, float binHz, float rmsDb, double frameTimeSec, double frameDurSec);
    void flushActiveTranscribedNotes(double endTimeSec);

    DetectorTelemetry& telemetry;

    std::atomic<double> sampleRate { 44100.0 };

    // Lock-free SPSC ring buffer (audio thread -> background DSP thread)
    static constexpr int kRingCapacity = 262144; // ~5.4s at 48kHz
    juce::AbstractFifo fifo { kRingCapacity };
    std::vector<float> ringBuffer;

    // Background thread working buffers (pre-allocated in prepare/constructor)
    static constexpr int kMaxFftOrder = 14; // 16384
    static constexpr int kMaxFftSize  = 1 << kMaxFftOrder;
    static constexpr int kAnalysisHistorySize = 131072; // ~3 seconds at 44.1kHz
    std::vector<float> analysisRing;
    std::vector<float> frameScratch;
    int analysisWritePos { 0 };
    int samplesSinceLastHop { 0 };

    std::vector<float> fftWorkspace;
    std::vector<float> windowTable;
    std::vector<float> magSpectrum;
    std::vector<float> prevMagSpectrum;
    float fluxEma { 0.0f };
    bool hasPrevMag { false };
    int currentWindowSize { 0 };

    struct BinMapping
    {
        int   k { 0 };
        int   bin36 { 0 }; // 36-bin (1/3 semitone) index for tuning alignment
        float weight { 0.0f };
    };
    std::vector<BinMapping> cachedBinMap;
    int cachedMapFftSize { 0 };
    double cachedMapSampleRate { 0.0 };

    // Bass-weighted chroma (55..260 Hz) for root/relative-key disambiguation
    std::array<float, 12> smoothedBassChroma {};
    std::array<float, 12> manualBassAccum {};

    KeyAnalysisResult estimateKeyFromChroma(const std::array<float, 12>& chroma,
                                            const std::array<float, 12>& bassChroma,
                                            float avgTonality,
                                            const KeyDetectionConfig& cfg) const noexcept;

    std::pair<int, int> evaluateGlobalRootKey(const std::array<float, 12>& gChroma,
                                              const std::array<float, 12>& gBass,
                                              float& outBestScore,
                                              float& outMargin,
                                              float& outLockedScore,
                                              int currentLockedRoot,
                                              int currentLockedScale) const noexcept;

    juce::dsp::FFT fftOrder11 { 11 }; // 2048
    juce::dsp::FFT fftOrder12 { 12 }; // 4096
    juce::dsp::FFT fftOrder13 { 13 }; // 8192
    juce::dsp::FFT fftOrder14 { 14 }; // 16384

    // Smoothed state for Auto mode (short-term local scale)
    std::array<float, 12> smoothedChroma {};
    float smoothedTonality { 0.0f };
    int candidateRoot { -1 };
    int candidateScale { 0 };
    int candidateStreak { 0 };
    int committedRoot { -1 };
    int committedScale { 0 };

    // Long-horizon Global Root Scale locking state (dual-timescale)
    std::array<float, 12> globalChroma {};
    std::array<float, 12> globalBassChroma {};
    int globalTonalFrames { 0 };
    int lockedGlobalRoot { -1 };
    int lockedGlobalScale { 0 };
    int globalModCandRoot { -1 };
    int globalModCandScale { 0 };
    int globalModStreak { 0 };
    int silentSamples { 0 };
    bool hadSilenceGap { false };
    int localMismatchStreak { 0 };

    // Sequential chord detection state
    int lastChordRoot { -1 };
    int lastChordQuality { 0 };
    int lastChordBass { -1 };
    int chordCandidateRoot { -1 };
    int chordCandidateQuality { 0 };
    int chordCandidateBass { -1 };
    int chordStreak { 0 };
    int chordWriteCount { 0 };
    void detectAndPushChord(const std::array<float, 12>& chroma, const std::array<float, 12>& bassChroma) noexcept;

    // Manual mode accumulator
    std::array<float, 12> manualChromaAccum {};
    float manualTonalityAccum { 0.0f };
    int manualTonalFrames { 0 };
    int manualTotalFrames { 0 };
    int manualTargetFrames { 30 };

    // Atomic config mirror
    std::atomic<int>   cfgMode        { 0 };
    std::atomic<int>   cfgScalePref   { 0 };
    std::atomic<int>   cfgMajorMinor  { 0 };
    std::atomic<float> cfgSensitivity { 65.0f };
    std::atomic<int>   cfgWindowIdx   { 2 };
    std::atomic<int>   cfgSmoothIdx   { 2 };
    std::atomic<int>   cfgFftResIdx   { 1 };
    std::atomic<int>   cfgDurIdx      { 1 };

    std::atomic<bool>  manualTriggerRequested { false };
    std::atomic<bool>  manualActive           { false };
    std::atomic<bool>  resetRequested         { false };

    // YIN monophonic pitch + octave hysteresis state
    std::array<float, 1024> yinDiff {};
    int prevMonoMidiNote { -1 };
    int monoConfirmStreak { 0 };
    int octaveJumpCandNote { -1 };
    int octaveJumpStreak { 0 };

    // Polyphonic + single-note song transcription state
    struct ActiveNoteTrack
    {
        bool active { false };
        double startSec { 0.0 };
        double lastSeenSec { 0.0 };
        int peakVel { 90 };
    };
    std::array<ActiveNoteTrack, 128> activeTracks {};
    double liveTimelineSec { 0.0 };
    double offlineTimelineSec { 0.0 };
    bool isOfflinePass { false };
    mutable juce::CriticalSection capturedNotesLock;
    std::vector<CapturedMidiNote> capturedNotes;
};

} // namespace detector

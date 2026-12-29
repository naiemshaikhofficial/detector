
#include "KeyDetectorEngine.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace detector
{

namespace
{
    // Temperley (2001) / Krumhansl-Kessler profiles (proven 12/12 across solo & full mixes)
    constexpr std::array<float, 12> kMajorProfile = {
        5.0f, 2.0f, 3.5f, 2.0f, 4.5f, 4.0f, 2.0f, 4.5f, 2.0f, 3.5f, 1.5f, 4.0f
    };

    constexpr std::array<float, 12> kMinorProfile = {
        5.0f, 2.0f, 3.5f, 4.5f, 2.0f, 4.0f, 2.0f, 4.5f, 3.5f, 2.0f, 3.0f, 2.5f
    };

    constexpr std::array<float, 12> kDorianProfile = {
        5.0f, 1.8f, 3.6f, 4.4f, 1.8f, 3.8f, 1.8f, 4.5f, 1.8f, 3.8f, 3.2f, 2.0f
    };

    constexpr std::array<float, 12> kPhrygianProfile = {
        5.0f, 3.6f, 1.8f, 4.3f, 1.8f, 3.8f, 1.8f, 4.5f, 3.5f, 1.8f, 3.4f, 1.8f
    };

    constexpr std::array<float, 12> kLydianProfile = {
        5.0f, 1.8f, 3.5f, 1.8f, 4.4f, 1.8f, 3.8f, 4.5f, 1.8f, 3.5f, 1.8f, 3.8f
    };

    constexpr std::array<float, 12> kMixolydianProfile = {
        5.0f, 1.8f, 3.5f, 1.8f, 4.4f, 3.8f, 1.8f, 4.5f, 1.8f, 3.5f, 3.6f, 2.0f
    };

    constexpr std::array<float, 12> kLocrianProfile = {
        5.0f, 3.5f, 1.8f, 4.2f, 1.8f, 3.8f, 4.0f, 1.8f, 3.4f, 1.8f, 3.4f, 1.8f
    };

    constexpr std::array<float, 12> kHarmonicMinorProfile = {
        5.0f, 1.8f, 3.5f, 4.5f, 1.8f, 3.9f, 1.8f, 4.5f, 3.8f, 1.8f, 1.8f, 4.1f
    };

    constexpr std::array<float, 12> kMelodicMinorProfile = {
        5.0f, 1.8f, 3.5f, 4.5f, 1.8f, 3.9f, 1.8f, 4.5f, 1.8f, 3.6f, 1.8f, 4.0f
    };

    constexpr std::array<float, 12> kPentMajorProfile = {
        5.0f, 1.2f, 3.8f, 1.2f, 4.5f, 1.5f, 1.2f, 4.6f, 1.2f, 3.8f, 1.2f, 1.5f
    };

    constexpr std::array<float, 12> kPentMinorProfile = {
        5.0f, 1.2f, 1.5f, 4.5f, 1.2f, 3.9f, 1.2f, 4.6f, 1.5f, 1.2f, 3.8f, 1.2f
    };

    constexpr std::array<float, 12> kBluesProfile = {
        5.0f, 1.2f, 1.4f, 4.4f, 1.2f, 3.8f, 3.5f, 4.6f, 1.4f, 1.2f, 3.8f, 1.2f
    };

    constexpr std::array<float, 12> kMajorBluesProfile = {
        5.0f, 1.2f, 3.7f, 3.4f, 4.4f, 1.4f, 1.2f, 4.6f, 1.2f, 3.7f, 1.2f, 1.4f
    };

    // Arabic Maqams (quarter-tone degrees split 0.65 across adjacent 12-TET bins; Saba omits P4=5)
    constexpr std::array<float, 12> kHijazProfile = {
        5.0f, 4.0f, 1.2f, 1.5f, 4.4f, 3.9f, 1.2f, 4.5f, 3.7f, 1.2f, 3.5f, 1.4f
    };

    constexpr std::array<float, 12> kBayatiProfile = {
        5.0f, 3.1f, 3.1f, 4.4f, 1.2f, 4.1f, 1.2f, 4.5f, 3.6f, 1.2f, 3.5f, 1.2f
    };

    constexpr std::array<float, 12> kRastProfile = {
        5.0f, 1.2f, 3.8f, 3.1f, 3.1f, 4.0f, 1.2f, 4.6f, 1.2f, 3.6f, 3.1f, 2.8f
    };

    constexpr std::array<float, 12> kNahawandProfile = {
        5.0f, 1.4f, 3.6f, 4.5f, 1.4f, 4.0f, 1.4f, 4.6f, 3.8f, 1.4f, 2.4f, 3.9f
    };

    constexpr std::array<float, 12> kKurdProfile = {
        5.0f, 3.9f, 1.3f, 4.4f, 1.3f, 4.0f, 1.3f, 4.5f, 3.6f, 1.3f, 3.5f, 1.3f
    };

    constexpr std::array<float, 12> kSabaProfile = {
        5.0f, 3.1f, 3.1f, 4.3f, 4.0f, 0.4f, 1.3f, 4.3f, 3.7f, 1.3f, 3.4f, 1.3f
    };

    constexpr std::array<float, 12> kSikahProfile = {
        5.0f, 3.0f, 2.8f, 3.8f, 2.4f, 3.8f, 1.5f, 4.4f, 3.2f, 1.6f, 3.4f, 2.2f
    };

    constexpr std::array<float, 12> kAjamProfile = {
        5.0f, 1.4f, 3.7f, 1.4f, 4.5f, 4.0f, 1.4f, 4.6f, 1.4f, 3.7f, 1.4f, 3.8f
    };

    // Indian Hindustani Thaats (S=0, P=7, characteristic swaras weighted)
    constexpr std::array<float, 12> kBhairavProfile = {
        5.2f, 4.1f, 1.2f, 1.4f, 4.5f, 3.9f, 1.2f, 4.6f, 3.9f, 1.2f, 1.4f, 4.1f
    };

    constexpr std::array<float, 12> kTodiProfile = {
        5.2f, 3.9f, 1.2f, 4.4f, 1.2f, 1.4f, 4.0f, 4.5f, 3.8f, 1.2f, 1.4f, 4.0f
    };

    constexpr std::array<float, 12> kMarwaProfile = {
        5.2f, 4.0f, 1.2f, 1.3f, 4.4f, 1.3f, 4.1f, 3.1f, 1.3f, 3.8f, 1.3f, 4.0f
    };

    constexpr std::array<float, 12> kPoorviProfile = {
        5.2f, 4.0f, 1.2f, 1.3f, 4.4f, 1.3f, 4.1f, 4.5f, 3.8f, 1.3f, 1.3f, 4.0f
    };

    float pearsonCorrelation(const std::array<float, 12>& chroma,
                             const std::array<float, 12>& profile,
                             int rootShift) noexcept
    {
        float sumX = 0.0f, sumY = 0.0f;
        for (int i = 0; i < 12; ++i)
        {
            sumX += chroma[static_cast<size_t>((i + rootShift) % 12)];
            sumY += profile[static_cast<size_t>(i)];
        }
        const float meanX = sumX / 12.0f;
        const float meanY = sumY / 12.0f;

        float num = 0.0f, denX = 0.0f, denY = 0.0f;
        for (int i = 0; i < 12; ++i)
        {
            const float dx = chroma[static_cast<size_t>((i + rootShift) % 12)] - meanX;
            const float dy = profile[static_cast<size_t>(i)] - meanY;
            num  += dx * dy;
            denX += dx * dx;
            denY += dy * dy;
        }
        const float denom = std::sqrt(denX * denY);
        return (denom > 1e-9f) ? (num / denom) : 0.0f;
    }

    int selectFftOrder(int windowSizeIdx, int fftResolutionIdx) noexcept
    {
        // Base order from window size: 0->11 (2048), 1->12 (4096), 2->13 (8192)
        int order = 11 + juce::jlimit(0, 2, windowSizeIdx);
        // Resolution bump (zero-padding if FFT > window):
        if (fftResolutionIdx == 2)
            order = std::min(14, order + 1);
        return order;
    }
} // namespace

KeyDetectorEngine::KeyDetectorEngine(DetectorTelemetry& telemetryRef)
    : juce::Thread("DetectorAnalysisThread"),
      telemetry(telemetryRef),
      ringBuffer(kRingCapacity, 0.0f),
      analysisRing(kAnalysisHistorySize, 0.0f),
      frameScratch(kMaxFftSize, 0.0f),
      fftWorkspace(kMaxFftSize * 2, 0.0f),
      windowTable(kMaxFftSize, 0.0f),
      magSpectrum(kMaxFftSize / 2 + 1, 0.0f),
      prevMagSpectrum(kMaxFftSize / 2 + 1, 0.0f)
{
    startThread(juce::Thread::Priority::normal);
}

KeyDetectorEngine::~KeyDetectorEngine()
{
    signalThreadShouldExit();
    notify();
    stopThread(2000);
}

void KeyDetectorEngine::prepare(double newSampleRate, int /*maxBlockSize*/)
{
    sampleRate.store((newSampleRate > 8000.0) ? newSampleRate : 44100.0, std::memory_order_relaxed);
    reset();
}

void KeyDetectorEngine::reset()
{
    fifo.reset();
    resetRequested.store(true, std::memory_order_release);
    notify();
}

void KeyDetectorEngine::updateConfig(const KeyDetectionConfig& cfg) noexcept
{
    cfgMode.store(cfg.detectionMode, std::memory_order_relaxed);
    cfgScalePref.store(cfg.scalePreference, std::memory_order_relaxed);
    cfgMajorMinor.store(cfg.majorMinorFilter, std::memory_order_relaxed);
    cfgSensitivity.store(cfg.sensitivity, std::memory_order_relaxed);
    cfgWindowIdx.store(cfg.windowSizeIdx, std::memory_order_relaxed);
    cfgSmoothIdx.store(cfg.smoothingIdx, std::memory_order_relaxed);
    cfgFftResIdx.store(cfg.fftResolutionIdx, std::memory_order_relaxed);
    cfgDurIdx.store(cfg.analysisDurIdx, std::memory_order_relaxed);
}

void KeyDetectorEngine::triggerManualAnalysis() noexcept
{
    manualTriggerRequested.store(true, std::memory_order_release);
    notify();
}

void KeyDetectorEngine::pushAudioSamples(const float* monoSamples, int numSamples) noexcept
{
    if (monoSamples == nullptr || numSamples <= 0)
        return;

    const auto scope = fifo.write(numSamples);
    if (scope.blockSize1 > 0)
        std::copy(monoSamples, monoSamples + scope.blockSize1, ringBuffer.begin() + scope.startIndex1);
    if (scope.blockSize2 > 0)
        std::copy(monoSamples + scope.blockSize1, monoSamples + scope.blockSize1 + scope.blockSize2,
                  ringBuffer.begin() + scope.startIndex2);

    if (fifo.getNumReady() >= 1024)
        notify();
}

void KeyDetectorEngine::run()
{
    std::vector<float> tempRead(4096, 0.0f);

    while (!threadShouldExit())
    {
        if (resetRequested.exchange(false, std::memory_order_acquire))
        {
            std::fill(analysisRing.begin(), analysisRing.end(), 0.0f);
            analysisWritePos = 0;
            samplesSinceLastHop = 0;
            smoothedChroma.fill(0.0f);
            smoothedBassChroma.fill(0.0f);
            smoothedTonality = 0.0f;
            candidateRoot = -1;
            candidateStreak = 0;
            globalChroma.fill(0.0f);
            globalBassChroma.fill(0.0f);
            globalTonalFrames = 0;
            lockedGlobalRoot = -1;
            lockedGlobalScale = 0;
            globalModCandRoot = -1;
            globalModCandScale = 0;
            globalModStreak = 0;
            silentSamples = 0;
            hadSilenceGap = false;
            localMismatchStreak = 0;
            fluxEma = 0.0f;
            hasPrevMag = false;
            std::fill(prevMagSpectrum.begin(), prevMagSpectrum.end(), 0.0f);
            prevMonoMidiNote = -1;
            monoConfirmStreak = 0;
            octaveJumpCandNote = -1;
            octaveJumpStreak = 0;
            liveTimelineSec = 0.0;
            for (auto& tr : activeTracks) tr = {};
            clearCapturedNotes();
            telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
            telemetry.detectedSingleNoteCents.store(0.0f, std::memory_order_relaxed);
            telemetry.detectedSingleNoteConf.store(0.0f, std::memory_order_relaxed);
            manualActive.store(false, std::memory_order_relaxed);
            telemetry.isManualCapturing.store(false, std::memory_order_relaxed);
            telemetry.manualProgress.store(0.0f, std::memory_order_relaxed);
        }

        KeyDetectionConfig cfg;
        cfg.detectionMode    = cfgMode.load(std::memory_order_relaxed);
        cfg.scalePreference  = cfgScalePref.load(std::memory_order_relaxed);
        cfg.majorMinorFilter = cfgMajorMinor.load(std::memory_order_relaxed);
        cfg.sensitivity      = cfgSensitivity.load(std::memory_order_relaxed);
        cfg.windowSizeIdx    = cfgWindowIdx.load(std::memory_order_relaxed);
        cfg.smoothingIdx     = cfgSmoothIdx.load(std::memory_order_relaxed);
        cfg.fftResolutionIdx = cfgFftResIdx.load(std::memory_order_relaxed);
        cfg.analysisDurIdx   = cfgDurIdx.load(std::memory_order_relaxed);

        const int winSize = 2048 << juce::jlimit(0, 2, cfg.windowSizeIdx);
        const int hopSize = std::max(2048, winSize / 2);

        if (manualTriggerRequested.exchange(false, std::memory_order_acquire))
        {
            manualChromaAccum.fill(0.0f);
            manualBassAccum.fill(0.0f);
            manualTonalityAccum = 0.0f;
            manualTonalFrames = 0;
            manualTotalFrames = 0;

            const double srNow = sampleRate.load(std::memory_order_relaxed);
            const float durSec = (cfg.analysisDurIdx == 0) ? 1.0f : (cfg.analysisDurIdx == 1 ? 1.8f : 3.0f);
            manualTargetFrames = std::max(4, static_cast<int>(std::round((durSec * static_cast<float>(srNow)) / static_cast<float>(hopSize))));

            // Immediately analyze up to `manualTargetFrames` from recent audio already in analysisRing!
            const int maxHistoryFrames = std::min(manualTargetFrames, (kAnalysisHistorySize - winSize) / hopSize);
            int nonSilentFrames = 0;
            for (int f = 0; f < maxHistoryFrames; ++f)
            {
                const int offset = (maxHistoryFrames - 1 - f) * hopSize;
                const int startIdx = (analysisWritePos - winSize - offset + kAnalysisHistorySize * 2) % kAnalysisHistorySize;
                for (int n = 0; n < winSize; ++n)
                    frameScratch[static_cast<size_t>(n)] = analysisRing[static_cast<size_t>((startIdx + n) % kAnalysisHistorySize)];

                double sSq = 0.0;
                for (int n = 0; n < winSize; ++n)
                    sSq += static_cast<double>(frameScratch[static_cast<size_t>(n)]) * static_cast<double>(frameScratch[static_cast<size_t>(n)]);
                const float frameRms = static_cast<float>(std::sqrt(sSq / static_cast<double>(winSize)));
                const float threshDb = -32.0f - (cfg.sensitivity / 100.0f) * 40.0f;
                if (frameRms >= juce::Decibels::decibelsToGain(threshDb))
                {
                    ++nonSilentFrames;
                    manualActive.store(true, std::memory_order_relaxed);
                    processFrame(frameScratch.data(), winSize, srNow, cfg, true);
                }
            }

            if (manualTonalFrames >= 1 && nonSilentFrames >= 2)
            {
                // Commit immediately from buffered audio!
                const auto res = estimateKeyFromChroma(manualChromaAccum, manualBassAccum, manualTonalityAccum / static_cast<float>(manualTonalFrames), cfg);
                if (res.valid)
                    commitTelemetryResult(res, true);
                manualActive.store(false, std::memory_order_relaxed);
                telemetry.isManualCapturing.store(false, std::memory_order_relaxed);
                telemetry.manualProgress.store(1.0f, std::memory_order_relaxed);
            }
            else
            {
                // Otherwise wait for incoming live audio to fill the capture window
                manualChromaAccum.fill(0.0f);
                manualBassAccum.fill(0.0f);
                manualTonalityAccum = 0.0f;
                manualTonalFrames = 0;
                manualTotalFrames = 0;
                manualActive.store(true, std::memory_order_relaxed);
                telemetry.isManualCapturing.store(true, std::memory_order_relaxed);
                telemetry.manualProgress.store(0.0f, std::memory_order_relaxed);
            }
        }

        const double srNow = sampleRate.load(std::memory_order_relaxed);
        const int ready = fifo.getNumReady();
        if (ready <= 0)
        {
            telemetry.isAnalyzing.store(false, std::memory_order_relaxed);
            silentSamples += static_cast<int>(srNow * 0.025);
            if (silentSamples >= static_cast<int>(srNow * 0.60))
            {
                hadSilenceGap = true;
                telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
                telemetry.detectedSingleNoteConf.store(0.0f, std::memory_order_relaxed);
                flushActiveTranscribedNotes(liveTimelineSec);
            }

            if (manualActive.load(std::memory_order_relaxed) && manualTonalFrames >= 1)
            {
                auto res = estimateKeyFromChroma(manualChromaAccum, manualBassAccum, manualTonalityAccum / static_cast<float>(manualTonalFrames), cfg);
                if (res.valid)
                {
                    if (cfg.scalePreference != 3 && cfg.scalePreference != 4)
                    {
                        float bSc = 0.0f, mSc = 0.0f, lSc = 0.0f;
                        const auto gRoot = evaluateGlobalRootKey(manualChromaAccum, manualBassAccum, bSc, mSc, lSc, -1, 0);
                        if (gRoot.first >= 0)
                        {
                            res.parentRootNote  = gRoot.first;
                            res.parentScaleType = gRoot.second;
                            lockedGlobalRoot    = gRoot.first;
                            lockedGlobalScale   = gRoot.second;
                        }
                    }
                    commitTelemetryResult(res, true);
                }
                manualActive.store(false, std::memory_order_relaxed);
                telemetry.isManualCapturing.store(false, std::memory_order_relaxed);
                telemetry.manualProgress.store(1.0f, std::memory_order_relaxed);
            }
            wait(25);
            continue;
        }

        const int toRead = std::min(ready, static_cast<int>(tempRead.size()));
        const auto scope = fifo.read(toRead);
        if (scope.blockSize1 > 0)
            std::copy(ringBuffer.begin() + scope.startIndex1,
                      ringBuffer.begin() + scope.startIndex1 + scope.blockSize1,
                      tempRead.begin());
        if (scope.blockSize2 > 0)
            std::copy(ringBuffer.begin() + scope.startIndex2,
                      ringBuffer.begin() + scope.startIndex2 + scope.blockSize2,
                      tempRead.begin() + scope.blockSize1);

        // Check if this chunk has audible signal; track silence gaps so new loops start 100% fresh!
        float chunkMax = 0.0f;
        for (int i = 0; i < toRead; ++i)
            chunkMax = std::max(chunkMax, std::abs(tempRead[static_cast<size_t>(i)]));

        if (chunkMax < 0.0015f) // < -56 dB silence / stopped loop
        {
            silentSamples += toRead;
            if (silentSamples >= static_cast<int>(srNow * 0.60))
            {
                hadSilenceGap = true;
                telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
                telemetry.detectedSingleNoteConf.store(0.0f, std::memory_order_relaxed);
                flushActiveTranscribedNotes(liveTimelineSec);
            }

            telemetry.isAnalyzing.store(false, std::memory_order_relaxed);
            for (int b = 0; b < DetectorTelemetry::kNumSpectrumBands; ++b)
            {
                const float prev = telemetry.spectrumBands[static_cast<size_t>(b)].load(std::memory_order_relaxed);
                telemetry.spectrumBands[static_cast<size_t>(b)].store(prev * 0.75f, std::memory_order_relaxed);
            }
            continue;
        }

        // New audio after a >=0.60s silence gap -> reset global Root & short-term state for fresh loop detection
        silentSamples = 0;
        if (hadSilenceGap)
        {
            hadSilenceGap = false;
            smoothedChroma.fill(0.0f);
            smoothedBassChroma.fill(0.0f);
            smoothedTonality = 0.0f;
            candidateRoot = -1;
            candidateStreak = 0;
            committedRoot = -1;
            globalChroma.fill(0.0f);
            globalBassChroma.fill(0.0f);
            globalTonalFrames = 0;
            lockedGlobalRoot = -1;
            lockedGlobalScale = 0;
            globalModCandRoot = -1;
            globalModCandScale = 0;
            globalModStreak = 0;
            localMismatchStreak = 0;
            fluxEma = 0.0f;
            hasPrevMag = false;
            std::fill(prevMagSpectrum.begin(), prevMagSpectrum.end(), 0.0f);
            telemetry.parentRootNote.store(-1, std::memory_order_relaxed);
        }

        for (int i = 0; i < toRead; ++i)
        {
            analysisRing[static_cast<size_t>(analysisWritePos)] = tempRead[static_cast<size_t>(i)];
            analysisWritePos = (analysisWritePos + 1) % kAnalysisHistorySize;
            ++samplesSinceLastHop;

            if (samplesSinceLastHop >= hopSize)
            {
                samplesSinceLastHop = 0;

                // Gather contiguous window into frameScratch (never alias fftWorkspace!)
                const int startIdx = (analysisWritePos - winSize + kAnalysisHistorySize) % kAnalysisHistorySize;
                for (int n = 0; n < winSize; ++n)
                    frameScratch[static_cast<size_t>(n)] = analysisRing[static_cast<size_t>((startIdx + n) % kAnalysisHistorySize)];

                const bool isManualCapture = manualActive.load(std::memory_order_relaxed);
                processFrame(frameScratch.data(), winSize, srNow, cfg, isManualCapture);
                liveTimelineSec += static_cast<double>(hopSize) / srNow;
            }
        }
    }
}

void KeyDetectorEngine::detectMonophonicPitchYIN(const float* frameSamples, int winSize, double sr, float rmsDb)
{
    if (rmsDb < -52.0f || winSize < 1024 || sr <= 8000.0)
    {
        prevMonoMidiNote = -1;
        monoConfirmStreak = 0;
        telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
        telemetry.detectedSingleNoteConf.store(0.0f, std::memory_order_relaxed);
        return;
    }

    const int nYin = std::min(winSize, 1536);
    const int halfN = nYin / 2;
    const int tauMin = std::max(8, static_cast<int>(sr / 1400.0));
    const int tauMax = std::min(halfN - 2, static_cast<int>(sr / 45.0));
    if (tauMax <= tauMin + 2)
        return;

    yinDiff[0] = 1.0f;
    double runningSum = 0.0;
    for (int tau = 1; tau <= tauMax + 1; ++tau)
    {
        double diff = 0.0;
        for (int j = 0; j < halfN; j += 2)
        {
            const float d = frameSamples[j] - frameSamples[j + tau];
            diff += static_cast<double>(d) * static_cast<double>(d);
        }
        runningSum += diff;
        yinDiff[static_cast<size_t>(tau)] = (runningSum > 1e-12)
                                                ? static_cast<float>(diff * static_cast<double>(tau) / runningSum)
                                                : 1.0f;
    }

    // Pick FIRST local minimum below 0.15 (prevents octave-down errors)
    int bestTau = -1;
    for (int tau = tauMin; tau <= tauMax; ++tau)
    {
        const float v = yinDiff[static_cast<size_t>(tau)];
        if (v < 0.15f && v <= yinDiff[static_cast<size_t>(tau - 1)] && v <= yinDiff[static_cast<size_t>(tau + 1)])
        {
            bestTau = tau;
            break;
        }
    }
    if (bestTau < 0)
    {
        float minVal = 0.24f;
        for (int tau = tauMin; tau <= tauMax; ++tau)
        {
            if (yinDiff[static_cast<size_t>(tau)] < minVal)
            {
                minVal = yinDiff[static_cast<size_t>(tau)];
                bestTau = tau;
            }
        }
    }

    if (bestTau <= tauMin || bestTau >= tauMax)
    {
        telemetry.detectedSingleNoteConf.store(0.0f, std::memory_order_relaxed);
        if (rmsDb < -56.0f)
            telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
        return;
    }

    // Parabolic interpolation for sub-sample precision
    const float s0 = yinDiff[static_cast<size_t>(bestTau - 1)];
    const float s1 = yinDiff[static_cast<size_t>(bestTau)];
    const float s2 = yinDiff[static_cast<size_t>(bestTau + 1)];
    const float denom = 2.0f * (2.0f * s1 - s2 - s0);
    const float shift = (std::abs(denom) > 1e-9f) ? juce::jlimit(-0.5f, 0.5f, (s0 - s2) / denom) : 0.0f;
    double tauInterp = static_cast<double>(bestTau) + static_cast<double>(shift);

    // Octave-error check: prefer tau/2 if d'(tau/2) is also low (< 0.22)
    const int halfTau = static_cast<int>(std::round(tauInterp * 0.5));
    if (halfTau >= tauMin && yinDiff[static_cast<size_t>(halfTau)] < 0.20f)
        tauInterp *= 0.5;

    const double f0 = sr / tauInterp;
    const float conf = juce::jlimit(0.0f, 1.0f, 1.0f - s1);
    const double exactMidi = 69.0 + 12.0 * std::log2(f0 / 440.0);
    int midiNote = juce::jlimit(21, 108, static_cast<int>(std::round(exactMidi)));
    const float cents = static_cast<float>((exactMidi - static_cast<double>(midiNote)) * 100.0);

    if (conf < 0.72f)
    {
        if (conf < 0.50f)
        {
            prevMonoMidiNote = -1;
            monoConfirmStreak = 0;
            telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
        }
        telemetry.detectedSingleNoteConf.store(conf, std::memory_order_relaxed);
        return;
    }

    // Temporal octave-jump hysteresis (require >= 3 frames to accept +-12 jump)
    if (prevMonoMidiNote >= 0 && std::abs(midiNote - prevMonoMidiNote) == 12)
    {
        if (octaveJumpCandNote == midiNote)
            ++octaveJumpStreak;
        else
        {
            octaveJumpCandNote = midiNote;
            octaveJumpStreak = 1;
        }
        if (octaveJumpStreak < 3 && conf < 0.92f)
            midiNote = prevMonoMidiNote;
    }
    else
    {
        octaveJumpCandNote = -1;
        octaveJumpStreak = 0;
    }

    if (prevMonoMidiNote == midiNote)
        ++monoConfirmStreak;
    else
    {
        prevMonoMidiNote = midiNote;
        monoConfirmStreak = 1;
    }

    if (monoConfirmStreak >= 1)
    {
        telemetry.detectedSingleMidiNote.store(midiNote, std::memory_order_relaxed);
        telemetry.detectedSingleNoteCents.store(cents, std::memory_order_relaxed);
        telemetry.detectedSingleNoteConf.store(conf, std::memory_order_relaxed);
    }
}

void KeyDetectorEngine::transcribeFrameNotes(int fftSize, float binHz, float rmsDb, double frameTimeSec, double frameDurSec)
{
    const int numBins = fftSize / 2;
    const int monoNote = telemetry.detectedSingleMidiNote.load(std::memory_order_relaxed);
    const float monoConf = telemetry.detectedSingleNoteConf.load(std::memory_order_relaxed);
    const bool strongMono = (monoNote >= 24 && monoNote <= 108 && monoConf >= 0.84f);

    std::array<float, 128> salience {};
    float maxSal = 0.0f;

    if (rmsDb > -48.0f)
    {
        if (strongMono)
        {
            salience[static_cast<size_t>(monoNote)] = 1.0f;
            maxSal = 1.0f;
        }
        else
        {
            for (int m = 36; m <= 92; ++m)
            {
                const float f0 = 440.0f * std::pow(2.0f, (static_cast<float>(m) - 69.0f) / 12.0f);
                float sal = 0.0f;
                for (int h = 1; h <= 6; ++h)
                {
                    const float fh = f0 * static_cast<float>(h);
                    if (fh >= 4200.0f) break;
                    const int kCenter = static_cast<int>(std::round(fh / binHz));
                    if (kCenter < 1 || kCenter >= numBins - 1) continue;
                    const float pk = std::max({ magSpectrum[static_cast<size_t>(kCenter - 1)],
                                                magSpectrum[static_cast<size_t>(kCenter)],
                                                magSpectrum[static_cast<size_t>(kCenter + 1)] });
                    sal += pk / std::pow(static_cast<float>(h), 0.8f);
                }
                salience[static_cast<size_t>(m)] = sal;
                maxSal = std::max(maxSal, sal);
            }
        }
    }

    std::array<bool, 128> activeNow {};
    if (maxSal > 0.015f)
    {
        std::array<int, 4> picked {};
        std::array<float, 4> pickedSal {};
        int pickedCount = 0;

        for (int pass = 0; pass < (strongMono ? 1 : 4); ++pass)
        {
            int bestM = -1;
            float bestS = maxSal * 0.34f;
            for (int m = 36; m <= 92; ++m)
            {
                if (salience[static_cast<size_t>(m)] > bestS)
                {
                    bestS = salience[static_cast<size_t>(m)];
                    bestM = m;
                }
            }
            if (bestM < 0) break;

            // Harmonic ghost suppression: reject p+12 or p+19 if weak overtone of an already-picked root
            bool isGhost = false;
            for (int p = 0; p < pickedCount; ++p)
            {
                const int diff = bestM - picked[static_cast<size_t>(p)];
                if ((diff == 12 || diff == 19) && bestS < 0.42f * pickedSal[static_cast<size_t>(p)])
                {
                    isGhost = true;
                    break;
                }
            }
            salience[static_cast<size_t>(bestM)] = 0.0f;
            if (bestM > 0) salience[static_cast<size_t>(bestM - 1)] *= 0.25f;
            if (bestM < 127) salience[static_cast<size_t>(bestM + 1)] *= 0.25f;

            if (!isGhost)
            {
                picked[static_cast<size_t>(pickedCount)] = bestM;
                pickedSal[static_cast<size_t>(pickedCount)] = bestS;
                ++pickedCount;
                activeNow[static_cast<size_t>(bestM)] = true;
            }
        }
    }

    const int vel = juce::jlimit(42, 122, static_cast<int>(std::round((rmsDb + 52.0f) * 2.2f + 42.0f)));
    for (int m = 24; m <= 108; ++m)
    {
        auto& tr = activeTracks[static_cast<size_t>(m)];
        if (activeNow[static_cast<size_t>(m)])
        {
            if (!tr.active)
            {
                tr.active = true;
                tr.startSec = frameTimeSec;
                tr.lastSeenSec = frameTimeSec + frameDurSec;
                tr.peakVel = vel;
            }
            else
            {
                tr.lastSeenSec = frameTimeSec + frameDurSec;
                tr.peakVel = std::max(tr.peakVel, vel);
            }
        }
        else if (tr.active)
        {
            const double dur = tr.lastSeenSec - tr.startSec;
            if (dur >= 0.045)
            {
                const juce::ScopedLock lock(capturedNotesLock);
                if (capturedNotes.size() >= 4096)
                    capturedNotes.erase(capturedNotes.begin());
                capturedNotes.push_back({ m, tr.peakVel, tr.startSec, tr.lastSeenSec });
            }
            tr.active = false;
        }
    }
}

void KeyDetectorEngine::flushActiveTranscribedNotes(double endTimeSec)
{
    for (int m = 24; m <= 108; ++m)
    {
        auto& tr = activeTracks[static_cast<size_t>(m)];
        if (tr.active)
        {
            const double eSec = std::max(tr.lastSeenSec, endTimeSec);
            if (eSec - tr.startSec >= 0.045)
            {
                const juce::ScopedLock lock(capturedNotesLock);
                if (capturedNotes.size() >= 4096)
                    capturedNotes.erase(capturedNotes.begin());
                capturedNotes.push_back({ m, tr.peakVel, tr.startSec, eSec });
            }
            tr.active = false;
        }
    }
}

std::vector<CapturedMidiNote> KeyDetectorEngine::getCapturedNotesSnapshot() const
{
    const juce::ScopedLock lock(capturedNotesLock);
    return capturedNotes;
}

void KeyDetectorEngine::clearCapturedNotes()
{
    const juce::ScopedLock lock(capturedNotesLock);
    capturedNotes.clear();
}

void KeyDetectorEngine::processFrame(const float* frameSamples, int winSize, double sr,
                                     const KeyDetectionConfig& cfg, bool isManualFrame)
{
    // Compute frame RMS
    double sumSq = 0.0;
    for (int i = 0; i < winSize; ++i)
        sumSq += static_cast<double>(frameSamples[i]) * static_cast<double>(frameSamples[i]);
    const float rms = static_cast<float>(std::sqrt(sumSq / static_cast<double>(winSize)));
    const float rmsDb = juce::Decibels::gainToDecibels(rms, -60.0f);

    // Sensitivity maps threshold: 100% -> -72 dB, 0% -> -32 dB (handles quiet solo flutes/vocals)
    const float threshDb = -32.0f - (cfg.sensitivity / 100.0f) * 40.0f;
    const float threshLin = juce::Decibels::decibelsToGain(threshDb);

    if (rms < threshLin)
    {
        telemetry.detectedSingleMidiNote.store(-1, std::memory_order_relaxed);
        telemetry.detectedSingleNoteConf.store(0.0f, std::memory_order_relaxed);
        telemetry.isAnalyzing.store(false, std::memory_order_relaxed);
        for (int b = 0; b < DetectorTelemetry::kNumSpectrumBands; ++b)
        {
            const float prev = telemetry.spectrumBands[static_cast<size_t>(b)].load(std::memory_order_relaxed);
            telemetry.spectrumBands[static_cast<size_t>(b)].store(prev * 0.78f, std::memory_order_relaxed);
        }

        if (isManualFrame)
        {
            ++manualTotalFrames;
            const float prog = juce::jlimit(0.0f, 1.0f, static_cast<float>(manualTotalFrames) / static_cast<float>(manualTargetFrames));
            telemetry.manualProgress.store(prog, std::memory_order_relaxed);
            if (manualTotalFrames >= manualTargetFrames)
            {
                manualActive.store(false, std::memory_order_relaxed);
                telemetry.isManualCapturing.store(false, std::memory_order_relaxed);
                if (manualTonalFrames >= 2)
                {
                    const auto res = estimateKeyFromChroma(manualChromaAccum, manualBassAccum, manualTonalityAccum / static_cast<float>(manualTonalFrames), cfg);
                    if (res.valid)
                        commitTelemetryResult(res, true);
                }
                else
                {
                    // Preserve previous valid key, just flag low tonal / no signal
                    telemetry.isLowTonalContent.store(true, std::memory_order_relaxed);
                }
            }
        }
        return;
    }

    telemetry.isAnalyzing.store(true, std::memory_order_relaxed);

    // Prepare Hann window if window size changed
    if (currentWindowSize != winSize)
    {
        currentWindowSize = winSize;
        for (int i = 0; i < winSize; ++i)
        {
            windowTable[static_cast<size_t>(i)] =
                0.5f * (1.0f - std::cos(juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(winSize - 1)));
        }
    }

    const int fftOrder = selectFftOrder(cfg.windowSizeIdx, cfg.fftResolutionIdx);
    const int fftSize = 1 << fftOrder;

    std::fill(fftWorkspace.begin(), fftWorkspace.begin() + fftSize * 2, 0.0f);
    for (int i = 0; i < winSize; ++i)
        fftWorkspace[static_cast<size_t>(i)] = frameSamples[i] * windowTable[static_cast<size_t>(i)];

    switch (fftOrder)
    {
        case 11: fftOrder11.performFrequencyOnlyForwardTransform(fftWorkspace.data()); break;
        case 12: fftOrder12.performFrequencyOnlyForwardTransform(fftWorkspace.data()); break;
        case 13: fftOrder13.performFrequencyOnlyForwardTransform(fftWorkspace.data()); break;
        case 14: fftOrder14.performFrequencyOnlyForwardTransform(fftWorkspace.data()); break;
        default: fftOrder13.performFrequencyOnlyForwardTransform(fftWorkspace.data()); break;
    }

    const int numBins = fftSize / 2;
    const float binHz = static_cast<float>(sr) / static_cast<float>(fftSize);
    const float invNorm = 2.0f / static_cast<float>(winSize);

    for (int k = 0; k <= numBins; ++k)
        magSpectrum[static_cast<size_t>(k)] = fftWorkspace[static_cast<size_t>(k)] * invNorm;

    // Spectral-flux percussive transient detector (rejects kick/snare/hi-hat hits from smearing chroma)
    float spectralFlux = 0.0f;
    const int kFluxMin = juce::jlimit(1, numBins - 1, static_cast<int>(60.0f / binHz));
    const int kFluxMax = juce::jlimit(kFluxMin + 1, numBins, static_cast<int>(4000.0f / binHz));
    for (int k = kFluxMin; k <= kFluxMax; ++k)
    {
        const float diff = magSpectrum[static_cast<size_t>(k)] - prevMagSpectrum[static_cast<size_t>(k)];
        if (diff > 0.0f)
            spectralFlux += diff;
        prevMagSpectrum[static_cast<size_t>(k)] = magSpectrum[static_cast<size_t>(k)];
    }
    const bool isTransientFrame = hasPrevMag && (spectralFlux > fluxEma * 1.85f) && (spectralFlux > 0.12f);
    fluxEma = hasPrevMag ? (fluxEma * 0.85f + spectralFlux * 0.15f) : spectralFlux;
    hasPrevMag = true;

    // Real-time YIN Single-Note Pitch + Octave Detector & Song Note Transcriber
    detectMonophonicPitchYIN(frameSamples, winSize, sr, rmsDb);
    const double frameT = isOfflinePass ? offlineTimelineSec : liveTimelineSec;
    const double frameDur = static_cast<double>(std::max(512, winSize / 4)) / std::max(8000.0, sr);
    transcribeFrameNotes(fftSize, binHz, rmsDb, frameT, frameDur);

    // Update 24-band log spectrum for UI dome
    for (int b = 0; b < DetectorTelemetry::kNumSpectrumBands; ++b)
    {
        const float fLow  = 50.0f * std::pow(2.0f, static_cast<float>(b) * 0.35f);
        const float fHigh = 50.0f * std::pow(2.0f, static_cast<float>(b + 1) * 0.35f);
        const int kStart = juce::jlimit(1, numBins - 1, static_cast<int>(fLow / binHz));
        const int kEnd   = juce::jlimit(kStart, numBins, static_cast<int>(fHigh / binHz));

        float peakMag = 0.0f;
        for (int k = kStart; k <= kEnd; ++k)
            peakMag = std::max(peakMag, magSpectrum[static_cast<size_t>(k)]);

        const float db = juce::Decibels::gainToDecibels(peakMag, -60.0f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 55.0f) / 50.0f);
        const float prev = telemetry.spectrumBands[static_cast<size_t>(b)].load(std::memory_order_relaxed);
        telemetry.spectrumBands[static_cast<size_t>(b)].store(prev * 0.55f + norm * 0.45f, std::memory_order_relaxed);
    }

    // Tonality vs Percussion check:
    // Solo instruments (flute, vocal, bass) have energy concentrated in a few harmonic peaks,
    // whereas drum loops / noise spread energy broadly across the spectrum.
    const int flatStart = juce::jlimit(1, numBins - 1, static_cast<int>(60.0f / binHz));
    const int flatEnd   = juce::jlimit(flatStart + 1, numBins, static_cast<int>(4000.0f / binHz));
    double totalPow = 0.0;
    float maxBinPow = 0.0f;
    double topHarmonicPow = 0.0;
    int flatCount = 0;

    // Collect top-16 bin powers to measure harmonic concentration
    std::array<float, 16> topBins {};
    for (int k = flatStart; k <= flatEnd; ++k)
    {
        const float p = magSpectrum[static_cast<size_t>(k)] * magSpectrum[static_cast<size_t>(k)];
        totalPow += static_cast<double>(p);
        maxBinPow = std::max(maxBinPow, p);
        ++flatCount;

        if (p > topBins[0])
        {
            topBins[0] = p;
            // keep topBins[0] as the smallest of the top 16
            for (size_t j = 0; j + 1 < topBins.size() && topBins[j] > topBins[j + 1]; ++j)
                std::swap(topBins[j], topBins[j + 1]);
        }
    }

    for (float tb : topBins)
        topHarmonicPow += static_cast<double>(tb);

    float tonality = 0.0f;
    if (flatCount > 0 && totalPow > 1e-12)
    {
        const float avgPow = static_cast<float>(totalPow / static_cast<double>(flatCount));
        const float crest = std::sqrt(maxBinPow / std::max(1e-12f, avgPow));
        const float concentration = static_cast<float>(topHarmonicPow / totalPow); // 1.0 = pure harmonics, ~0.05 = noise/drums
        const float crestScore = juce::jlimit(0.0f, 1.0f, (crest - 2.2f) / 7.5f);
        const float concScore  = juce::jlimit(0.0f, 1.0f, (concentration - 0.14f) / 0.55f);
        tonality = juce::jlimit(0.0f, 1.0f, 0.45f * crestScore + 0.55f * concScore);
    }

    // Precompute 36-bin (1/3 semitone) lookup table once per (fftSize, sr) for tuning-invariant accuracy
    if (cachedMapFftSize != fftSize || std::abs(cachedMapSampleRate - sr) > 1.0)
    {
        cachedMapFftSize = fftSize;
        cachedMapSampleRate = sr;
        cachedBinMap.clear();
        const int kMin = juce::jlimit(2, numBins - 2, static_cast<int>(55.0f / binHz));
        const int kMax = juce::jlimit(kMin + 1, numBins - 1, static_cast<int>(4186.0f / binHz));
        cachedBinMap.reserve(static_cast<size_t>(kMax - kMin + 1));

        for (int k = kMin; k <= kMax; ++k)
        {
            const float freq = static_cast<float>(k) * binHz;
            float bandWeight = 1.0f;
            if (freq < 260.0f) bandWeight = 1.25f;
            else if (freq > 1500.0f) bandWeight = 0.70f;

            const float midi = 69.0f + 12.0f * std::log2(freq / 440.0f);
            const int bin36 = ((static_cast<int>(std::round(midi * 3.0f)) % 36) + 36) % 36;
            cachedBinMap.push_back({ k, bin36, bandWeight });
        }
    }

    // Essentia Two-Band HPCP (40-500 Hz Low Band + 500-4186 Hz High Band)
    // Prevents bright synths/cymbals from drowning out the bassline & root!
    std::array<float, 36> chroma36Lo {};
    std::array<float, 36> chroma36Hi {};
    std::array<float, 12> frameBassChroma {};
    const int kSplit220 = juce::jlimit(2, numBins - 1, static_cast<int>(220.0f / binHz));
    const int kBassMax  = juce::jlimit(2, numBins - 1, static_cast<int>(260.0f / binHz));

    for (const auto& bm : cachedBinMap)
    {
        const float mag = magSpectrum[static_cast<size_t>(bm.k)];
        if (mag <= 1e-6f)
            continue;

        // Spectral peak picking: reject inter-harmonic leakage & broadband noise
        const bool isPeak = (mag >= magSpectrum[static_cast<size_t>(bm.k - 1)] &&
                             mag >= magSpectrum[static_cast<size_t>(bm.k + 1)]);
        const float peakWeight = isPeak ? 1.0f : 0.20f;

        // Sub-harmonic check (k/2 and k/3): down-weight upper harmonics so 3rd/5th overtones don't pollute key
        float harmonicSuppress = 1.0f;
        if (bm.k >= 6)
        {
            const float sub2 = magSpectrum[static_cast<size_t>(bm.k / 2)];
            const float sub3 = magSpectrum[static_cast<size_t>(bm.k / 3)];
            if (sub2 > mag * 0.45f || sub3 > mag * 0.40f)
                harmonicSuppress = 0.32f;
        }

        const float w = bm.weight * peakWeight * harmonicSuppress * std::log1p(14.0f * mag);
        if (bm.k <= kSplit220)
            chroma36Lo[static_cast<size_t>(bm.bin36)] += w;
        else
            chroma36Hi[static_cast<size_t>(bm.bin36)] += w;

        if (bm.k <= kBassMax)
        {
            const int pc = (bm.bin36 / 3) % 12;
            frameBassChroma[static_cast<size_t>(pc)] += w;
        }
    }

    // Smart Two-Band HPCP: boost sub-bass (<220 Hz) only when a bright mix has quiet bass
    float maxLo = 0.0f, maxHi = 0.0f;
    for (int i = 0; i < 36; ++i)
    {
        maxLo = std::max(maxLo, chroma36Lo[static_cast<size_t>(i)]);
        maxHi = std::max(maxHi, chroma36Hi[static_cast<size_t>(i)]);
    }

    const bool useTwoBand = (maxLo > 0.15f * maxHi) && (maxLo < 0.55f * maxHi);
    std::array<float, 36> chroma36 {};
    for (int i = 0; i < 36; ++i)
    {
        if (useTwoBand)
        {
            const float loNorm = chroma36Lo[static_cast<size_t>(i)] / maxLo;
            const float hiNorm = chroma36Hi[static_cast<size_t>(i)] / maxHi;
            chroma36[static_cast<size_t>(i)] = 0.45f * loNorm + 0.55f * hiNorm;
        }
        else
        {
            chroma36[static_cast<size_t>(i)] = chroma36Lo[static_cast<size_t>(i)] + chroma36Hi[static_cast<size_t>(i)];
        }
    }

    // Find optimal signed 1/3-semitone tuning alignment (-1, 0, +1) only if clearly detuned
    float phaseEnergy[3] = { 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < 36; ++i)
        phaseEnergy[i % 3] += chroma36[static_cast<size_t>(i)];

    int signedShift = 0;
    if (phaseEnergy[1] > phaseEnergy[0] * 1.20f && phaseEnergy[1] >= phaseEnergy[2])
        signedShift = 1;
    else if (phaseEnergy[2] > phaseEnergy[0] * 1.20f && phaseEnergy[2] > phaseEnergy[1])
        signedShift = -1;

    const float totalPh = phaseEnergy[0] + phaseEnergy[1] + phaseEnergy[2];
    if (totalPh > 1e-6f)
    {
        const float centsEst = juce::jlimit(-49.0f, 49.0f, ((phaseEnergy[1] - phaseEnergy[2]) / totalPh) * 65.0f);
        const float prevCents = telemetry.tuningOffsetCents.load(std::memory_order_relaxed);
        telemetry.tuningOffsetCents.store(prevCents * 0.70f + centsEst * 0.30f, std::memory_order_relaxed);
    }

    std::array<float, 12> frameChroma {};
    for (int pc = 0; pc < 12; ++pc)
    {
        const int center = (pc * 3 + signedShift + 36) % 36;
        const int left   = (center + 35) % 36;
        const int right  = (center + 1) % 36;
        frameChroma[static_cast<size_t>(pc)] = chroma36[static_cast<size_t>(center)]
                                           + 0.45f * (chroma36[static_cast<size_t>(left)] + chroma36[static_cast<size_t>(right)]);
    }

    // Normalize frame chroma + Essentia pcpThreshold (0.18) + nonLinear peak sharpening + transient gate
    float maxChroma = 0.0f;
    for (float v : frameChroma) maxChroma = std::max(maxChroma, v);
    if (maxChroma > 1e-6f)
    {
        for (size_t i = 0; i < 12; ++i)
        {
            float v = frameChroma[i] / maxChroma;
            if (v < 0.08f)
                v = 0.0f;
            if (isTransientFrame)
                v *= 0.25f;
            frameChroma[i] = v;
            telemetry.chromaEnergy[i].store(v, std::memory_order_relaxed);
        }
    }
    if (isTransientFrame)
        tonality *= 0.45f;

    float maxBass = 0.0f;
    for (float v : frameBassChroma) maxBass = std::max(maxBass, v);
    if (maxBass > 1e-6f)
        for (size_t i = 0; i < 12; ++i)
            frameBassChroma[i] /= maxBass;

    // Manual capture mode (or one-click Analyze pressed while in Auto mode)
    if (cfg.detectionMode == 1 || isManualFrame)
    {
        if (!isManualFrame)
            return;

        ++manualTotalFrames;
        if (tonality >= 0.05f)
        {
            const float w = std::max(0.15f, tonality);
            for (size_t i = 0; i < 12; ++i)
            {
                manualChromaAccum[i] += frameChroma[i] * w;
                manualBassAccum[i]   += frameBassChroma[i] * w;
            }
            manualTonalityAccum += tonality;
            ++manualTonalFrames;
        }

        const float prog = juce::jlimit(0.0f, 1.0f, static_cast<float>(manualTotalFrames) / static_cast<float>(manualTargetFrames));
        telemetry.manualProgress.store(prog, std::memory_order_relaxed);

        if (manualTotalFrames >= manualTargetFrames)
        {
            manualActive.store(false, std::memory_order_relaxed);
            telemetry.isManualCapturing.store(false, std::memory_order_relaxed);
            if (manualTonalFrames >= 1)
            {
                auto res = estimateKeyFromChroma(manualChromaAccum, manualBassAccum, manualTonalityAccum / static_cast<float>(manualTonalFrames), cfg);
                if (res.valid)
                {
                    if (cfg.scalePreference != 3 && cfg.scalePreference != 4)
                    {
                        float bestSc = 0.0f, marginSc = 0.0f, lockSc = 0.0f;
                        const auto gRoot = evaluateGlobalRootKey(manualChromaAccum, manualBassAccum, bestSc, marginSc, lockSc, -1, 0);
                        if (gRoot.first >= 0)
                        {
                            res.parentRootNote  = gRoot.first;
                            res.parentScaleType = gRoot.second;
                            lockedGlobalRoot    = gRoot.first;
                            lockedGlobalScale   = gRoot.second;
                        }
                    }
                    commitTelemetryResult(res, true);
                }
            }
        }
        return;
    }

    // Auto mode: Temporal smoothing
    static constexpr float kSmoothAlphas[4] = { 0.65f, 0.38f, 0.22f, 0.10f };
    const float alpha = kSmoothAlphas[juce::jlimit(0, 3, cfg.smoothingIdx)];

    // Always feed chroma when audio is above noise floor
    const float tonalityGate = std::max(alpha * 0.35f, alpha * tonality);
    for (size_t i = 0; i < 12; ++i)
    {
        smoothedChroma[i]     = smoothedChroma[i] * (1.0f - tonalityGate) + frameChroma[i] * tonalityGate;
        smoothedBassChroma[i] = smoothedBassChroma[i] * (1.0f - tonalityGate) + frameBassChroma[i] * tonalityGate;
    }

    smoothedTonality = smoothedTonality * (1.0f - alpha) + tonality * alpha;

    // Long-horizon tonal-gated Global Root Scale accumulator
    if (tonality >= 0.20f)
    {
        // If short-term local key strongly disagrees with lockedGlobalRoot for >= 8 tonal hops,
        // accelerate global adaptation so back-to-back loop switches update cleanly
        bool fastLoopSwitch = false;
        if (lockedGlobalRoot >= 0)
        {
            float locBest = 0.0f, locMarg = 0.0f, locLocked = 0.0f;
            const auto locCand = evaluateGlobalRootKey(smoothedChroma, smoothedBassChroma,
                                                       locBest, locMarg, locLocked,
                                                       lockedGlobalRoot, lockedGlobalScale);
            if (locCand.first >= 0 && (locCand.first != lockedGlobalRoot || locCand.second != lockedGlobalScale)
                && locBest > locLocked + 0.12f)
            {
                ++localMismatchStreak;
                if (localMismatchStreak >= 8)
                    fastLoopSwitch = true;
            }
            else
            {
                localMismatchStreak = 0;
            fluxEma = 0.0f;
            hasPrevMag = false;
            std::fill(prevMagSpectrum.begin(), prevMagSpectrum.end(), 0.0f);
            }
        }

        const float gAlpha = fastLoopSwitch
                                 ? 0.26f
                                 : juce::jlimit(0.025f, 0.08f, 0.045f * tonality);
        for (size_t i = 0; i < 12; ++i)
        {
            globalChroma[i]     = globalChroma[i] * (1.0f - gAlpha) + frameChroma[i] * gAlpha;
            globalBassChroma[i] = globalBassChroma[i] * (1.0f - gAlpha) + frameBassChroma[i] * gAlpha;
        }
        ++globalTonalFrames;

        float bestSc = 0.0f, marginSc = 0.0f, lockedSc = 0.0f;
        const auto gCand = evaluateGlobalRootKey(globalChroma, globalBassChroma,
                                                 bestSc, marginSc, lockedSc,
                                                 lockedGlobalRoot, lockedGlobalScale);

        if (lockedGlobalRoot < 0)
        {
            // Minimum tonal evidence gate: wait for ~8 tonal hops before first Global Root lock
            if (globalTonalFrames >= 8 && gCand.first >= 0 && bestSc >= 0.40f)
            {
                lockedGlobalRoot    = gCand.first;
                lockedGlobalScale   = gCand.second;
                globalModStreak     = 0;
                localMismatchStreak = 0;
            fluxEma = 0.0f;
            hasPrevMag = false;
            std::fill(prevMagSpectrum.begin(), prevMagSpectrum.end(), 0.0f);
            }
        }
        else if (gCand.first >= 0)
        {
            if (gCand.first == lockedGlobalRoot && gCand.second == lockedGlobalScale)
            {
                globalModStreak = 0;
            }
            else if (bestSc > lockedSc + 0.08f && marginSc >= 0.03f)
            {
                if (gCand.first == globalModCandRoot && gCand.second == globalModCandScale)
                    ++globalModStreak;
                else
                {
                    globalModCandRoot  = gCand.first;
                    globalModCandScale = gCand.second;
                    globalModStreak    = 1;
                }

                const int requiredModHops = fastLoopSwitch ? 6 : 24;
                if (globalModStreak >= requiredModHops)
                {
                    lockedGlobalRoot    = gCand.first;
                    lockedGlobalScale   = gCand.second;
                    globalModStreak     = 0;
                    localMismatchStreak = 0;
            fluxEma = 0.0f;
            hasPrevMag = false;
            std::fill(prevMagSpectrum.begin(), prevMagSpectrum.end(), 0.0f);
                }
            }
            else
            {
                globalModStreak = 0;
            }
        }
    }

    // Sequential Chord Detection (when tonal energy is clear)
    if (tonality > 0.35f)
        detectAndPushChord(frameChroma, frameBassChroma);

    auto res = estimateKeyFromChroma(smoothedChroma, smoothedBassChroma, smoothedTonality, cfg);
    if (!res.valid)
        return;

    // Override parentRootNote with the rock-solid locked Global Root Scale
    res.parentRootNote  = lockedGlobalRoot;
    res.parentScaleType = lockedGlobalScale;

    // Hysteresis to prevent rapid flickering in Auto mode
    const int requiredStreak = (cfg.smoothingIdx == 0) ? 1 : (cfg.smoothingIdx == 1 ? 2 : (cfg.smoothingIdx == 2 ? 2 : 4));
    if (res.rootNote == committedRoot && res.scaleType == committedScale)
    {
        candidateRoot = res.rootNote;
        candidateScale = res.scaleType;
        candidateStreak = 0;
        commitTelemetryResult(res, false);
    }
    else
    {
        if (res.rootNote == candidateRoot && res.scaleType == candidateScale)
            ++candidateStreak;
        else
        {
            candidateRoot = res.rootNote;
            candidateScale = res.scaleType;
            candidateStreak = 1;
        }

        if (candidateStreak >= requiredStreak || committedRoot < 0)
        {
            candidateStreak = 0;
            commitTelemetryResult(res, true);
        }
    }
}

KeyAnalysisResult KeyDetectorEngine::estimateKeyFromChroma(const std::array<float, 12>& chroma,
                                                           const std::array<float, 12>& bassChroma,
                                                           float avgTonality,
                                                           const KeyDetectionConfig& cfg) const noexcept
{
    KeyAnalysisResult out;
    out.tonalityScore = avgTonality;

    float chromaSum = 0.0f;
    for (float v : chroma) chromaSum += v;
    if (chromaSum < 1e-5f)
        return out;

    // Normalize chroma & bassChroma for tonic anchoring
    float maxC = 0.0f, maxB = 0.0f;
    for (float v : chroma) maxC = std::max(maxC, v);
    for (float v : bassChroma) maxB = std::max(maxB, v);

    std::array<bool, 12> activeNotes {};
    int activeNoteCount = 0;
    const float noteThresh = maxC * 0.22f;
    for (int i = 0; i < 12; ++i)
    {
        if (chroma[static_cast<size_t>(i)] >= noteThresh && noteThresh > 1e-6f)
        {
            activeNotes[static_cast<size_t>(i)] = true;
            ++activeNoteCount;
        }
    }

    // Pentatonic sparsity cue: if top-5 bins hold >85% of energy, favor 5-note scales
    std::array<float, 12> sortedC = chroma;
    std::sort(sortedC.begin(), sortedC.end(), std::greater<float>());
    float top5Sum = 0.0f;
    for (int i = 0; i < 5; ++i)
        top5Sum += sortedC[static_cast<size_t>(i)];
    const float top5Ratio = top5Sum / std::max(1e-6f, chromaSum);
    const bool isPentatonicSparse = (top5Ratio > 0.85f);

    std::array<KeyAnalysisResult::RankedScale, 4> top4 {};
    auto consider = [&](int root, int scale, float corrScore)
    {
        // Hybrid Scaler-style score:
        // 70% Chroma Correlation + 27% Note-Match Ratio + 3% Tonic/Bass Root Anchor
        int matched = 0;
        if (activeNoteCount > 0)
        {
            const auto mask = buildScaleNoteMask(root, scale);
            for (int pc = 0; pc < 12; ++pc)
                if (activeNotes[static_cast<size_t>(pc)] && mask[static_cast<size_t>(pc)])
                    ++matched;
        }
        const float noteMatch = (activeNoteCount > 0) ? (static_cast<float>(matched) / static_cast<float>(activeNoteCount)) : 1.0f;

        const float rootChroma = (maxC > 1e-6f) ? (chroma[static_cast<size_t>(root)] / maxC) : 0.0f;
        const float bassAnchor = (maxB > 1e-6f) ? (bassChroma[static_cast<size_t>(root)] / maxB) : rootChroma;
        const float rootScore  = 0.35f * bassAnchor + 0.65f * rootChroma;

        const bool isPent = (scale == static_cast<int>(ScaleType::PentatonicMajor)
                          || scale == static_cast<int>(ScaleType::PentatonicMinor));
        const float sparsityAdj = isPent ? (isPentatonicSparse ? 0.05f : -0.06f)
                                         : (isPentatonicSparse ? -0.05f : 0.0f);

        const float score = 0.70f * corrScore
                          + 0.27f * (noteMatch * 2.0f - 1.0f)
                          + 0.03f * (rootScore * 2.0f - 1.0f)
                          + sparsityAdj;

        KeyAnalysisResult::RankedScale cand { root, scale, matched, activeNoteCount, score };
        for (size_t idx = 0; idx < 4; ++idx)
        {
            if (cand.score > top4[idx].score)
            {
                for (size_t shift = 3; shift > idx; --shift)
                    top4[shift] = top4[shift - 1];
                top4[idx] = cand;
                break;
            }
        }
    };

    const bool allowMajor       = (cfg.majorMinorFilter != 2);
    const bool allowMinor       = (cfg.majorMinorFilter != 1);
    const int  pref             = cfg.scalePreference;
    const bool allowMajorMinor  = (pref == 0 || pref == 1);
    const bool allowModesPent   = (pref == 1 || pref == 2);
    const bool allowIndianRagas = (pref == 1 || pref == 3);
    const bool allowArabicMaqam = (pref == 1 || pref == 4);

    for (int root = 0; root < 12; ++root)
    {
        if (allowMajorMinor)
        {
            if (allowMajor)
                consider(root, static_cast<int>(ScaleType::Major), pearsonCorrelation(chroma, kMajorProfile, root));
            if (allowMinor)
                consider(root, static_cast<int>(ScaleType::Minor), pearsonCorrelation(chroma, kMinorProfile, root));
        }

        if (allowModesPent)
        {
            if (allowMinor)
            {
                const bool hasRaised7 = activeNotes[static_cast<size_t>((root + 11) % 12)];
                const float harmMul = hasRaised7 ? 0.96f : 0.86f;
                const float melMul  = hasRaised7 ? 0.95f : 0.85f;
                consider(root, static_cast<int>(ScaleType::HarmonicMinor), pearsonCorrelation(chroma, kHarmonicMinorProfile, root) * harmMul);
                consider(root, static_cast<int>(ScaleType::MelodicMinor), pearsonCorrelation(chroma, kMelodicMinorProfile, root) * melMul);
                consider(root, static_cast<int>(ScaleType::Dorian), pearsonCorrelation(chroma, kDorianProfile, root) * 0.97f);
                consider(root, static_cast<int>(ScaleType::Phrygian), pearsonCorrelation(chroma, kPhrygianProfile, root) * 0.96f);
                consider(root, static_cast<int>(ScaleType::Locrian), pearsonCorrelation(chroma, kLocrianProfile, root) * 0.94f);
                consider(root, static_cast<int>(ScaleType::PentatonicMinor), pearsonCorrelation(chroma, kPentMinorProfile, root) * 0.96f);
                consider(root, static_cast<int>(ScaleType::Blues), pearsonCorrelation(chroma, kBluesProfile, root) * 0.95f);
            }
            if (allowMajor)
            {
                consider(root, static_cast<int>(ScaleType::Mixolydian), pearsonCorrelation(chroma, kMixolydianProfile, root) * 0.97f);
                consider(root, static_cast<int>(ScaleType::Lydian), pearsonCorrelation(chroma, kLydianProfile, root) * 0.96f);
                consider(root, static_cast<int>(ScaleType::PentatonicMajor), pearsonCorrelation(chroma, kPentMajorProfile, root) * 0.96f);
                consider(root, static_cast<int>(ScaleType::MajorBlues), pearsonCorrelation(chroma, kMajorBluesProfile, root) * 0.95f);
            }
        }

        if (allowIndianRagas)
        {
            consider(root, static_cast<int>(ScaleType::Bilawal),  pearsonCorrelation(chroma, kMajorProfile, root) * 0.95f);
            consider(root, static_cast<int>(ScaleType::Yaman),    pearsonCorrelation(chroma, kLydianProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Khamaj),   pearsonCorrelation(chroma, kMixolydianProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Bhairav),  pearsonCorrelation(chroma, kBhairavProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Bhairavi), pearsonCorrelation(chroma, kPhrygianProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Kafi),     pearsonCorrelation(chroma, kDorianProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Asavari),  pearsonCorrelation(chroma, kMinorProfile, root) * 0.95f);
            consider(root, static_cast<int>(ScaleType::Todi),     pearsonCorrelation(chroma, kTodiProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Marwa),    pearsonCorrelation(chroma, kMarwaProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Poorvi),   pearsonCorrelation(chroma, kPoorviProfile, root) * 0.97f);
        }

        if (allowArabicMaqam)
        {
            consider(root, static_cast<int>(ScaleType::Hijaz),    pearsonCorrelation(chroma, kHijazProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Bayati),   pearsonCorrelation(chroma, kBayatiProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Rast),     pearsonCorrelation(chroma, kRastProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Nahawand), pearsonCorrelation(chroma, kNahawandProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Kurd),     pearsonCorrelation(chroma, kKurdProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Saba),     pearsonCorrelation(chroma, kSabaProfile, root) * 0.97f);
            consider(root, static_cast<int>(ScaleType::Sikah),    pearsonCorrelation(chroma, kSikahProfile, root) * 0.96f);
            consider(root, static_cast<int>(ScaleType::Ajam),     pearsonCorrelation(chroma, kAjamProfile, root) * 0.95f);
        }
    }

    if (top4[0].rootNote < 0)
        return out;

    const float bestScore   = top4[0].score;
    const float secondScore = (top4[1].rootNote >= 0) ? top4[1].score : -1.0f;
    const float margin = std::max(0.0f, bestScore - secondScore);

    // Map correlation + margin + tonality to 0..99% confidence (clear tonal tracks reach 90%+)
    const float corrFactor   = juce::jlimit(0.0f, 1.0f, (bestScore - 0.05f) / 0.55f);
    const float marginFactor = juce::jlimit(0.0f, 1.0f, margin / 0.09f);
    const float toneFactor   = juce::jlimit(0.0f, 1.0f, avgTonality / 0.75f);

    float rawConf = 100.0f * (0.62f * corrFactor + 0.18f * marginFactor + 0.20f * toneFactor);
    if (avgTonality < 0.45f)
        rawConf *= (avgTonality / 0.70f);

    out.rootNote          = top4[0].rootNote;
    out.scaleType         = top4[0].scaleType;
    const auto parent     = computeParentRootScale(out.rootNote, out.scaleType);
    out.parentRootNote    = parent.first;
    out.parentScaleType   = parent.second;
    out.confidencePercent = juce::jlimit(12.0f, 99.0f, rawConf);
    out.isLowTonalContent = (avgTonality < 0.45f);
    out.valid             = true;
    out.topScales         = top4;
    return out;
}

std::pair<int, int> KeyDetectorEngine::evaluateGlobalRootKey(const std::array<float, 12>& gChroma,
                                                             const std::array<float, 12>& gBass,
                                                             float& outBestScore,
                                                             float& outMargin,
                                                             float& outLockedScore,
                                                             int currentLockedRoot,
                                                             int currentLockedScale) const noexcept
{
    static constexpr std::array<float, 12> kBassMaj = { 1.0f, 0.0f, 0.0f, 0.0f, 0.25f, 0.30f, 0.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f };
    static constexpr std::array<float, 12> kBassMin = { 1.0f, 0.0f, 0.0f, 0.25f, 0.0f, 0.30f, 0.0f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f };

    float maxC = 0.0f, maxB = 0.0f;
    for (float v : gChroma) maxC = std::max(maxC, v);
    for (float v : gBass)   maxB = std::max(maxB, v);
    if (maxC < 1e-6f)
    {
        outBestScore = 0.0f;
        outMargin = 0.0f;
        outLockedScore = 0.0f;
        return { -1, 0 };
    }

    int bestRoot = -1, bestScale = 0;
    int secondRoot = -1, secondScale = 0;
    float bestScore = -2.0f, secondScore = -2.0f;
    outLockedScore = -2.0f;

    for (int r = 0; r < 12; ++r)
    {
        for (int s = 0; s < 2; ++s)
        {
            const float cFull = pearsonCorrelation(gChroma, s == 0 ? kMajorProfile : kMinorProfile, r);
            const float cBass = (maxB > 1e-6f)
                                  ? pearsonCorrelation(gBass, s == 0 ? kBassMaj : kBassMin, r)
                                  : cFull;
            const float score = 0.72f * cFull + 0.28f * cBass;

            if (r == currentLockedRoot && s == currentLockedScale)
                outLockedScore = score;

            if (score > bestScore)
            {
                secondScore = bestScore;
                secondRoot  = bestRoot;
                secondScale = bestScale;
                bestScore   = score;
                bestRoot    = r;
                bestScale   = s;
            }
            else if (score > secondScore)
            {
                secondScore = score;
                secondRoot  = r;
                secondScale = s;
            }
        }
    }

    outBestScore = bestScore;
    outMargin    = std::max(0.0f, bestScore - secondScore);

    // Explicit Relative Major / Minor Tie-Breaker (e.g. B Major vs G# Minor)
    if (bestRoot >= 0 && secondRoot >= 0 && bestScale != secondScale && (bestScore - secondScore) < 0.08f)
    {
        const int majR = (bestScale == 0) ? bestRoot : secondRoot;
        const int minR = (bestScale == 1) ? bestRoot : secondRoot;
        if ((majR + 9) % 12 == minR && maxB > 1e-6f)
        {
            const float eMaj = (gBass[static_cast<size_t>(majR)] + 0.5f * gBass[static_cast<size_t>((majR + 7) % 12)]) / maxB;
            const float eMin = (gBass[static_cast<size_t>(minR)] + 0.5f * gBass[static_cast<size_t>((minR + 7) % 12)]) / maxB;
            const float raised7 = gChroma[static_cast<size_t>((minR + 11) % 12)] / maxC;
            if (eMin > eMaj * 1.08f || (raised7 > 0.22f && eMaj <= eMin * 1.05f))
            {
                bestRoot  = minR;
                bestScale = 1;
            }
            else
            {
                bestRoot  = majR;
                bestScale = 0;
            }
        }
    }

    return { bestRoot, bestScale };
}

void KeyDetectorEngine::detectAndPushChord(const std::array<float, 12>& chroma,
                                           const std::array<float, 12>& bassChroma) noexcept
{
    struct ChordTpl { int quality; std::array<int, 5> intervals; int count; };
    static constexpr std::array<ChordTpl, 22> kTemplates = {{
        { static_cast<int>(ChordQuality::Major),         { 0, 4, 7, 0, 0 }, 3 },
        { static_cast<int>(ChordQuality::Minor),         { 0, 3, 7, 0, 0 }, 3 },
        { static_cast<int>(ChordQuality::Maj7),          { 0, 4, 7, 11, 0 }, 4 },
        { static_cast<int>(ChordQuality::Min7),          { 0, 3, 7, 10, 0 }, 4 },
        { static_cast<int>(ChordQuality::Dom7),          { 0, 4, 7, 10, 0 }, 4 },
        { static_cast<int>(ChordQuality::Sus4),          { 0, 5, 7, 0, 0 }, 3 },
        { static_cast<int>(ChordQuality::Sus2),          { 0, 2, 7, 0, 0 }, 3 },
        { static_cast<int>(ChordQuality::Dim),           { 0, 3, 6, 0, 0 }, 3 },
        { static_cast<int>(ChordQuality::Maj9),          { 0, 4, 7, 11, 2 }, 5 },
        { static_cast<int>(ChordQuality::Min9),          { 0, 3, 7, 10, 2 }, 5 },
        { static_cast<int>(ChordQuality::Add9),          { 0, 4, 7, 2, 0 }, 4 },
        { static_cast<int>(ChordQuality::SevenSus4),     { 0, 5, 7, 10, 0 }, 4 },
        { static_cast<int>(ChordQuality::Aug),           { 0, 4, 8, 0, 0 }, 3 },
        { static_cast<int>(ChordQuality::Min7b5),        { 0, 3, 6, 10, 0 }, 4 },
        { static_cast<int>(ChordQuality::Sixth),         { 0, 4, 7, 9, 0 }, 4 },
        { static_cast<int>(ChordQuality::MinorSixth),    { 0, 3, 7, 9, 0 }, 4 },
        { static_cast<int>(ChordQuality::Eleventh),      { 0, 4, 7, 10, 5 }, 5 },
        { static_cast<int>(ChordQuality::MinorEleventh), { 0, 3, 7, 10, 5 }, 5 },
        { static_cast<int>(ChordQuality::Thirteenth),    { 0, 4, 10, 2, 9 }, 5 },
        { static_cast<int>(ChordQuality::Maj13),         { 0, 4, 11, 2, 9 }, 5 },
        { static_cast<int>(ChordQuality::Dom7Sharp9),    { 0, 4, 7, 10, 3 }, 5 },
        { static_cast<int>(ChordQuality::Dom7Flat9),     { 0, 4, 7, 10, 1 }, 5 }
    }};

    float totalEnergy = 0.0f;
    for (float v : chroma) totalEnergy += v;
    if (totalEnergy < 0.5f)
        return;

    int bestRoot = -1;
    int bestQuality = 0;
    float bestScore = 0.42f;
    std::array<bool, 12> bestInChord {};

    // Diatonic context: reward chords whose tones fit the active detected key/scale
    const int keyRoot = telemetry.detectedRootNote.load(std::memory_order_relaxed);
    const int keyScale = telemetry.detectedScaleType.load(std::memory_order_relaxed);
    const bool hasKey = (keyRoot >= 0 && keyRoot < 12);
    const auto keyMask = hasKey ? buildScaleNoteMask(keyRoot, keyScale) : std::array<bool, 12> {};

    int strongestBassPc = -1;
    float strongestBassEnergy = 0.15f;
    for (int pc = 0; pc < 12; ++pc)
    {
        if (bassChroma[static_cast<size_t>(pc)] > strongestBassEnergy)
        {
            strongestBassEnergy = bassChroma[static_cast<size_t>(pc)];
            strongestBassPc = pc;
        }
    }

    for (int root = 0; root < 12; ++root)
    {
        const float bassBonus = bassChroma[static_cast<size_t>(root)] * 0.22f
                                + ((root == strongestBassPc) ? 0.12f : 0.0f);
        for (const auto& tpl : kTemplates)
        {
            float inSum = 0.0f;
            int diatonicHits = 0;
            int presentTones = 0;
            std::array<bool, 12> inChord {};
            for (int k = 0; k < tpl.count; ++k)
            {
                const int pc = (root + tpl.intervals[static_cast<size_t>(k)]) % 12;
                inChord[static_cast<size_t>(pc)] = true;
                const float cVal = chroma[static_cast<size_t>(pc)];
                inSum += cVal;
                if (cVal > 0.10f)
                    ++presentTones;
                if (hasKey && keyMask[static_cast<size_t>(pc)])
                    ++diatonicHits;
            }
            float outSum = 0.0f;
            for (int pc = 0; pc < 12; ++pc)
                if (!inChord[static_cast<size_t>(pc)])
                    outSum += chroma[static_cast<size_t>(pc)];

            const float normIn = inSum / static_cast<float>(tpl.count);
            const float penalty = outSum * 0.28f + static_cast<float>(tpl.count - presentTones) * 0.12f;
            const float completeBonus = (presentTones == tpl.count)
                                            ? (0.12f + 0.025f * static_cast<float>(tpl.count))
                                            : 0.0f;
            float triadBias = 0.0f;
            if (tpl.quality == static_cast<int>(ChordQuality::Major) || tpl.quality == static_cast<int>(ChordQuality::Minor))
                triadBias = 0.08f;
            else if (tpl.quality == static_cast<int>(ChordQuality::Sixth) || tpl.quality == static_cast<int>(ChordQuality::MinorSixth))
                triadBias = 0.05f;
            else if (tpl.quality == static_cast<int>(ChordQuality::Maj7) || tpl.quality == static_cast<int>(ChordQuality::Min7)
                     || tpl.quality == static_cast<int>(ChordQuality::Dom7) || tpl.quality == static_cast<int>(ChordQuality::Add9)
                     || tpl.quality == static_cast<int>(ChordQuality::SevenSus4))
                triadBias = 0.02f;
            else if (tpl.quality == static_cast<int>(ChordQuality::Maj9) || tpl.quality == static_cast<int>(ChordQuality::Min9)
                     || tpl.quality == static_cast<int>(ChordQuality::Eleventh) || tpl.quality == static_cast<int>(ChordQuality::MinorEleventh)
                     || tpl.quality == static_cast<int>(ChordQuality::Thirteenth) || tpl.quality == static_cast<int>(ChordQuality::Maj13)
                     || tpl.quality == static_cast<int>(ChordQuality::Dom7Sharp9) || tpl.quality == static_cast<int>(ChordQuality::Dom7Flat9))
                triadBias = 0.005f;
            else if (tpl.quality == static_cast<int>(ChordQuality::Dim) || tpl.quality == static_cast<int>(ChordQuality::Aug)
                     || tpl.quality == static_cast<int>(ChordQuality::Min7b5))
                triadBias = -0.03f;
            const float diatonicBonus = hasKey
                ? (0.10f * static_cast<float>(diatonicHits) / static_cast<float>(tpl.count))
                : 0.0f;
            const float score = normIn + bassBonus + triadBias + diatonicBonus + completeBonus - penalty;

            if (score > bestScore)
            {
                bestScore = score;
                bestRoot = root;
                bestQuality = tpl.quality;
                bestInChord = inChord;
            }
        }
    }

    if (bestRoot < 0)
        return;

    // Slash-chord / bass-inversion detection (< 220 Hz bass chroma)
    int bestBass = -1;
    float strongestBassVal = 0.0f;
    for (int pc = 0; pc < 12; ++pc)
    {
        const float bv = bassChroma[static_cast<size_t>(pc)];
        if (bv > strongestBassVal)
        {
            strongestBassVal = bv;
            bestBass = pc;
        }
    }
    const float rootBassVal = bassChroma[static_cast<size_t>(bestRoot)];
    if (bestBass == bestRoot || strongestBassVal < 0.28f || strongestBassVal < rootBassVal * 1.35f
        || !bestInChord[static_cast<size_t>(bestBass)])
    {
        bestBass = -1;
    }

    if (bestRoot == lastChordRoot && bestQuality == lastChordQuality && bestBass == lastChordBass)
    {
        chordStreak = 0;
        return;
    }

    if (bestRoot == chordCandidateRoot && bestQuality == chordCandidateQuality && bestBass == chordCandidateBass)
        ++chordStreak;
    else
    {
        chordCandidateRoot = bestRoot;
        chordCandidateQuality = bestQuality;
        chordCandidateBass = bestBass;
        chordStreak = 1;
    }

    if (chordStreak >= 3 || lastChordRoot < 0)
    {
        chordStreak = 0;
        lastChordRoot = bestRoot;
        lastChordQuality = bestQuality;
        lastChordBass = bestBass;

        const int count = std::min(DetectorTelemetry::kMaxChordSlots, chordWriteCount + 1);
        for (int i = count - 1; i > 0; --i)
        {
            telemetry.chordHistory[static_cast<size_t>(i)].rootNote.store(
                telemetry.chordHistory[static_cast<size_t>(i - 1)].rootNote.load(std::memory_order_relaxed),
                std::memory_order_relaxed);
            telemetry.chordHistory[static_cast<size_t>(i)].quality.store(
                telemetry.chordHistory[static_cast<size_t>(i - 1)].quality.load(std::memory_order_relaxed),
                std::memory_order_relaxed);
            telemetry.chordHistory[static_cast<size_t>(i)].bassNote.store(
                telemetry.chordHistory[static_cast<size_t>(i - 1)].bassNote.load(std::memory_order_relaxed),
                std::memory_order_relaxed);
        }
        telemetry.chordHistory[0].rootNote.store(bestRoot, std::memory_order_relaxed);
        telemetry.chordHistory[0].quality.store(bestQuality, std::memory_order_relaxed);
        telemetry.chordHistory[0].bassNote.store(bestBass, std::memory_order_relaxed);
        chordWriteCount = count;
        telemetry.chordCount.store(count, std::memory_order_relaxed);
        telemetry.chordGeneration.fetch_add(1, std::memory_order_release);
    }
}

void KeyDetectorEngine::commitTelemetryResult(const KeyAnalysisResult& res, bool bumpGeneration) noexcept
{
    committedRoot  = res.rootNote;
    committedScale = res.scaleType;

    telemetry.detectedRootNote.store(res.rootNote, std::memory_order_relaxed);
    telemetry.detectedScaleType.store(res.scaleType, std::memory_order_relaxed);
    telemetry.parentRootNote.store(res.parentRootNote, std::memory_order_relaxed);
    telemetry.parentScaleType.store(res.parentScaleType, std::memory_order_relaxed);
    telemetry.confidencePercent.store(res.confidencePercent, std::memory_order_relaxed);
    telemetry.tonalityScore.store(res.tonalityScore, std::memory_order_relaxed);
    telemetry.isLowTonalContent.store(res.isLowTonalContent, std::memory_order_relaxed);

    const auto maskArr = buildScaleNoteMask(res.rootNote, res.scaleType);
    uint16_t maskBits = 0;
    for (int i = 0; i < 12; ++i)
    {
        if (maskArr[static_cast<size_t>(i)])
            maskBits |= static_cast<uint16_t>(1u << i);
    }
    telemetry.scaleNoteMask.store(maskBits, std::memory_order_relaxed);

    for (size_t i = 0; i < 4; ++i)
    {
        telemetry.topScales[i].rootNote.store(res.topScales[i].rootNote, std::memory_order_relaxed);
        telemetry.topScales[i].scaleType.store(res.topScales[i].scaleType, std::memory_order_relaxed);
        telemetry.topScales[i].matchedNotes.store(res.topScales[i].matchedNotes, std::memory_order_relaxed);
        telemetry.topScales[i].totalNotes.store(res.topScales[i].totalNotes, std::memory_order_relaxed);
    }

    if (bumpGeneration && res.rootNote >= 0)
        telemetry.resultGeneration.fetch_add(1, std::memory_order_release);
}

KeyAnalysisResult KeyDetectorEngine::analyzeChromaDirect(const std::array<float, 12>& chroma,
                                                         const std::array<float, 12>& bassChroma,
                                                         const KeyDetectionConfig& cfg)
{
    const auto res = estimateKeyFromChroma(chroma, bassChroma, 0.98f, cfg);
    if (res.valid)
        commitTelemetryResult(res, true);
    return res;
}

void KeyDetectorEngine::clearChordHistory() noexcept
{
    lastChordRoot = -1;
    lastChordQuality = 0;
    lastChordBass = -1;
    chordCandidateRoot = -1;
    chordCandidateQuality = 0;
    chordCandidateBass = -1;
    chordStreak = 0;
    chordWriteCount = 0;
    telemetry.chordCount.store(0, std::memory_order_relaxed);
    telemetry.chordGeneration.fetch_add(1, std::memory_order_release);
}

void KeyDetectorEngine::deleteChordAt(int slotIndex) noexcept
{
    const int count = std::min(DetectorTelemetry::kMaxChordSlots,
                               telemetry.chordCount.load(std::memory_order_relaxed));
    if (slotIndex < 0 || slotIndex >= count)
        return;

    for (int i = slotIndex; i < count - 1; ++i)
    {
        telemetry.chordHistory[static_cast<size_t>(i)].rootNote.store(
            telemetry.chordHistory[static_cast<size_t>(i + 1)].rootNote.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
        telemetry.chordHistory[static_cast<size_t>(i)].quality.store(
            telemetry.chordHistory[static_cast<size_t>(i + 1)].quality.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
        telemetry.chordHistory[static_cast<size_t>(i)].bassNote.store(
            telemetry.chordHistory[static_cast<size_t>(i + 1)].bassNote.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
    }
    chordWriteCount = std::max(0, count - 1);
    telemetry.chordCount.store(chordWriteCount, std::memory_order_relaxed);
    telemetry.chordGeneration.fetch_add(1, std::memory_order_release);
}

void KeyDetectorEngine::pushCustomChord(int rootNote, int quality, int bassNote) noexcept
{
    if (rootNote < 0 || rootNote >= 12)
        return;

    const int cur = std::min(DetectorTelemetry::kMaxChordSlots,
                             telemetry.chordCount.load(std::memory_order_relaxed));
    const int count = std::min(DetectorTelemetry::kMaxChordSlots, cur + 1);
    for (int i = count - 1; i > 0; --i)
    {
        telemetry.chordHistory[static_cast<size_t>(i)].rootNote.store(
            telemetry.chordHistory[static_cast<size_t>(i - 1)].rootNote.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
        telemetry.chordHistory[static_cast<size_t>(i)].quality.store(
            telemetry.chordHistory[static_cast<size_t>(i - 1)].quality.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
        telemetry.chordHistory[static_cast<size_t>(i)].bassNote.store(
            telemetry.chordHistory[static_cast<size_t>(i - 1)].bassNote.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
    }
    telemetry.chordHistory[0].rootNote.store(rootNote, std::memory_order_relaxed);
    telemetry.chordHistory[0].quality.store(quality, std::memory_order_relaxed);
    telemetry.chordHistory[0].bassNote.store(bassNote, std::memory_order_relaxed);
    lastChordRoot = rootNote;
    lastChordQuality = quality;
    lastChordBass = bassNote;
    chordWriteCount = count;
    telemetry.chordCount.store(count, std::memory_order_relaxed);
    telemetry.chordGeneration.fetch_add(1, std::memory_order_release);
}

KeyAnalysisResult KeyDetectorEngine::analyzeOfflineBuffer(const float* samples, int numSamples, double sr, const KeyDetectionConfig& cfg)
{
    std::fill(smoothedChroma.begin(), smoothedChroma.end(), 0.0f);
    std::fill(smoothedBassChroma.begin(), smoothedBassChroma.end(), 0.0f);
    std::fill(globalChroma.begin(), globalChroma.end(), 0.0f);
    std::fill(globalBassChroma.begin(), globalBassChroma.end(), 0.0f);
    smoothedTonality = 0.0f;
    committedRoot = -1;
    lockedGlobalRoot = -1;
    clearChordHistory();

    const int winSize = 2048 << juce::jlimit(0, 2, cfg.windowSizeIdx);
    const int hopSize = std::max(1024, winSize / 4);

    if (samples == nullptr || numSamples < winSize)
        return {};

    std::array<float, 12> accumChroma {};
    std::array<float, 12> accumBass {};
    float accumTone = 0.0f;

    KeyDetectionConfig offlineCfg = cfg;
    offlineCfg.detectionMode = 0; // force frame-by-frame evaluation
    offlineCfg.smoothingIdx  = 0;

    for (auto& tr : activeTracks) tr = {};
    fluxEma = 0.0f;
    hasPrevMag = false;
    std::fill(prevMagSpectrum.begin(), prevMagSpectrum.end(), 0.0f);
    clearCapturedNotes();
    isOfflinePass = true;
    offlineTimelineSec = 0.0;

    for (int pos = 0; pos + winSize <= numSamples; pos += hopSize)
    {
        offlineTimelineSec = static_cast<double>(pos) / sr;
        processFrame(samples + pos, winSize, sr, offlineCfg, false);
        const float tone = telemetry.tonalityScore.load(std::memory_order_relaxed);
        if (tone >= 0.16f)
        {
            for (size_t i = 0; i < 12; ++i)
            {
                accumChroma[i] += telemetry.chromaEnergy[i].load(std::memory_order_relaxed) * tone;
                accumBass[i]   += smoothedBassChroma[i] * tone;
            }
        }
        accumTone += tone;
    }
    flushActiveTranscribedNotes(static_cast<double>(numSamples) / sr);
    isOfflinePass = false;

    const int totalHops = std::max(1, (numSamples - winSize) / hopSize + 1);
    const float avgTone = accumTone / static_cast<float>(totalHops);
    auto res = estimateKeyFromChroma(accumChroma, accumBass, avgTone, cfg);
    if (res.valid && cfg.scalePreference != 3 && cfg.scalePreference != 4)
    {
        float bSc = 0.0f, mSc = 0.0f, lSc = 0.0f;
        const auto gRoot = evaluateGlobalRootKey(accumChroma, accumBass, bSc, mSc, lSc, -1, 0);
        if (gRoot.first >= 0)
        {
            res.parentRootNote  = gRoot.first;
            res.parentScaleType = gRoot.second;
        }
    }
    return res;
}

} // namespace detector

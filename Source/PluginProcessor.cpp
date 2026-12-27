#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Licensing/LicenseClient.h"
#include "Security/PluginSecurity.h"
#include <algorithm>
#include <cmath>

namespace detector
{

DetectorAudioProcessor::DetectorAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", DetectorParameters::createParameterLayout()),
      keyEngine(telemetry)
{
    cacheParameterPointers();
    syncEngineConfig();
    detector::licensing::LicenseClient::getInstance().initialize();
    detector::security::SecurityEngine::getInstance().startSecurityMonitor();

    if (wrapperType == wrapperType_Standalone)
    {
        loopbackCapture.startCapture([this](const float* mono, int numSamples, float rmsDbL, float rmsDbR, double sr)
        {
            if (!isUnlockedAndVerified())
                return;
            if (params.powerEnabled != nullptr && params.powerEnabled->load(std::memory_order_relaxed) < 0.5f)
                return;

            if (std::abs(lastLoopbackSr.load(std::memory_order_relaxed) - sr) > 1.0)
            {
                lastLoopbackSr.store(sr, std::memory_order_relaxed);
                keyEngine.prepare(sr, 2048);
            }

            syncEngineConfig();
            telemetry.inputRmsDbL.store(rmsDbL, std::memory_order_relaxed);
            telemetry.inputRmsDbR.store(rmsDbR, std::memory_order_relaxed);
            telemetry.inputPeakDb.store(std::max(rmsDbL, rmsDbR), std::memory_order_relaxed);
            telemetry.isAudioActive.store(true, std::memory_order_relaxed);
            keyEngine.pushAudioSamples(mono, numSamples);
        });
    }
}

DetectorAudioProcessor::~DetectorAudioProcessor()
{
    loopbackCapture.stopCapture();
    detector::security::SecurityEngine::getInstance().stopSecurityMonitor();
}

void DetectorAudioProcessor::cacheParameterPointers()
{
    params.inputGain        = apvts.getRawParameterValue(ParameterIDs::inputGain);
    params.detectionMode    = apvts.getRawParameterValue(ParameterIDs::detectionMode);
    params.scalePreference  = apvts.getRawParameterValue(ParameterIDs::scalePreference);
    params.majorMinorFilter = apvts.getRawParameterValue(ParameterIDs::majorMinorFilter);
    params.sensitivity      = apvts.getRawParameterValue(ParameterIDs::sensitivity);
    params.windowSize       = apvts.getRawParameterValue(ParameterIDs::windowSize);
    params.smoothing        = apvts.getRawParameterValue(ParameterIDs::smoothing);
    params.fftResolution    = apvts.getRawParameterValue(ParameterIDs::fftResolution);
    params.analysisDuration = apvts.getRawParameterValue(ParameterIDs::analysisDuration);
    params.stereoMode       = apvts.getRawParameterValue(ParameterIDs::stereoMode);
    params.powerEnabled     = apvts.getRawParameterValue(ParameterIDs::powerEnabled);
    params.bindToKeyboard   = apvts.getRawParameterValue(ParameterIDs::bindToKeyboard);
    params.scaleWhiteKeys   = apvts.getRawParameterValue(ParameterIDs::scaleWhiteKeys);
    params.voiceLeading     = apvts.getRawParameterValue(ParameterIDs::voiceLeading);
    params.auditionSound    = apvts.getRawParameterValue(ParameterIDs::auditionSound);
    params.voiceProfile     = apvts.getRawParameterValue(ParameterIDs::voiceProfile);
    params.bindMode         = apvts.getRawParameterValue(ParameterIDs::bindMode);
}

void DetectorAudioProcessor::syncEngineConfig()
{
    KeyDetectionConfig cfg;
    cfg.detectionMode    = static_cast<int>(std::round(params.detectionMode->load(std::memory_order_relaxed)));
    cfg.scalePreference  = static_cast<int>(std::round(params.scalePreference->load(std::memory_order_relaxed)));
    cfg.majorMinorFilter = static_cast<int>(std::round(params.majorMinorFilter->load(std::memory_order_relaxed)));
    cfg.sensitivity      = params.sensitivity->load(std::memory_order_relaxed);
    cfg.windowSizeIdx    = static_cast<int>(std::round(params.windowSize->load(std::memory_order_relaxed)));
    cfg.smoothingIdx     = static_cast<int>(std::round(params.smoothing->load(std::memory_order_relaxed)));
    cfg.fftResolutionIdx = static_cast<int>(std::round(params.fftResolution->load(std::memory_order_relaxed)));
    cfg.analysisDurIdx   = static_cast<int>(std::round(params.analysisDuration->load(std::memory_order_relaxed)));
    cfg.stereoModeIdx    = static_cast<int>(std::round(params.stereoMode->load(std::memory_order_relaxed)));
    keyEngine.updateConfig(cfg);
}

const juce::String DetectorAudioProcessor::getName() const { return "DETECTOR"; }
bool DetectorAudioProcessor::acceptsMidi() const { return true; }
bool DetectorAudioProcessor::producesMidi() const { return true; }
bool DetectorAudioProcessor::isMidiEffect() const { return false; }
double DetectorAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int DetectorAudioProcessor::getNumPrograms() { return 1; }
int DetectorAudioProcessor::getCurrentProgram() { return 0; }
void DetectorAudioProcessor::setCurrentProgram(int) {}
const juce::String DetectorAudioProcessor::getProgramName(int) { return "Default"; }
void DetectorAudioProcessor::changeProgramName(int, const juce::String&) {}

void DetectorAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 8000.0) ? sampleRate : 44100.0;
    smoothedInputGain.reset(currentSampleRate, 0.02);
    monoScratch.assign(static_cast<size_t>(std::max(16384, samplesPerBlock)), 0.0f);
    peakHoldLinear = 0.0f;
    peakHoldSamplesRemaining = 0;

    keyEngine.prepare(currentSampleRate, samplesPerBlock);
    syncEngineConfig();
}

void DetectorAudioProcessor::releaseResources()
{
    keyEngine.reset();
}

bool DetectorAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    if (mainOut != mainIn && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void DetectorAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    if (params.powerEnabled != nullptr && params.powerEnabled->load(std::memory_order_relaxed) < 0.5f)
    {
        telemetry.isAudioActive.store(false, std::memory_order_relaxed);
        telemetry.isAnalyzing.store(false, std::memory_order_relaxed);
        return;
    }

    // Multi-layer anti-bypass license & binary integrity gate
    if (!isUnlockedAndVerified())
    {
        telemetry.isAudioActive.store(false, std::memory_order_relaxed);
        telemetry.isAnalyzing.store(false, std::memory_order_relaxed);
        telemetry.detectedRootNote.store(-1, std::memory_order_relaxed);
        telemetry.chordCount.store(0, std::memory_order_relaxed);
        telemetry.inputRmsDbL.store(-60.0f, std::memory_order_relaxed);
        telemetry.inputRmsDbR.store(-60.0f, std::memory_order_relaxed);
        for (auto& v : synthVoices)
            v.active = false;
        return;
    }

    // 1. Process incoming MIDI (Live MIDI Key/Chord Detection + Scale White Keys + Bind + Voice Leading)
    const bool bindActive      = (params.bindToKeyboard != nullptr && params.bindToKeyboard->load(std::memory_order_relaxed) > 0.5f);
    const bool whiteKeysActive = (params.scaleWhiteKeys != nullptr && params.scaleWhiteKeys->load(std::memory_order_relaxed) > 0.5f);
    const bool voiceLeadActive = (params.voiceLeading   != nullptr && params.voiceLeading->load(std::memory_order_relaxed) > 0.5f);
    const int  voiceProf       = (params.voiceProfile   != nullptr) ? static_cast<int>(std::round(params.voiceProfile->load(std::memory_order_relaxed))) : 0;
    const int  bindModeVal     = (params.bindMode       != nullptr) ? static_cast<int>(std::round(params.bindMode->load(std::memory_order_relaxed))) : 0;
    const bool remapMidi       = (bindActive || whiteKeysActive);

    juce::MidiBuffer generatedMidi;
    bool midiUpdated = false;

    static constexpr int kWhiteKeyIndex[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        const int pos = metadata.samplePosition;

        if (msg.isNoteOn())
        {
            const int note = msg.getNoteNumber();
            const int pc = note % 12;
            midiChroma[static_cast<size_t>(pc)] = std::min(1.0f, midiChroma[static_cast<size_t>(pc)] + 0.5f);
            if (note < 60)
                midiBassChroma[static_cast<size_t>(pc)] = std::min(1.0f, midiBassChroma[static_cast<size_t>(pc)] + 0.7f);
            midiUpdated = true;

            if (remapMidi)
            {
                const int scaleRoot = std::max(0, telemetry.detectedRootNote.load(std::memory_order_relaxed));
                const int scaleType = telemetry.detectedScaleType.load(std::memory_order_relaxed);
                const auto mask = buildScaleNoteMask(scaleRoot, scaleType);

                std::array<int, 12> scalePcs {};
                int scCount = 0;
                for (int off = 0; off < 12; ++off)
                {
                    const int sPc = (scaleRoot + off) % 12;
                    if (mask[static_cast<size_t>(sPc)])
                        scalePcs[static_cast<size_t>(scCount++)] = sPc;
                }

                if (scCount >= 3)
                {
                    int deg = 0;
                    int octShift = 0;
                    if (whiteKeysActive)
                    {
                        const int wIdx = kWhiteKeyIndex[pc];
                        if (wIdx < 0)
                            continue; // Mute black keys in Scale White Keys mode
                        deg = wIdx % scCount;
                        octShift = wIdx / scCount;
                    }
                    else
                    {
                        deg = note % scCount;
                    }

                    const int baseOct = ((note / 12) + octShift) * 12;
                    const int n1 = juce::jlimit(0, 127, baseOct + scalePcs[static_cast<size_t>(deg)]);
                    std::array<int, 5> outNotes {};
                    int outCount = 0;

                    if (bindActive)
                    {
                        const int cCount = std::min(DetectorTelemetry::kMaxChordSlots,
                                                    telemetry.chordCount.load(std::memory_order_relaxed));
                        if (bindModeVal == 1 && cCount > 0)
                        {
                            // Bind to Detected Progression (chronological slot)
                            const int progIdx = (cCount - 1) - (deg % cCount);
                            const int cr = telemetry.chordHistory[static_cast<size_t>(progIdx)].rootNote.load(std::memory_order_relaxed);
                            const int cq = telemetry.chordHistory[static_cast<size_t>(progIdx)].quality.load(std::memory_order_relaxed);
                            std::array<int, 5> iv {};
                            const int ivCnt = getChordIntervals(cq, iv);
                            const int cBase = 60 + std::max(0, cr);
                            outCount = std::min(4, ivCnt);
                            for (int k = 0; k < outCount; ++k)
                                outNotes[static_cast<size_t>(k)] = juce::jlimit(0, 127, cBase + iv[static_cast<size_t>(k)]);
                        }
                        else
                        {
                            const int n2 = juce::jlimit(0, 127, n1 + ((scalePcs[static_cast<size_t>((deg + 2) % scCount)] - scalePcs[static_cast<size_t>(deg)] + 12) % 12));
                            const int n3 = juce::jlimit(0, 127, n1 + ((scalePcs[static_cast<size_t>((deg + 4) % scCount)] - scalePcs[static_cast<size_t>(deg)] + 12) % 12));
                            outNotes = { n1, n2, n3, 0, 0 };
                            outCount = 3;
                        }

                        if (voiceLeadActive && outCount >= 3)
                        {
                            if (voiceProf == 1) // Open voicing: lift 2nd voice +12
                            {
                                outNotes[1] = juce::jlimit(0, 127, outNotes[1] + 12);
                            }
                            else if (voiceProf == 2) // Drop 2: drop 2nd highest note -12
                            {
                                const int dropIdx = outCount - 2;
                                outNotes[static_cast<size_t>(dropIdx)] = juce::jlimit(36, 127, outNotes[static_cast<size_t>(dropIdx)] - 12);
                            }
                            else // 0 = Smooth minimal movement
                            {
                                float sum = 0.0f;
                                for (int k = 0; k < outCount; ++k)
                                {
                                    int bestN = outNotes[static_cast<size_t>(k)];
                                    float bestDist = std::abs(static_cast<float>(bestN) - voiceLeadCentroid);
                                    for (int shift : { -12, 12 })
                                    {
                                        const int cand = outNotes[static_cast<size_t>(k)] + shift;
                                        if (cand >= 48 && cand <= 84)
                                        {
                                            const float d = std::abs(static_cast<float>(cand) - voiceLeadCentroid);
                                            if (d < bestDist)
                                            {
                                                bestDist = d;
                                                bestN = cand;
                                            }
                                        }
                                    }
                                    outNotes[static_cast<size_t>(k)] = bestN;
                                    sum += static_cast<float>(bestN);
                                }
                                voiceLeadCentroid = 0.5f * voiceLeadCentroid + 0.5f * (sum / static_cast<float>(outCount));
                            }
                        }
                    }
                    else
                    {
                        outNotes[0] = n1;
                        outCount = 1;
                    }

                    const uint8_t vel = msg.getVelocity();
                    mappedNotesCount[static_cast<size_t>(note)] = static_cast<uint8_t>(outCount);
                    for (int k = 0; k < outCount; ++k)
                    {
                        const int mn = outNotes[static_cast<size_t>(k)];
                        mappedNotesOut[static_cast<size_t>(note)][static_cast<size_t>(k)] = mn;
                        generatedMidi.addEvent(juce::MidiMessage::noteOn(msg.getChannel(), mn, vel), pos);
                        auditionNoteOn(mn);
                    }
                }
            }
        }
        else if (msg.isNoteOff())
        {
            const int note = msg.getNoteNumber();
            const uint8_t cnt = mappedNotesCount[static_cast<size_t>(note)];
            if (cnt > 0)
            {
                for (uint8_t k = 0; k < cnt; ++k)
                {
                    const int mn = mappedNotesOut[static_cast<size_t>(note)][k];
                    generatedMidi.addEvent(juce::MidiMessage::noteOff(msg.getChannel(), mn), pos);
                    auditionNoteOff(mn);
                }
                mappedNotesCount[static_cast<size_t>(note)] = 0;
            }
            else if (!remapMidi)
            {
                generatedMidi.addEvent(msg, pos);
            }
        }
        else if (remapMidi)
        {
            generatedMidi.addEvent(msg, pos);
        }
    }

    if (remapMidi)
        midiMessages.swapWith(generatedMidi);

    if (midiUpdated)
    {
        for (size_t i = 0; i < 12; ++i)
            telemetry.chromaEnergy[i].store(midiChroma[i], std::memory_order_relaxed);
        keyEngine.analyzeChromaDirect(midiChroma, midiBassChroma, getCurrentConfig());
        for (size_t i = 0; i < 12; ++i)
        {
            midiChroma[i] *= 0.92f;
            midiBassChroma[i] *= 0.92f;
        }
    }

    // 2. Drain UI audition synth messages (zero-alloc)
    while (auditionFifo.getNumReady() > 0)
    {
        const auto scope = auditionFifo.read(1);
        if (scope.blockSize1 > 0)
        {
            const auto& m = auditionQueue[static_cast<size_t>(scope.startIndex1)];
            if (m.on)
            {
                // Find free or oldest voice
                size_t targetIdx = 0;
                for (size_t v = 0; v < synthVoices.size(); ++v)
                {
                    if (!synthVoices[v].active || synthVoices[v].midiNote == m.midiNote)
                    {
                        targetIdx = v;
                        break;
                    }
                }
                const double freq = 440.0 * std::pow(2.0, (static_cast<double>(m.midiNote) - 69.0) / 12.0);
                synthVoices[targetIdx].active = true;
                synthVoices[targetIdx].midiNote = m.midiNote;
                synthVoices[targetIdx].phase = 0.0;
                synthVoices[targetIdx].phaseInc = (2.0 * juce::MathConstants<double>::pi * freq) / currentSampleRate;
                synthVoices[targetIdx].env = 1.0f;
                synthVoices[targetIdx].releasing = false;
            }
            else
            {
                for (auto& v : synthVoices)
                    if (v.active && v.midiNote == m.midiNote)
                        v.releasing = true;
            }
        }
    }

    // Mix lightweight audition synth ONLY if at least 1 voice is active (0% CPU when idle!)
    bool anyVoice = false;
    for (const auto& v : synthVoices)
        if (v.active) { anyVoice = true; break; }

    if (anyVoice)
    {
        const int soundIdx = (params.auditionSound != nullptr)
                                 ? static_cast<int>(std::round(params.auditionSound->load(std::memory_order_relaxed)))
                                 : 0;
        float* outL = buffer.getWritePointer(0);
        float* outR = (numChannels >= 2) ? buffer.getWritePointer(1) : nullptr;

        for (int i = 0; i < numSamples; ++i)
        {
            float sum = 0.0f;
            for (auto& v : synthVoices)
            {
                if (!v.active) continue;
                float s = 0.0f;
                float relRate = 0.9965f;
                float susRate = 0.99985f;
                switch (soundIdx)
                {
                    case 1: // Piano
                        s = 0.65f * static_cast<float>(std::sin(v.phase))
                          + 0.24f * static_cast<float>(std::sin(v.phase * 2.0))
                          + 0.11f * static_cast<float>(std::sin(v.phase * 3.0));
                        susRate = 0.99945f;
                        relRate = 0.9958f;
                        break;
                    case 2: // Pad
                        s = 0.60f * static_cast<float>(std::sin(v.phase))
                          + 0.25f * static_cast<float>(std::sin(v.phase * 1.003))
                          + 0.15f * static_cast<float>(std::sin(v.phase * 2.0));
                        susRate = 0.99994f;
                        relRate = 0.9988f;
                        break;
                    case 3: // Pluck
                        s = 0.55f * static_cast<float>(std::sin(v.phase))
                          + 0.30f * static_cast<float>(std::sin(v.phase * 2.0))
                          + 0.15f * static_cast<float>(std::sin(v.phase * 4.0));
                        susRate = 0.9986f;
                        relRate = 0.9940f;
                        break;
                    default: // 0: Rhodes
                        s = 0.78f * static_cast<float>(std::sin(v.phase))
                          + 0.22f * static_cast<float>(std::sin(v.phase * 2.0));
                        break;
                }
                sum += s * v.env * 0.16f;
                v.phase += v.phaseInc;
                if (v.phase > juce::MathConstants<double>::twoPi)
                    v.phase -= juce::MathConstants<double>::twoPi;

                v.env *= v.releasing ? relRate : susRate;
                if (v.env < 0.001f)
                    v.active = false;
            }
            outL[i] += sum;
            if (outR != nullptr)
                outR[i] += sum;
        }
    }

    syncEngineConfig();

    const float gainDb = params.inputGain->load(std::memory_order_relaxed);
    smoothedInputGain.setTargetValue(juce::Decibels::decibelsToGain(gainDb));

    const int stereoMode = static_cast<int>(std::round(params.stereoMode->load(std::memory_order_relaxed)));
    const bool hasRight  = (numChannels >= 2);
    const float* chL = buffer.getReadPointer(0);
    const float* chR = hasRight ? buffer.getReadPointer(1) : chL;

    if (static_cast<int>(monoScratch.size()) < numSamples)
        return; // pre-allocated in prepareToPlay; safety guard

    double sumSqL = 0.0, sumSqR = 0.0;
    float blockPeak = 0.0f;
    double diffSq = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothedInputGain.getNextValue();
        const float sL = chL[i] * g;
        const float sR = chR[i] * g;

        sumSqL += static_cast<double>(sL) * static_cast<double>(sL);
        sumSqR += static_cast<double>(sR) * static_cast<double>(sR);
        blockPeak = std::max(blockPeak, std::max(std::abs(sL), std::abs(sR)));

        if (hasRight)
            diffSq += static_cast<double>(sL - sR) * static_cast<double>(sL - sR);

        float mono = 0.0f;
        switch (stereoMode)
        {
            case 0: mono = 0.5f * (sL + sR); break;          // Mid (L+R)
            case 1: mono = sL + (hasRight ? sR : 0.0f); break; // Stereo Sum
            case 2: mono = sL; break;                        // Left
            case 3: mono = sR; break;                        // Right
            default: mono = 0.5f * (sL + sR); break;
        }
        monoScratch[static_cast<size_t>(i)] = mono;
    }

    const float rmsL = static_cast<float>(std::sqrt(sumSqL / static_cast<double>(numSamples)));
    const float rmsR = static_cast<float>(std::sqrt(sumSqR / static_cast<double>(numSamples)));

    if (blockPeak >= peakHoldLinear)
    {
        peakHoldLinear = blockPeak;
        peakHoldSamplesRemaining = static_cast<int>(currentSampleRate * 1.5);
    }
    else if (peakHoldSamplesRemaining > 0)
    {
        peakHoldSamplesRemaining -= numSamples;
    }
    else
    {
        peakHoldLinear *= 0.94f;
    }

    const float rmsDbL = juce::Decibels::gainToDecibels(rmsL, -60.0f);
    const float rmsDbR = juce::Decibels::gainToDecibels(rmsR, -60.0f);
    const float pkDb   = juce::Decibels::gainToDecibels(blockPeak, -60.0f);
    const float pkHold = juce::Decibels::gainToDecibels(peakHoldLinear, -60.0f);

    const bool hasDawInput = (std::max(rmsDbL, rmsDbR) > -56.0f);
    if (wrapperType != wrapperType_Standalone || hasDawInput)
    {
        telemetry.inputRmsDbL.store(rmsDbL, std::memory_order_relaxed);
        telemetry.inputRmsDbR.store(rmsDbR, std::memory_order_relaxed);
        telemetry.inputPeakDb.store(pkDb, std::memory_order_relaxed);
        telemetry.inputPeakHoldDb.store(pkHold, std::memory_order_relaxed);
        telemetry.isStereo.store(hasRight && (diffSq > 1e-9), std::memory_order_relaxed);
        telemetry.isAudioActive.store(hasDawInput, std::memory_order_relaxed);
        keyEngine.pushAudioSamples(monoScratch.data(), numSamples);
    }
}

bool DetectorAudioProcessor::isUnlockedAndVerified() const noexcept
{
#if defined(DETECTOR_LOCAL_DEV_UNLOCK) && (DETECTOR_LOCAL_DEV_UNLOCK == 1)
    return true;
#else
    const auto& lic = detector::licensing::LicenseClient::getInstance();
    const uint64_t proof = lic.getEntitlementProof();
    const auto& sec = detector::security::SecurityEngine::getInstance();
    return lic.isLicenseValid()
        && detector::licensing::LicenseClient::verifyEntitlementProofStatic(proof)
        && detector::licensing::LicenseClient::computeEntitlementMultiplier(proof) > 0.5f
        && !sec.isEnvironmentCompromised()
        && sec.getDspIntegrityFactor() > 0.9f;
#endif
}

void DetectorAudioProcessor::triggerManualAnalysis() noexcept
{
    if (!isUnlockedAndVerified())
        return;
    keyEngine.triggerManualAnalysis();
}

void DetectorAudioProcessor::auditionNoteOn(int midiNote) noexcept
{
    if (!isUnlockedAndVerified())
        return;
    const auto scope = auditionFifo.write(1);
    if (scope.blockSize1 > 0)
        auditionQueue[static_cast<size_t>(scope.startIndex1)] = { midiNote, true };
}

void DetectorAudioProcessor::auditionNoteOff(int midiNote) noexcept
{
    const auto scope = auditionFifo.write(1);
    if (scope.blockSize1 > 0)
        auditionQueue[static_cast<size_t>(scope.startIndex1)] = { midiNote, false };
}

void DetectorAudioProcessor::auditionChord(int rootPc, int quality, int bassPc) noexcept
{
    if (!isUnlockedAndVerified())
        return;
    std::array<int, 5> iv {};
    const int count = getChordIntervals(quality, iv);
    const int base = 60 + (rootPc % 12);
    if (bassPc >= 0 && bassPc < 12 && bassPc != rootPc)
        auditionNoteOn(48 + (bassPc % 12));
    for (int k = 0; k < count; ++k)
    {
        int note = base + iv[static_cast<size_t>(k)];
        if (iv[static_cast<size_t>(k)] == 2 && count >= 5) // 9th an octave higher for maj9/m9
            note += 12;
        auditionNoteOn(note);
    }
}

void DetectorAudioProcessor::triggerOnScreenNoteDetection(int midiNote) noexcept
{
    if (!isUnlockedAndVerified())
        return;
    if (midiNote < 0 || midiNote > 127)
        return;

    const int pc = midiNote % 12;
    for (size_t i = 0; i < 12; ++i)
    {
        uiMidiChroma[i] *= 0.86f;
        uiMidiBassChroma[i] *= 0.86f;
    }
    uiMidiChroma[static_cast<size_t>(pc)] = std::min(1.0f, uiMidiChroma[static_cast<size_t>(pc)] + 0.75f);
    if (midiNote < 64)
        uiMidiBassChroma[static_cast<size_t>(pc)] = std::min(1.0f, uiMidiBassChroma[static_cast<size_t>(pc)] + 0.85f);

    for (size_t i = 0; i < 12; ++i)
        telemetry.chromaEnergy[i].store(uiMidiChroma[i], std::memory_order_relaxed);

    keyEngine.analyzeChromaDirect(uiMidiChroma, uiMidiBassChroma, getCurrentConfig());
}

void DetectorAudioProcessor::applySelectedScale(int rootNote, int scaleType) noexcept
{
    if (!isUnlockedAndVerified())
        return;
    if (rootNote < 0 || rootNote >= 12)
        return;

    telemetry.detectedRootNote.store(rootNote, std::memory_order_relaxed);
    telemetry.detectedScaleType.store(scaleType, std::memory_order_relaxed);
    const auto parent = computeParentRootScale(rootNote, scaleType);
    telemetry.parentRootNote.store(parent.first, std::memory_order_relaxed);
    telemetry.parentScaleType.store(parent.second, std::memory_order_relaxed);
    const auto maskArr = buildScaleNoteMask(rootNote, scaleType);
    uint16_t maskBits = 0;
    for (int i = 0; i < 12; ++i)
        if (maskArr[static_cast<size_t>(i)])
            maskBits |= static_cast<uint16_t>(1u << i);
    telemetry.scaleNoteMask.store(maskBits, std::memory_order_relaxed);
    telemetry.resultGeneration.fetch_add(1, std::memory_order_release);
}

KeyDetectionConfig DetectorAudioProcessor::getCurrentConfig() const noexcept
{
    KeyDetectionConfig cfg;
    cfg.detectionMode    = static_cast<int>(std::round(params.detectionMode->load(std::memory_order_relaxed)));
    cfg.scalePreference  = static_cast<int>(std::round(params.scalePreference->load(std::memory_order_relaxed)));
    cfg.majorMinorFilter = static_cast<int>(std::round(params.majorMinorFilter->load(std::memory_order_relaxed)));
    cfg.sensitivity      = params.sensitivity->load(std::memory_order_relaxed);
    cfg.windowSizeIdx    = static_cast<int>(std::round(params.windowSize->load(std::memory_order_relaxed)));
    cfg.smoothingIdx     = static_cast<int>(std::round(params.smoothing->load(std::memory_order_relaxed)));
    cfg.fftResolutionIdx = static_cast<int>(std::round(params.fftResolution->load(std::memory_order_relaxed)));
    cfg.analysisDurIdx   = static_cast<int>(std::round(params.analysisDuration->load(std::memory_order_relaxed)));
    cfg.stereoModeIdx    = static_cast<int>(std::round(params.stereoMode->load(std::memory_order_relaxed)));
    return cfg;
}

bool DetectorAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* DetectorAudioProcessor::createEditor()
{
    return new DetectorAudioProcessorEditor(*this);
}

void DetectorAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DetectorAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

} // namespace detector

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new detector::DetectorAudioProcessor();
}

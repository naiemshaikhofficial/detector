#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters/DetectorParameters.h"
#include "DSP/DetectorTelemetry.h"
#include "DSP/KeyDetectorEngine.h"
#include "DSP/WasapiLoopbackCapture.h"
#include <atomic>
#include <vector>

namespace detector
{

class DetectorAudioProcessor : public juce::AudioProcessor
{
public:
    DetectorAudioProcessor();
    ~DetectorAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    DetectorTelemetry& getTelemetry() noexcept { return telemetry; }
    KeyDetectorEngine& getKeyEngine() noexcept { return keyEngine; }

    void triggerManualAnalysis() noexcept;
    bool isUnlockedAndVerified() const noexcept;
    void auditionNoteOn(int midiNote) noexcept;
    void auditionNoteOff(int midiNote) noexcept;
    void auditionChord(int rootPc, int quality, int bassPc = -1) noexcept;
    void triggerOnScreenNoteDetection(int midiNote) noexcept;
    void applySelectedScale(int rootNote, int scaleType) noexcept;
    KeyDetectionConfig getCurrentConfig() const noexcept;

private:
    void cacheParameterPointers();
    void syncEngineConfig();

    juce::AudioProcessorValueTreeState apvts;
    DetectorTelemetry telemetry;
    KeyDetectorEngine keyEngine;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedInputGain { 1.0f };
    std::vector<float> monoScratch;
    float peakHoldLinear { 0.0f };
    int peakHoldSamplesRemaining { 0 };
    double currentSampleRate { 44100.0 };

    struct CachedParams
    {
        std::atomic<float>* inputGain        { nullptr };
        std::atomic<float>* detectionMode    { nullptr };
        std::atomic<float>* scalePreference  { nullptr };
        std::atomic<float>* majorMinorFilter { nullptr };
        std::atomic<float>* sensitivity      { nullptr };
        std::atomic<float>* windowSize       { nullptr };
        std::atomic<float>* smoothing        { nullptr };
        std::atomic<float>* fftResolution    { nullptr };
        std::atomic<float>* analysisDuration { nullptr };
        std::atomic<float>* stereoMode       { nullptr };
        std::atomic<float>* powerEnabled     { nullptr };
        std::atomic<float>* bindToKeyboard   { nullptr };
        std::atomic<float>* scaleWhiteKeys   { nullptr };
        std::atomic<float>* voiceLeading     { nullptr };
        std::atomic<float>* auditionSound    { nullptr };
        std::atomic<float>* voiceProfile     { nullptr };
        std::atomic<float>* bindMode         { nullptr };
    } params;

    // Lightweight 8-voice audition synth (0% CPU when idle)
    struct SynthVoice
    {
        bool active { false };
        int midiNote { -1 };
        double phase { 0.0 };
        double phaseInc { 0.0 };
        float env { 0.0f };
        bool releasing { false };
    };
    std::array<SynthVoice, 8> synthVoices {};

    // Lock-free UI-to-Audio audition FIFO
    struct AuditionMsg { int midiNote; bool on; };
    static constexpr int kAuditionCap = 64;
    juce::AbstractFifo auditionFifo { kAuditionCap };
    std::array<AuditionMsg, kAuditionCap> auditionQueue {};

    // Live MIDI chroma accumulator & zero-alloc note mapping state
    std::array<float, 12> midiChroma {};
    std::array<float, 12> midiBassChroma {};
    std::array<float, 12> uiMidiChroma {};
    std::array<float, 12> uiMidiBassChroma {};
    int activeMidiNotesCount { 0 };
    std::array<int, 128> heldMidiNoteVel {};
    std::array<std::array<int, 5>, 128> mappedNotesOut {};
    std::array<uint8_t, 128> mappedNotesCount {};
    float voiceLeadCentroid { 64.0f };

    WasapiLoopbackCapture loopbackCapture;
    std::atomic<double> lastLoopbackSr { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DetectorAudioProcessor)
};

} // namespace detector

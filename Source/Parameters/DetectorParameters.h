#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace detector
{

namespace ParameterIDs
{
    inline constexpr const char* inputGain         = "inputGain";
    inline constexpr const char* detectionMode     = "detectionMode";     // 0 = Auto, 1 = Manual
    inline constexpr const char* scalePreference   = "scalePreference";   // 0 = Any Scale, 1 = Major/Minor, 2 = Extended Modes
    inline constexpr const char* majorMinorFilter  = "majorMinorFilter";  // 0 = Both, 1 = Major Only, 2 = Minor Only
    inline constexpr const char* sensitivity       = "sensitivity";       // 0..100 %
    inline constexpr const char* windowSize        = "windowSize";        // 0 = Small (2048), 1 = Medium (4096), 2 = Large (8192)
    inline constexpr const char* smoothing         = "smoothing";         // 0 = Off, 1 = Low, 2 = Medium, 3 = High
    inline constexpr const char* fftResolution     = "fftResolution";     // 0 = Standard, 1 = High, 2 = Ultra
    inline constexpr const char* analysisDuration  = "analysisDuration";  // 0 = 1.5s, 1 = 3.0s, 2 = 5.0s
    inline constexpr const char* stereoMode        = "stereoMode";        // 0 = Mid (L+R), 1 = Stereo Sum, 2 = Left, 3 = Right
    inline constexpr const char* advancedExpanded  = "advancedExpanded";  // bool
    inline constexpr const char* powerEnabled      = "powerEnabled";      // bool (true = active, false = bypassed)
    inline constexpr const char* bindToKeyboard    = "bindToKeyboard";    // bool (1-finger scale chords)
    inline constexpr const char* scaleWhiteKeys    = "scaleWhiteKeys";    // bool (map white keys to active scale)
    inline constexpr const char* voiceLeading      = "voiceLeading";      // bool (smooth chord voice leading)
    inline constexpr const char* auditionSound     = "auditionSound";     // 0=Rhodes, 1=Piano, 2=Pad, 3=Pluck
    inline constexpr const char* chordDuration     = "chordDuration";     // 0=1 Beat, 1=2 Beats, 2=1 Bar
    inline constexpr const char* voiceProfile      = "voiceProfile";      // 0=Smooth, 1=Open, 2=Drop 2
    inline constexpr const char* bindMode          = "bindMode";          // 0=Scale Degrees, 1=Detected Prog
}

struct DetectorParameters
{
    static const juce::StringArray& getNoteNames()
    {
        static const juce::StringArray names {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
        };
        return names;
    }

    static const juce::StringArray& getScalePreferenceNames()
    {
        static const juce::StringArray names {
            "Major & Minor",
            "All World Scales",
            "Modes & Pentatonic",
            "Indian Ragas",
            "Arabic Maqams"
        };
        return names;
    }

    static const juce::StringArray& getWindowSizeNames()
    {
        static const juce::StringArray names { "Small", "Medium", "Large" };
        return names;
    }

    static const juce::StringArray& getSmoothingNames()
    {
        static const juce::StringArray names { "Off", "Low", "Medium", "High" };
        return names;
    }

    static const juce::StringArray& getFftResolutionNames()
    {
        static const juce::StringArray names { "Standard", "High", "Ultra" };
        return names;
    }

    static const juce::StringArray& getAnalysisDurationNames()
    {
        static const juce::StringArray names { "1.5 s", "3.0 s", "5.0 s" };
        return names;
    }

    static const juce::StringArray& getStereoModeNames()
    {
        static const juce::StringArray names { "Mid (L+R)", "Stereo Sum", "Left", "Right" };
        return names;
    }

    static const juce::StringArray& getAuditionSoundNames()
    {
        static const juce::StringArray names { "Rhodes", "Piano", "Pad", "Pluck" };
        return names;
    }

    static const juce::StringArray& getChordDurationNames()
    {
        static const juce::StringArray names { "1 Beat", "2 Beats", "1 Bar" };
        return names;
    }

    static const juce::StringArray& getVoiceProfileNames()
    {
        static const juce::StringArray names { "Smooth", "Open", "Drop 2" };
        return names;
    }

    static const juce::StringArray& getBindModeNames()
    {
        static const juce::StringArray names { "Scale Degrees", "Detected Prog" };
        return names;
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ParameterIDs::inputGain, 1 },
            "Input Gain",
            juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f),
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::detectionMode, 1 },
            "Detection Mode",
            juce::StringArray { "Auto", "Manual" },
            0));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::scalePreference, 1 },
            "Scale Preference",
            getScalePreferenceNames(),
            0));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::majorMinorFilter, 1 },
            "Major / Minor",
            juce::StringArray { "Both", "Major", "Minor" },
            0));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { ParameterIDs::sensitivity, 1 },
            "Detection Sensitivity",
            juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
            65.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::windowSize, 1 },
            "Window Size",
            getWindowSizeNames(),
            1)); // Default: Medium (4096, low-CPU)

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::smoothing, 1 },
            "Smoothing",
            getSmoothingNames(),
            2)); // Default: Medium

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::fftResolution, 1 },
            "FFT Resolution",
            getFftResolutionNames(),
            0)); // Default: Standard (fast)

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::analysisDuration, 1 },
            "Analysis Duration",
            getAnalysisDurationNames(),
            1)); // Default: 3.0 s

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::stereoMode, 1 },
            "Stereo Analysis",
            getStereoModeNames(),
            0)); // Default: Mid (L+R)

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { ParameterIDs::advancedExpanded, 1 },
            "Advanced Settings",
            false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { ParameterIDs::powerEnabled, 1 },
            "Power",
            true));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { ParameterIDs::bindToKeyboard, 1 },
            "Bind to Keyboard",
            false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { ParameterIDs::scaleWhiteKeys, 1 },
            "Scale White Keys",
            false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { ParameterIDs::voiceLeading, 1 },
            "Voice Leading",
            false));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::auditionSound, 1 },
            "Audition Sound",
            getAuditionSoundNames(),
            0));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::chordDuration, 1 },
            "Chord Duration",
            getChordDurationNames(),
            1)); // Default: 2 Beats

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::voiceProfile, 1 },
            "Voice Profile",
            getVoiceProfileNames(),
            0)); // Default: Smooth

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { ParameterIDs::bindMode, 1 },
            "Bind Mode",
            getBindModeNames(),
            0)); // Default: Scale Degrees

        return { params.begin(), params.end() };
    }
};

} // namespace detector

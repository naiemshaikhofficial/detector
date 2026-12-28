cmake_minimum_required(VERSION 3.22)

# ==============================================================================
# Producer Toy — DETECTOR
# Professional Real-Time Musical Key & Scale Detection Plugin (VST3 / Standalone)
# ==============================================================================
project(Detector VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
    message(STATUS "[DETECTOR] Target Platform: Windows x64 (MSVC ABI)")
    if(MSVC)
        add_compile_options(/utf-8 /W4 /permissive-)
        add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
        add_compile_options("$<$<CONFIG:Release>:/GS;/guard:cf>")
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            add_link_options("$<$<CONFIG:Release>:/DYNAMICBASE;/HIGHENTROPYVA;/NXCOMPAT;/GUARD:CF;/OPT:REF;/OPT:ICF>")
        else()
            add_link_options("$<$<CONFIG:Release>:/DYNAMICBASE;/NXCOMPAT;/GUARD:CF;/OPT:REF;/OPT:ICF>")
        endif()
    endif()
endif()

# Locate JUCE 8 Framework (reuse local checkout if available)
set(LOCAL_JUCE_PATH "D:/Website/ProducerToy-Plugins/ProVerb/build/_deps/juce-src")

if(EXISTS "${LOCAL_JUCE_PATH}/CMakeLists.txt")
    message(STATUS "[DETECTOR] Using existing local JUCE installation: ${LOCAL_JUCE_PATH}")
    add_subdirectory("${LOCAL_JUCE_PATH}" juce_build)
else()
    message(STATUS "[DETECTOR] Fetching JUCE 8.0.4 from official GitHub repository...")
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Binary Data for Producer Toy Branding
juce_add_binary_data(DetectorResources
    SOURCES
        Resources/producertoy_logo.png
        Resources/producertoy_mascot.png
        Resources/detector_script_logo.png
        Resources/DetectorScriptFont.ttf
)

# DETECTOR Plugin Target (VST3, Standalone; AU on macOS; AAX/VST2 when external SDKs are provided)
if(APPLE)
    set(DETECTOR_FORMATS VST3 AU Standalone)
else()
    set(DETECTOR_FORMATS VST3 Standalone)
endif()
if(DEFINED AAX_SDK_PATH AND EXISTS "${AAX_SDK_PATH}")
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND DETECTOR_FORMATS AAX)
endif()
if(DEFINED VST2_SDK_PATH AND EXISTS "${VST2_SDK_PATH}")
    juce_set_vst2_sdk_path("${VST2_SDK_PATH}")
    list(APPEND DETECTOR_FORMATS VST)
endif()

juce_add_plugin(Detector
    COMPANY_NAME "Producer Toy"
    BUNDLE_ID "com.ProducerToy.Detector"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE PrTy
    PLUGIN_CODE Dtct
    FORMATS ${DETECTOR_FORMATS}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Installer/Assets/app_icon_256.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Installer/Assets/app_icon_256.png"
    PRODUCT_NAME "Detector"
    DESCRIPTION "Professional Real-Time Musical Key & Scale Detection Plugin"
)

target_sources(Detector
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Parameters/DetectorParameters.h
        Source/DSP/DetectorTelemetry.h
        Source/DSP/KeyDetectorEngine.cpp
        Source/DSP/KeyDetectorEngine.h
        Source/Licensing/Ed25519Verifier.h
        Source/Licensing/LicenseClient.cpp
        Source/Licensing/LicenseClient.h
        Source/Security/PluginSecurity.cpp
        Source/Security/PluginSecurity.h
        Source/UI/DetectorLookAndFeel.cpp
        Source/UI/DetectorLookAndFeel.h
        Source/UI/HeaderBarComponent.h
        Source/UI/InputPanelComponent.h
        Source/UI/CentralDetectionDisplay.h
        Source/UI/DetectionModePanel.h
        Source/UI/KeyHistoryComponent.h
        Source/UI/PianoKeyboardComponent.h
        Source/UI/AdvancedSettingsPanel.h
        Source/UI/SegmentedPillComponent.h
        Source/UI/RotaryKnobComponent.h
        Source/UI/LicensePanel.cpp
        Source/UI/LicensePanel.h
)

target_include_directories(Detector
    PRIVATE
        Source
        Source/Parameters
        Source/DSP
        Source/Licensing
        Source/Security
        Source/UI
)

option(DETECTOR_LOCAL_DEV_UNLOCK "Local developer test unlock (OFF for commercial builds)" OFF)
if(DETECTOR_LOCAL_DEV_UNLOCK)
    target_compile_definitions(Detector PRIVATE DETECTOR_LOCAL_DEV_UNLOCK=1)
endif()

target_compile_definitions(Detector
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        DETECTOR_VERSION_STRING="${PROJECT_VERSION}"
)

target_link_libraries(Detector
    PRIVATE
        DetectorResources
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_audio_devices
        juce::juce_audio_basics
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_data_structures
        juce::juce_events
        juce::juce_cryptography
        juce::juce_core
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Automated DSP & State Test Executable
add_executable(DetectorTests
    Tests/KeyDetectorTests.cpp
    Source/DSP/KeyDetectorEngine.cpp
    Source/DSP/KeyDetectorEngine.h
    Source/Parameters/DetectorParameters.h
)

target_include_directories(DetectorTests
    PRIVATE
        Source
        Source/Parameters
        Source/DSP
)

target_compile_definitions(DetectorTests
    PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(DetectorTests
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_basics
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_cryptography
        juce::juce_core
        juce::juce_events
)

# Producer Toy — DETECTOR v1.0.0

## Overview

**DETECTOR** is a real-time musical key and scale detection plugin (VST3 & Standalone) under the **Producer Toy** brand.

- **Real-time & Manual Analysis**: Continuous **Auto** tracking with temporal smoothing and hysteresis, plus **Manual** window capture via the **Analyze** button.
- **DSP Engine**: Multi-resolution Hann-windowed FFT (`2048` / `4096` / `8192` / `16384`), harmonic-weighted 12-bin chromagram extraction with spectral whitening, spectral flatness tonality gating (to avoid false certainty on drum loops), and Krumhansl-Schmuckler / Temperley key profile correlation.
- **UI**: Producer Toy monochrome obsidian & metallic silver interface with input gain & 16-segment stereo/mono meter, central circular detection dome with live spectrum, Detection Mode panel, Key History with timestamps, interactive 2-octave piano keyboard, and Advanced Settings.

---

## Build Instructions (Windows x64)

### Prerequisites
- CMake 3.22+
- Visual Studio 2022 Build Tools (MSVC x64)
- JUCE 8.0.4 (automatically reused from `D:/Website/ProducerToy-Plugins/ProVerb/build/_deps/juce-src` or fetched from GitHub)

### Build Commands
```powershell
cmake -B build -S . -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Detector_VST3 Detector_Standalone DetectorTests --parallel
```

### Build Outputs
- **VST3**: `build/Detector_artefacts/Release/VST3/DETECTOR.vst3`
- **Standalone**: `build/Detector_artefacts/Release/Standalone/DETECTOR.exe`
- **Automated DSP Tests**: `build/Release/DetectorTests.exe`

### Installing the VST3 Plugin
Copy `build/Detector_artefacts/Release/VST3/DETECTOR.vst3` into:
`C:\Program Files\Common Files\VST3\`
Then rescan plugins in your DAW (FL Studio, Ableton Live, Logic/Reaper, Cubase, etc.).

---

## Running Verification Tests
```powershell
.\build\Release\DetectorTests.exe
```
Tests cover:
1. Solo Vocals (A Minor)
2. Piano Chords (C Major)
3. Guitar Chords (G Major)
4. Bass Recording (F# Minor)
5. Synth Melody (D Minor)
6. Full Musical Mix (E Major)
7. Drum Loop (Low-Tonal Guard — must flag low tonal content instead of fake certainty)
8. Silent / No-Input Audio (must return no key)

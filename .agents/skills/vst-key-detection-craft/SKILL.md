---
name: vst-key-detection-craft
description: >-
  Engineering and DSP guidelines for building real-time JUCE/C++ audio key & scale
  detection plugins (ring-buffer instant Analyze, Note-Match + Chroma hybrid scoring,
  drag-and-drop audio file analysis, and low-spec CPU/GPU optimizations).
---

# VST Key & Scale Detection Craft

## 1. Real-Time Analysis & "Analyze" Button Reliability
- Maintain a **3-second pre-allocated history ring buffer** (`kAnalysisHistorySize = 131072`) on the background DSP thread so clicking **Analyze** immediately evaluates recent audio—even if the DAW playhead was just paused or a short clip ended.
- Auto-finalize live captures if playback stops mid-window after at least 1 tonal frame is captured.
- **Never** hide or replace the detected key with `"Low Tonal"` or `"Error"` when audio is present; always display the best-matching Key & Scale and express signal clarity via Confidence %.

## 2. Scaler-Style Hybrid Detection + Drag-and-Drop
- Combine **Chroma Correlation (65%)** with **Note-Match Ratio (35%)** (`matched_active_notes / total_active_notes`) so solo instruments (flute, trumpet, vocal) and polyphonic mixes both rank accurately across all world scales.
- Support `juce::FileDragAndDropTarget` (`WAV`, `MP3`, `AIFF`, `FLAC`, `OGG`) using `juce::AudioFormatManager::registerBasicFormats()` for instant offline file analysis without requiring DAW playback.

## 3. Low-Spec Device Optimization
- Precompute FFT bin-to-pitch-class & tuning weights once per `(fftSize, sampleRate)` change (zero `log2`/`cos` calls per frame).
- Use zero-allocation stack tracking for key candidates (no `std::vector` or `std::sort` in the frame loop).
- Pre-scale static PNG branding assets once at startup and enable `setBufferedToImage(true)` on static headers + `setOpaque(true)` on the editor with a `24 Hz` UI timer.

## 4. Separated World Scale Categories & Root Scale Mapping
- **Separate Scale Preference Categories**: Keep `Major & Minor`, `All World Scales`, `Modes & Pentatonic`, `Indian Ragas`, and `Arabic Maqams` as distinct user-selectable categories so each musical tradition can be targeted cleanly without cross-category tie ambiguity.
- **Disambiguation Scoring Rules**:
  - Apply negative-evidence weights (`-0.5` to `-0.8`) on non-scale pitch classes and a pentatonic sparsity bonus/penalty (`0.15` when top-5 bins hold `>85%` of chroma energy) so 5-note pentatonic/blues scales and 7-note modes/ragas don't falsely override each other.
  - For Arabic quarter-tone Maqams (`Bayati`, `Rast`, `Saba`, `Sikah`), split neutral intervals (`1.5`, `3.5`, `10.5`) across adjacent 12-TET bins (`0.65` each) and enforce characteristic omissions (e.g., `Saba` omits P4 `5` with `-1.0` penalty).
  - Include all 10 Hindustani Thaats (`Bilawal`, `Kalyan/Yaman`, `Khamaj`, `Bhairav`, `Bhairavi`, `Kafi`, `Asavari`, `Todi`, `Marwa`, `Poorvi`) with tonic (`2.0`) and fifth/fourth (`1.5`, or `0.2` for `P` in `Marwa`) weighting.
- **Always Compute & Display the Root / Main Scale**:
  - Map every detected scale `(root, scaleType)` to its parent Western Major/Minor key using a 3-tier hierarchy:
    1. **Diatonic Modes / Pentatonic / Equivalent Thaats & Maqams**: Rotate by modal offset `delta` (e.g., `G Mixolydian` -> `C Major / A Minor`; `C Minor Pentatonic` -> `C Minor`).
    2. **Hijaz (Phrygian Dominant)**: 5th mode of Harmonic Minor -> Parent Minor `(r + 5) % 12`.
    3. **Non-Diatonic / Microtonal Scales**: Use tonic-preserving parallel Major/Minor (minor 3rd -> `r Minor`, major 3rd -> `r Major`) validated against Krumhansl-Schmuckler correlation.

## 5. Dual-Timescale Global Root Scale Locking
- **Separate Local Scale vs. Locked Global Root Scale**:
  - Maintain a **short-term EMA** (`smoothedChroma`) for responsive local scale/mode/chord tracking, and a **long-horizon tonal-gated EMA** (`globalChroma`, `globalBassChroma`, `tau ~ 24s`, updated only on tonal frames) for the song/loop's true **Root Scale**.
- **Minimum Tonal Evidence Before Initial Lock**:
  - Do not lock `parentRootNote` on the first transient or percussive frame; require sustained tonal frames (`>= 8` tonal hops in real-time Auto mode, or full buffer in Manual/Offline mode) and minimum correlation (`>= 0.42`) before locking the initial Global Root Scale.
- **Modulation Hysteresis Gate**:
  - Once locked, keep the Global Root Scale **stuck/locked** across passing chords and short bridges. Only switch if a new key beats the locked key by a strong margin (`+0.08`) continuously for sustained modulation frames (`>= 24` tonal hops), or on Manual Analyze / file drop / reset.
- **Pinpoint Major vs. Relative Minor Tie-Breaker**:
  - Combine full-spectrum Temperley correlation (`72%`) with bass-register root/fifth correlation (`28%`), and if top-2 candidates are a relative Major/Minor pair (`|maj - min| % 12 == 3`), break ties using long-horizon bass root+fifth energy (`E_bass[r] + 0.5 * E_bass[(r+7)%12]`) and raised harmonic-minor leading-tone energy.

## 6. Scaler Detector v1.2.0 Parity & UX Standards
- **On-Screen Keyboard Live Detection**: Clicking or dragging keys on the plugin's virtual piano must also feed into `analyzeChromaDirect()` so users can discover scales and chords directly from on-screen playing (matching Scaler Detector v1.2.0).
- **Manual Scale Search / Picker**: Always provide a direct Root + Scale selector/search alongside Auto/Manual detection so users can lock any scale manually and use `Bind`, `Scale White Keys`, and `Scale Chords` immediately.
- **Chord Track Editing & Export Duration**: Support individual chord selection, right-click `Delete Chord`, and a configurable `Chord Duration` (`1 Beat`, `2 Beats`, `1 Bar`) for `DRAG MIDI` export.
- **Voice Grouping & Progression Binding**: Provide selectable voice-leading profiles (`Off`, `Smooth`, `Open`, `Drop 2`) and allow `Bind` to map either scale degrees or the detected `CHORDS` progression onto single MIDI keys.

## 7. Single-Note Pitch Detection & Full-Song Audio-to-MIDI Transcription
- **Monophonic Pitch + Octave (YIN + Parabolic Interpolation)**:
  - Run a dedicated YIN CMNDF pass (`N >= 2048` at 44.1/48 kHz) picking the **first local minimum** below `0.15` (never global min alone, which causes octave-down errors), refined via parabolic interpolation for sub-sample `f0 = fs / tau_interp`.
  - Suppress octave errors by verifying `f0/2` and `2*f0` harmonic energy and requiring `>= 3` consecutive frames (`~20-30 ms`) before accepting a `+-12` semitone jump.
  - Segment notes with onset/offset hysteresis (`Note-On: RMS > -45 dBFS & conf > 0.80`; `Note-Off: RMS < -55 dBFS or > 15 dB drop or pitch jump > 65 cents`; prune `< 45 ms`).
- **Polyphonic + Melody Song Transcription (Iterative Harmonic-Comb Subtraction)**:
  - Use a 36-bin/octave spectral salience comb (`h = 1..8`, `1/h^0.8` rolloff), iteratively extracting up to 6 simultaneous notes and subtracting each note's harmonic template.
  - Suppress harmonic ghosts at `p + 12` and `p + 19` if onset is within `+-15 ms` of `p` and salience `< 0.40 * salience(p)`.
- **960 PPQ `juce::MidiFile` Export**:
  - Convert note timestamps (`startSec`, `endSec`) to integer ticks (`ppq = 960`, `tick = llround((sec * bpm / 60.0) * 960.0)`), enforce `endTick >= startTick + 1`, resolve same-pitch overlaps, call `seq.updateMatchedPairs()`, and export via `juce::TemporaryFile`.

## 8. Transient-Gated HPCP & Visible 1-Click Relative Scale UX
- **Spectral-Flux Transient Rejection & HPCP Noise Gate**:
  - Compute positive half-wave spectral flux per frame; when flux spikes above `1.8x` running flux EMA (kick/snare/hi-hat attack), down-weight that frame's chroma contribution (`0.25x`) and skip updating global root EMA so drum transients never smear pitch classes.
  - Band-limit HPCP to `60 Hz–3800 Hz`, zero bins below `0.18 * max` (`pcpThreshold`), and apply `nonLinear` power compression (`v^1.35`) to sharpen true harmonic peaks.
- **1-Click Relative Scale Display & Swap**:
  - Always display a clear, clickable **`REL: <Relative Key>`** chip directly below/beside the primary detected scale (e.g., `D MAJOR` + `[REL: B MINOR]`). Clicking it immediately swaps the active scale to its relative pair (`computeRelativeScale`), updating the piano, `SCALE CHORDS`, and `Bind`/`White Keys` without re-analyzing.

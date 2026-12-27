# Producer Toy DETECTOR — Commercial Release & Security Guide ($4.99)

## 1. Purpose
This guide documents the commercial licensing, anti-reverse-engineering security, 32-bit/64-bit Windows builds, plugin format scope, and Windows installer packaging for **Producer Toy DETECTOR**.

## 2. Security & Anti-Keygen Architecture
DETECTOR uses the official **Producer Toy Ed25519 + SHA-512** licensing and anti-tamper stack (matching `Width` and `producertoy.com/api/v1/license`):
- **Asymmetric Ed25519 Signature (`Source/Licensing/Ed25519Verifier.h`):** Only the public verification key (`publicKeyHex`) is embedded in the plugin binary. The private signing key never leaves your server (`producertoy.com`), making offline fake keygens mathematically impossible.
- **Hardware Machine-ID Binding (`Source/Licensing/LicenseClient.cpp`):** Reads Windows `MachineGuid` (64-bit registry view) and hashes it with SHA-512 (`_ProducerToy_Detector_Entitlement`).
- **3 Activation Methods (`Source/UI/LicensePanel.cpp`):**
  1. **Serial Key:** `POST https://producertoy.com/api/v1/license/serial/activate`
  2. **Offline License File:** Signed `.ptlic` / Ed25519 token file
  3. **Online Account Pairing:** `pair/start` + `pair/poll`
- **Anti-Tamper & Compiler Hardening (`Source/Security/PluginSecurity.cpp`, `CMakeLists.txt`):**
  - `SEC_STR(...)` compile-time XOR string obfuscation.
  - Off-audio-thread `SecurityEngine` (`IsDebuggerPresent`, `CheckRemoteDebuggerPresent`, hardware debug register checks) with multi-instance reference counting so DAW teardown never crashes.
  - MSVC Release flags: `/GS`, `/guard:cf`, `/DYNAMICBASE`, `/HIGHENTROPYVA` (64-bit), `/NXCOMPAT`, `/OPT:REF`, `/OPT:ICF`.

## 3. Toy Creator Setup (Required Before Selling for $4.99)
1. Open your **Toy Creator** dashboard and create/publish the **DETECTOR** product at `$4.99`.
2. Copy the generated **Product UUID (`id`)** from Toy Creator.
3. Open `Source/Licensing/LicenseClient.h` and replace `ProductConfig::productId` (`"d37ec70r-0000-4000-8000-000000000001"`) with your real Product UUID.
4. Rebuild 64-bit (`build`) and 32-bit (`build32`).

## 4. Supported Formats & Honest Platform Scope
- **Built & Verified on Windows:**
  - **VST3 (64-bit):** `build/Detector_artefacts/Release/VST3/DETECTOR.vst3/Contents/x86_64-win/DETECTOR.vst3`
  - **VST3 (32-bit):** `build32/Detector_artefacts/Release/VST3/DETECTOR.vst3/Contents/x86-win/DETECTOR.vst3`
  - **Standalone (64-bit & 32-bit):** `DETECTOR.exe`
- **Not Buildable in This Windows Environment:**
  - **AU (`.component`):** Apple macOS + Xcode only.
  - **AAX (`.aaxplugin`):** Requires Avid AAX SDK + PACE/iLok signing.
  - **VST2 (`.dll`):** Steinberg discontinued the VST2 SDK and prohibits new commercial VST2 distribution without a pre-2018 VST2 license.

## 5. Building the Windows Installer
- Installer script: `Installer/Producer_Toy_DETECTOR_Setup.iss` (with `EULA.txt` and `README.txt`).
- Install **Inno Setup 6** (`iscc.exe`), then run:
  ```powershell
  iscc "d:\Projects\Dectector\Installer\Producer_Toy_DETECTOR_Setup.iss"
  ```
- Output: `Installer/Output/Producer_Toy_DETECTOR_Installer_v1.0.0.exe`.

## 6. Verification Steps
1. Run unit tests: `d:\Projects\Dectector\build\Release\DetectorTests.exe` (expected: `23 / 23` passed, `Total failures: 0`).
2. Validate the newly deployed VST3 with `pluginval` (Strictness Level 8) pointing to `C:\Users\Naiem Shaikh\AppData\Local\Programs\Common\VST3\DETECTOR.vst3` (or copy to `C:\Program Files\Common Files\VST3\DETECTOR.vst3` from an Administrator terminal first).

#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <array>
#include <cstdint>
#include <string>
#include <memory>

namespace detector::security
{

// ==============================================================================
// Compile-Time String Obfuscation (Constexpr XOR Encryption)
// Prevents plain-text string scraping via Ghidra, IDA Pro, strings, and hex editors.
// ==============================================================================
template <size_t N, uint8_t Key>
class ObfuscatedString
{
public:
    constexpr ObfuscatedString(const char (&str)[N])
    {
        for (size_t i = 0; i < N; ++i)
            data[i] = static_cast<char>(str[i] ^ (Key + static_cast<uint8_t>(i * 7 + 13)));
    }

    std::string decrypt() const
    {
        std::string result(N - 1, '\0');
        for (size_t i = 0; i < N - 1; ++i)
            result[i] = static_cast<char>(data[i] ^ (Key + static_cast<uint8_t>(i * 7 + 13)));
        return result;
    }

private:
    char data[N] {};
};

// Macro to generate decrypted string on stack ephemerally
#define SEC_STR(str) []() { \
    constexpr uint8_t key = static_cast<uint8_t>(__LINE__ * 17 + 42); \
    static constexpr detector::security::ObfuscatedString<sizeof(str), key> obf(str); \
    return obf.decrypt(); \
}()

// ==============================================================================
// Anti-Tamper & Security Engine (ProducerToy Security Shield)
// Runs strictly off the real-time audio thread to preserve DAW real-time safety.
// ==============================================================================
class SecurityEngine
{
public:
    static SecurityEngine& getInstance();

    // Initialize low-priority security audit monitor
    void startSecurityMonitor();
    void stopSecurityMonitor();

    // Check if binary integrity has been compromised or debugger is attached
    bool isEnvironmentCompromised() const noexcept;

    // Entangled DSP integrity factor: returns 1.0f when authentic,
    // subtly degrades if memory tampering or active debugger hook is detected.
    float getDspIntegrityFactor() const noexcept;

    // Fast static detection
    bool isDebuggerAttached() const noexcept;
    bool verifyCodeIntegrity() const noexcept;

private:
    SecurityEngine();
    ~SecurityEngine();

    std::atomic<bool> isCompromised { false };
    std::atomic<float> dspIntegrity { 1.0f };
    std::atomic<bool> monitorRunning { false };
    std::atomic<int> activeClients { 0 };

    class MonitorThread;
    std::unique_ptr<MonitorThread> monitorThread;

    void performSecurityAudit() noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SecurityEngine)
};

} // namespace detector::security

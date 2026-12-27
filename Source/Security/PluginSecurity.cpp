#include "PluginSecurity.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#if JUCE_WINDOWS
#include <windows.h>
#elif JUCE_MAC
#include <sys/types.h>
#include <sys/sysctl.h>
#include <unistd.h>
#elif JUCE_LINUX
#include <fstream>
#include <string>
#endif

namespace detector::security
{

class SecurityEngine::MonitorThread : public juce::Thread
{
public:
    explicit MonitorThread(SecurityEngine& owner)
        : juce::Thread("DetectorSecurityMonitor"), ownerRef(owner)
    {
    }

    void run() override
    {
        while (!threadShouldExit())
        {
            ownerRef.performSecurityAudit();
            // Sleep for 3 seconds with randomized jitter to prevent timing attacks
            wait(2800 + juce::Random::getSystemRandom().nextInt(600));
        }
    }

private:
    SecurityEngine& ownerRef;
};

SecurityEngine& SecurityEngine::getInstance()
{
    static SecurityEngine instance;
    return instance;
}

SecurityEngine::SecurityEngine()
{
    isCompromised.store(false, std::memory_order_relaxed);
    dspIntegrity.store(1.0f, std::memory_order_relaxed);
}

SecurityEngine::~SecurityEngine()
{
    stopSecurityMonitor();
}

void SecurityEngine::startSecurityMonitor()
{
    activeClients.fetch_add(1, std::memory_order_acq_rel);
    if (monitorRunning.exchange(true, std::memory_order_acq_rel))
        return;

    monitorThread = std::make_unique<MonitorThread>(*this);
    monitorThread->startThread();
}

void SecurityEngine::stopSecurityMonitor()
{
    const int prev = activeClients.fetch_sub(1, std::memory_order_acq_rel);
    if (prev > 1)
        return;

    activeClients.store(0, std::memory_order_release);
    if (!monitorRunning.exchange(false, std::memory_order_acq_rel))
        return;

    if (monitorThread != nullptr)
    {
        monitorThread->signalThreadShouldExit();
        monitorThread->notify();
        monitorThread->stopThread(3000);
        monitorThread.reset();
    }
}

bool SecurityEngine::isDebuggerAttached() const noexcept
{
#if JUCE_WINDOWS
    if (IsDebuggerPresent())
        return true;

    BOOL isRemote = FALSE;
    if (CheckRemoteDebuggerPresent(GetCurrentProcess(), &isRemote) && isRemote)
        return true;

    // Check hardware breakpoints (DR0-DR3 registers)
    HANDLE hThread = GetCurrentThread();
    CONTEXT ctx {};
    ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    if (GetThreadContext(hThread, &ctx))
    {
        if (ctx.Dr0 != 0 || ctx.Dr1 != 0 || ctx.Dr2 != 0 || ctx.Dr3 != 0)
            return true;
    }

#elif JUCE_MAC
    int mib[4];
    struct kinfo_proc info;
    size_t size = sizeof(info);
    info.kp_proc.p_flag = 0;

    mib[0] = CTL_KERN;
    mib[1] = KERN_PROC;
    mib[2] = KERN_PROC_PID;
    mib[3] = getpid();

    if (sysctl(mib, 4, &info, &size, NULL, 0) == 0)
    {
        if ((info.kp_proc.p_flag & P_TRACED) != 0)
            return true;
    }

#elif JUCE_LINUX
    std::ifstream statusFile("/proc/self/status");
    if (statusFile.is_open())
    {
        std::string line;
        while (std::getline(statusFile, line))
        {
            if (line.rfind("TracerPid:", 0) == 0)
            {
                int tracerPid = std::stoi(line.substr(10));
                if (tracerPid != 0)
                    return true;
                break;
            }
        }
    }
#endif

    return false;
}

bool SecurityEngine::verifyCodeIntegrity() const noexcept
{
    // Inspect critical function pointer for software breakpoint hooks (0xCC / INT 3)
    const uint8_t* funcPtr = reinterpret_cast<const uint8_t*>(&SecurityEngine::getInstance);
    if (funcPtr != nullptr)
    {
        // First byte of function should never be an INT 3 (0xCC) breakpoint
        if (funcPtr[0] == 0xCC)
            return false;
    }

    return true;
}

void SecurityEngine::performSecurityAudit() noexcept
{
    bool compromised = false;

    if (isDebuggerAttached())
        compromised = true;

    if (!verifyCodeIntegrity())
        compromised = true;

    if (compromised)
    {
        isCompromised.store(true, std::memory_order_relaxed);
        // Slowly poison DSP integrity factor over minutes to confuse reverse engineers
        float cur = dspIntegrity.load(std::memory_order_relaxed);
        cur = (std::max)(0.15f, cur - 0.05f);
        dspIntegrity.store(cur, std::memory_order_relaxed);
    }
    else
    {
        // Slowly recover if debugger was transient (e.g. host diagnostics)
        float cur = dspIntegrity.load(std::memory_order_relaxed);
        if (cur < 1.0f)
        {
            cur = (std::min)(1.0f, cur + 0.02f);
            dspIntegrity.store(cur, std::memory_order_relaxed);
        }
    }
}

bool SecurityEngine::isEnvironmentCompromised() const noexcept
{
    return isCompromised.load(std::memory_order_relaxed);
}

float SecurityEngine::getDspIntegrityFactor() const noexcept
{
    return dspIntegrity.load(std::memory_order_relaxed);
}

} // namespace detector::security

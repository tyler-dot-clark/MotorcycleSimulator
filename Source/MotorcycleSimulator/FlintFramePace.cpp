#include "FlintFramePace.h"

#include "Engine/Engine.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Performance/MaxTickRateHandlerModule.h"
#include "Stats/ThreadIdleStats.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace FlintFramePace
{
#if PLATFORM_WINDOWS
// Only this process owns the handle. Never adjust global timer resolution or tick deltas.
class FLimiter final
{
    HANDLE Timer = nullptr;
    bool bEnabled = false;
    bool bFailed = false;

    void DisableOnError(const TCHAR* Reason)
    {
        bFailed = true;
        UE_LOG(LogTemp, Warning, TEXT("FlintPace %s. Returning to engine timing."), Reason);
    }

public:
    bool bHandled = false;
    double SleptMs = 0.0;
    double OvershootMs = 0.0;

    void Initialize()
    {
        if (Timer) return;
        Timer = ::CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
            TIMER_MODIFY_STATE | SYNCHRONIZE);
        if (!Timer) DisableOnError(TEXT("High resolution timer unavailable"));
        bEnabled = GetAvailable();
    }

    ~FLimiter()
    {
        if (Timer) ::CloseHandle(Timer);
    }

    bool GetAvailable() const { return Timer && !bFailed; }
    bool GetEnabled() const { return bEnabled && GetAvailable(); }
    void SetEnabled(bool bEnable) { bEnabled = bEnable; }
    FDelegateHandle Hook;

    void BeforeTick()
    {
        bHandled = false;
        SleptMs = OvershootMs = 0.0;
        if (!GetEnabled() || !GEngine || GEngine->bUseFixedFrameRate || GEngine->GetCustomTimeStep() ||
            FApp::UseFixedTimeStep() || FApp::IsBenchmarking() || IsEngineExitRequested() ||
            GEngine->GetMaxFPS() != 60.f)
            return;

        // UE 5.9 broadcasts OnBeginFrame before UpdateLastTime. Leave the final
        // millisecond to UE's short-wait path, including its normal clock update.
        constexpr double Period = 1.0 / 60.0;
        constexpr double Tail = 0.001;
        const double Deadline = FApp::GetCurrentTime() + Period;
        const double Begin = FPlatformTime::Seconds();
        const double Remaining = Deadline - Begin;
        if (Remaining <= Tail || Remaining > Period) return;

        UE::Stats::FThreadIdleStats::FScopeIdle Idle;
        {
            LARGE_INTEGER Due;
            Due.QuadPart = -FMath::Max<int64>(1, static_cast<int64>((Remaining - Tail) * 10000000.0));
            if (!::SetWaitableTimer(Timer, &Due, 0, nullptr, nullptr, false))
            {
                DisableOnError(TEXT("Timer arm failed"));
                return;
            }
            const DWORD Status = ::WaitForSingleObject(Timer, 25);
            SleptMs = (FPlatformTime::Seconds() - Begin) * 1000.0;
            if (Status != WAIT_OBJECT_0)
            {
                DisableOnError(TEXT("Timer wait failed or timed out"));
                return;
            }
        }

        OvershootMs = FMath::Max(0.0, 1000.0 * (FPlatformTime::Seconds() - Deadline));
        bHandled = true;
    }
};

static TUniquePtr<FLimiter> Limiter;
#endif

void Start()
{
#if PLATFORM_WINDOWS
    if (Limiter || GIsEditor || IsRunningCommandlet() || IsRunningDedicatedServer() ||
        !FParse::Param(FCommandLine::Get(), TEXT("FlintPace"))) return;
    auto& Registry = IModularFeatures::Get();
    const FName Key = IMaxTickRateHandlerModule::GetModularFeatureName();
    if (Registry.IsModularFeatureAvailable(Key))
    {
        UE_LOG(LogTemp, Warning, TEXT("FlintPace leaving existing frame handler active"));
        return;
    }
    Limiter = MakeUnique<FLimiter>();
    Limiter->Initialize();
    if (!Limiter->GetAvailable())
    {
        Limiter.Reset();
        return;
    }
    Limiter->Hook = FCoreDelegates::OnBeginFrame.AddRaw(Limiter.Get(), &FLimiter::BeforeTick);
    UE_LOG(LogTemp, Display, TEXT("FlintPace registered high resolution timer for 60 Hz"));
#endif
}

void Stop()
{
#if PLATFORM_WINDOWS
    if (!Limiter) return;
    FCoreDelegates::OnBeginFrame.Remove(Limiter->Hook);
    Limiter.Reset();
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
void BeginPass(int32 Index)
{
#if PLATFORM_WINDOWS
    if (!Limiter || !FParse::Param(FCommandLine::Get(), TEXT("CountyTest")) ||
        !FParse::Param(FCommandLine::Get(), TEXT("FlintPaceAB"))) return;
    // Stock, precise, precise, stock. Swap order on alternate roads.
    const int32 Slot = Index % 4;
    Limiter->SetEnabled(Slot == 1 || Slot == 2);
    UE_LOG(LogTemp, Display, TEXT("FlintPace pass=%d precise=%d"), Index, int32(Limiter->GetEnabled()));
#endif
}

void AppendMetrics(FString& Csv)
{
    bool bPrecise = false;
    bool bHandled = false;
    double Slept = 0.0;
    double Late = 0.0;
#if PLATFORM_WINDOWS
    if (Limiter)
    {
        bPrecise = Limiter->GetEnabled();
        bHandled = Limiter->bHandled;
        Slept = Limiter->SleptMs;
        Late = Limiter->OvershootMs;
    }
#endif
    // UE starts its own idle counter after OnBeginFrame. Measure the pre-wait separately.
    Csv.Appendf(TEXT(",%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%d"), int32(bPrecise), int32(bHandled),
        1000.0 * FApp::GetDeltaTime(), 1000.0 * FApp::GetIdleTime(),
        1000.0 * FApp::GetIdleTimeOvershoot(), Slept, Late, int32(FApp::HasFocus()));
}
#endif
}

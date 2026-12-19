#pragma once
#include "CoreMinimal.h"
#include "EngineModel.h"

// Wall here is unpaused game delta supplied by Unreal, distinct from monotonic
// device time and GPU frame timing. All counters last for the component lifetime.
struct FSimulationTime
{
	uint64 Requested=0, Executed=0, Discarded=0, Capped=0, Consecutive=0, MaxConsecutive=0;
	double Wall=0., MaxFrame=0.;
	double CompletedSeconds() const { return Executed*FEngineModel::StepSeconds; }
	double DiscardedSeconds() const { return Discarded*FEngineModel::StepSeconds; }
	void Add(double Seconds, uint64 Due, int32 Count)
	{
		Wall+=Seconds;
		MaxFrame=FMath::Max(MaxFrame,Seconds);
		Requested+=Due;
		Executed+=Count;
		Discarded+=Due-Count;
		if (Due>uint64(Count)) { ++Capped; ++Consecutive; }
		else Consecutive=0;
		MaxConsecutive=FMath::Max(MaxConsecutive,Consecutive);
	}
	void Cancel(int32 Count) { Executed-=Count; Discarded+=Count; }
};

struct FSimulationClock
{
	static constexpr int32 MaxSteps=8;
	FSimulationTime Total, Startup, Warm;
	double Fraction=0., ResetSeconds=0.;
	bool bStartup=true;

	int32 Consume(double Seconds)
	{
		if (!FMath::IsFinite(Seconds) || Seconds<=0.) return 0;
		// Guard corrupt deltas before converting to an integer. Never carry
		// whole-step debt. Snap only roundoff at a step boundary.
		if (Seconds>86400.) return 0;
		const double Due=Seconds/FEngineModel::StepSeconds+Fraction;
		const int32 Whole=int32(Due+1.e-11);
		Fraction=FMath::Max(0.,Due-Whole);
		const int32 Count=FMath::Min(Whole,MaxSteps);
		bStartup=Total.Executed<240;
		Total.Add(Seconds,Whole,Count);
		(bStartup ? Startup : Warm).Add(Seconds,Whole,Count);
		return Count;
	}
	// Only for early termination after Consume, before the next batch.
	void Cancel(int32 Remaining)
	{
		check(Remaining>=0 && Remaining<=MaxSteps && uint64(Remaining)<=Total.Executed);
		Total.Cancel(Remaining);
		(bStartup ? Startup : Warm).Cancel(Remaining);
	}
	void Pause() { Total.Consecutive=Startup.Consecutive=Warm.Consecutive=0; }
	void Recover()
	{
		Pause();
		ResetSeconds+=Fraction*FEngineModel::StepSeconds;
		Fraction=0.;
	}
	int32 DroppedSteps() const { return int32(FMath::Min(Total.Discarded,uint64(MAX_int32))); }
	void Report(const TCHAR* Mode) const
	{
		for (const auto* T : {&Startup,&Warm})
		{
			UE_LOG(LogTemp,Display,TEXT("Timing20 mode=%s phase=%s gameDeltaSec=%.6f completed=%.6f requested=%llu executed=%llu discarded=%llu lostSec=%.6f maxMs=%.3f capped=%llu consecutive=%llu maxRun=%llu sessionFraction=%.6f resetSec=%.6f"),
				Mode,T==&Startup ? TEXT("init") : TEXT("warm"),T->Wall,T->CompletedSeconds(),T->Requested,T->Executed,
				T->Discarded,T->DiscardedSeconds(),1000.*T->MaxFrame,T->Capped,T->Consecutive,T->MaxConsecutive,Fraction,ResetSeconds);
		}
	}
};

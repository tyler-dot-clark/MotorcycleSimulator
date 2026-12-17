#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "EngineModel.h"

class APracticeGameMode;
void StartEngineVerification(APracticeGameMode* Mode);

// Keep fractional steps across frames. Discard excess whole steps after a hitch.
struct FEngineStepClock
{
	static constexpr int32 MaxSteps = 8;
	double Fraction = 0.;
	int32 Dropped = 0;

	int32 Consume(double Seconds)
	{
		if (!FMath::IsFinite(Seconds) || Seconds <= 0.) return 0;
		const double Due = FMath::Min(Seconds / FEngineModel::StepSeconds + Fraction, double(MAX_int32));
		const int32 Whole = int32(Due);
		Fraction = Due - Whole;
		const int32 Count = FMath::Min(Whole, MaxSteps);
		Dropped += FMath::Min(Whole - Count, MAX_int32 - Dropped);
		return Count;
	}
};

struct FNeutralBench
{
	FEngineModel Engine;
	FEngineStepClock Clock;

	static bool Requested()
	{
		const TCHAR* Args = FCommandLine::Get();
		return FParse::Param(Args, TEXT("EngineBench")) || FParse::Param(Args, TEXT("EngineTest"));
	}
};
#endif

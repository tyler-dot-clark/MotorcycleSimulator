#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "SimulationClock.h"

class APracticeGameMode;
void StartEngineVerification(APracticeGameMode* Mode);

struct FNeutralBench
{
	FEngineModel Engine;
	FSimulationClock Clock;

	static bool Requested()
	{
		const TCHAR* Args = FCommandLine::Get();
		return FParse::Param(Args, TEXT("EngineBench")) || FParse::Param(Args, TEXT("EngineTest"));
	}
};
#endif

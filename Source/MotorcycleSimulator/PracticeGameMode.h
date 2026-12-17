#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "PracticeGameMode.generated.h"

UCLASS()
class MOTORCYCLESIMULATOR_API APracticeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APracticeGameMode();
	virtual void StartPlay() override;
};

UCLASS()
class MOTORCYCLESIMULATOR_API APracticeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
#if WITH_DEV_AUTOMATION_TESTS
private:
	void DrawEngineBench(const struct FEngineSample& Sample, bool bAwaitingNeutral, int32 DroppedSteps);
#endif
};

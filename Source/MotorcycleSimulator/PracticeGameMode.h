#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "WheelIndicators.h"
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
private:
	WheelIndicators::FIndicator FrontIndicator, RearIndicator;
	int32 LastResetCount=INDEX_NONE;
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FPolishCockpitTest;
	WheelIndicators::EEvent TestFront=WheelIndicators::EEvent::None, TestRear=WheelIndicators::EEvent::None;
	void DrawEngineBench(const struct FEngineSample& Sample, bool bAwaitingNeutral, int32 DroppedSteps);
#endif
};

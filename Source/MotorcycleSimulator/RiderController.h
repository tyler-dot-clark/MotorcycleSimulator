#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RiderCommands.h"
#include "RiderController.generated.h"

class UInputAction;
class UInputMappingContext;

UCLASS()
class MOTORCYCLESIMULATOR_API ARiderController : public APlayerController
{
	GENERATED_BODY()

public:
	// Called once per pawn tick, after the controller has processed input.
	FRiderCommands SampleCommands(float DeltaSeconds);
	void RequireNeutral();
	bool IsAwaitingNeutral() const { return bAwaitingNeutral; }
	virtual void FlushPressedKeys() override;

protected:
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.5", ClampMax="30"))
	float ThrottleUnitsPerSecond = 9.f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.5", ClampMax="30"))
	float SteerUnitsPerSecond = 10.f;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> RiderContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FrontBrakeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RearBrakeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SteerAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookYawAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookPitchAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ResetAction;

	float Throttle = 0.f;
	float Steer = 0.f;
	bool bResetHeld = false;
	bool bAwaitingNeutral = true;
};

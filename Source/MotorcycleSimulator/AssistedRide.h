#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RiderCommands.h"
#include "AssistedRide.generated.h"

/** Flat-course kinematic model. Only this component moves the upright collision box. */
UCLASS()
class MOTORCYCLESIMULATOR_API UAssistedRide : public UActorComponent
{
	GENERATED_BODY()

public:
	void Reset(const FTransform& Start);
	float Advance(float DeltaSeconds, const FRiderCommands& Input);

	float GetSpeedKmh() const { return Speed * 3.6f; }
	float GetLeanDegrees() const { return LeanDegrees; }
	const FRiderCommands& GetCommands() const { return Commands; }
	bool IsBlocked() const { return bBlocked; }
	int32 GetDroppedFrames() const { return DroppedFrames; }

private:
	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.1", ClampMax="5", Units="m/s^2"))
	float DriveAcceleration = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.1", ClampMax="8", Units="m/s^2"))
	float FrontDeceleration = 2.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.1", ClampMax="8", Units="m/s^2"))
	float RearDeceleration = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0", ClampMax="2", Units="m/s^2"))
	float CoastDeceleration = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="1", ClampMax="10", Units="m/s"))
	float CruiseSpeed = 6.1f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="5", ClampMax="30", Units="m"))
	float TurnRadius = 12.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0", ClampMax="25", Units="deg"))
	float MaxLean = 18.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="1", ClampMax="20"))
	float LeanResponsePerSecond = 6.f;

	FRiderCommands Commands;
	float Speed = 0.f;
	float LeanDegrees = 0.f;
	double Remainder = 0.;
	int32 DroppedFrames = 0;
	bool bBlocked = false;
};

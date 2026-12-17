#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MotorcyclePawn.generated.h"

class UAssistedRide;
class UBikeVisuals;
class UCameraComponent;

enum class ECourseStage : uint8 { RightGate, LeftGate, StopBox, Hit, Miss };

UCLASS()
class MOTORCYCLESIMULATOR_API AMotorcyclePawn : public APawn
{
	GENERATED_BODY()

public:
	AMotorcyclePawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	const UAssistedRide& GetRide() const { return *Ride; }
	ECourseStage GetStage() const { return Stage; }
	int32 GetResetCount() const { return ResetCount; }

private:
	void UpdateCourse(const FVector& Previous, float DeltaSeconds);
	void UpdateView(float DeltaSeconds, float TravelCm);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAssistedRide> Ride;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBikeVisuals> Bike;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Helmet;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="115", ClampMax="185", Units="cm"))
	float EyeHeight = 145.f;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="-65", ClampMax="0", Units="cm"))
	float EyeForward = -32.f;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="-30", ClampMax="0", Units="deg"))
	float ViewPitch = -13.f;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="65", ClampMax="115", Units="deg"))
	float HorizontalFOV = 90.f;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="0", ClampMax="1"))
	float RollFraction = 0.35f;

	FTransform Start;
	ECourseStage Stage = ECourseStage::RightGate;
	float StopTimer = 0.f;
	float HeadYaw = 0.f;
	float HeadPitch = 0.f;
	int32 ResetCount = 0;
};

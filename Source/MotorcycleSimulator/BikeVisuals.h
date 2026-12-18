#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BikeVisuals.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UProceduralMeshComponent;
class UTexture2D;
class USceneCaptureComponent2D;
struct FWheelState;

/** Cosmetic rig with the origin on the ground, halfway between the contact patches. */
UCLASS()
class MOTORCYCLESIMULATOR_API UBikeVisuals : public USceneComponent
{
	GENERATED_BODY()

public:
	UBikeVisuals();

	/** Travel since last frame in cm. Positive roll and steering move the rider right. */
	void UpdatePose(float LeanDegrees, float BarDegrees, float DistanceCm, int32 Mph, int32 Rpm, int32 Gear,
		const FWheelState* Wheels);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cylinder;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Sphere;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Paint;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Steering;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ForkSlider;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Swingarm;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> FrontWheel;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> RearWheel;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Backlight;

	UPROPERTY()
	TObjectPtr<UTexture2D> White;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Display;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> RearView;

	double NextRearFrame = 0.;
	FVector LastRearLocation = FVector::ZeroVector;

	void UpdateDisplay(int32 Mph, int32 Rpm, int32 Gear);
	TArray<FVector> Segments;
	double TripCm = 0.;
	FVector RestOrigin = FVector::ZeroVector;

	float FrontDegrees = 0.f;
	float RearDegrees = 0.f;
	int32 DisplayedGear = -2;
	int32 DisplayedMph = INDEX_NONE;
	int32 DisplayedBars = INDEX_NONE;
	int32 DisplayedTrip = INDEX_NONE;
	int32 DisplayedClock = INDEX_NONE;
	double NextClockPoll = 0.;
};

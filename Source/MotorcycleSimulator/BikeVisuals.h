#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BikeVisuals.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class USpotLightComponent;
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

	/** Signal is -1 left, +1 right. Advance with gameplay delta, zero when paused.
	 *  bEnabled controls projection alone for matched performance measurements. */
	void SetLighting(bool bHigh, int32 Signal, bool bBraking, float Seconds, bool bEnabled = true);
	void ResetTrip() { TripCm=0.; }
#if WITH_DEV_AUTOMATION_TESTS
	bool CheckLighting(bool bHigh, int32 Signal, bool bBraking) const;
#endif

protected:
	virtual void BeginPlay() override;

	// Presentation tuning for the current exposure. Intensities are UE unitless, not photometric data.
	UPROPERTY(EditDefaultsOnly, Category="Lighting|Low beam", meta=(Units="m", ClampMin="10", ClampMax="80"))
	float LowRangeM = 48.f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|Low beam", meta=(ClampMin="1", ClampMax="100"))
	float LowIntensity = 8.f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|Low beam", meta=(Units="deg", ClampMin="0.1", ClampMax="4"))
	float LowCutoffDegrees = .8f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|High beam", meta=(Units="m", ClampMin="85", ClampMax="200"))
	float HighRangeM = 110.f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|High beam", meta=(ClampMin="1", ClampMax="150"))
	float HighIntensity = 26.f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|High beam", meta=(Units="deg", ClampMin="-4", ClampMax="2"))
	float HighPitchDegrees = -1.f;

private:
	void CreateLighting(UMaterialInterface* Lens);

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> LowBeam;

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> HighBeam;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HighEmitter;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TailEmitter;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LeftEmitter;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RightEmitter;

	float BlinkSeconds = 0.f;
	int32 SelectedSignal = 0;
	int32 LitSignal = 0;
	bool bHighLit = false;
	bool bBrakeLit = false;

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

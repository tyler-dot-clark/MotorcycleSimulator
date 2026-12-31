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
		const FWheelState* Wheels, bool bRigidPose = false);

	/** Signal is -1 left, +1 right. Advance with gameplay delta, zero when paused.
	 *  bEnabled controls projection alone for matched performance measurements. */
	void SetLighting(bool bHigh, int32 Signal, bool bBraking, float Seconds, bool bEnabled = true);
	bool HasReplica() const { return ReplicaPaint.Num()==4; }
	void SetIceFluo(bool bIce);
	void ResetTrip() { TripCm=0.; }
	bool RearViewStarted() const { return !RearView || NextRearFrame>0.; }
#if WITH_DEV_AUTOMATION_TESTS
	bool CheckLighting(bool bHigh, int32 Signal, bool bBraking) const;
	double ScheduledMirrorInterval=0.;
	int32 TestClock() const { return DisplayedClock; }
	void TestOriginalFinish() { SetSkyGlint(1.f); }
#endif

protected:
	virtual void BeginPlay() override;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
#endif

	// Presentation tuning for the current exposure. Intensities are UE unitless, not photometric data.
	UPROPERTY(EditDefaultsOnly, Category="Lighting|Low beam", meta=(Units="m", ClampMin="10", ClampMax="80"))
	float LowRangeM = 65.f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|Low beam", meta=(ClampMin="0.1", ClampMax="8"))
	float LowIntensity = 2.25f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|High beam", meta=(Units="m", ClampMin="85", ClampMax="200"))
	float HighRangeM = 110.f;

	UPROPERTY(EditDefaultsOnly, Category="Lighting|High beam", meta=(ClampMin="1", ClampMax="150"))
	float HighIntensity = 14.f;

private:
	friend struct FCrashReview;
	friend struct FFireTowerVerification;
	bool MountReplica(UMaterialInterface* Body, UMaterialInterface* Lens);
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ReplicaPaint;
	bool bIcePaint=false;
	void PoseControls(int32 Gear);
	void PoseTag(int32 Mph, double Now);
	void SeatReplicaTires(const FWheelState* State,bool bRigid);
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> FrontShade;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> RearShade;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> EngineShade;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> KeyTag;
	double TagTime=-1., TagPhase=0., TagLift=0.;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> BrakeLever;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ClutchLever;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> GripPivot;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> FootBrake;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ShiftPedal;
	double ShiftStart=-1.;
	int32 ShiftDirection=0;
	void CreateLighting(UMaterialInterface* Lens);
	void ApplyOptics();
	uint32 OpticsRevision=0;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LowMask;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HighMask;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Reflector;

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

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RearGlass;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RearFill;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyFinishes;
	float LastGlint=-1.f;
	void SetSkyGlint(float Amount);

	double NextRearFrame = 0.;
	FVector LastRearLocation = FVector::ZeroVector;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	TSharedPtr<struct FRearLightGrid> RearGrid;
	void SaddleRear(float Bars, float Lean, bool bRigidPose);
	uint64 LastRearFrame=MAX_uint64;
	double LastRearTime=0., LastRearInterval=0.;
	int32 LastRearReset=INDEX_NONE;
	bool bRearRigid=false;
	bool bP2RearHeld=false;
	TSharedPtr<class ISceneViewExtension,ESPMode::ThreadSafe> RearCascades;
	TSharedPtr<struct FP2RearDelivery,ESPMode::ThreadSafe> P2Delivery;
	double PreviousPoseTime=0.;
	uint64 PreviousPoseFrame=MAX_uint64;
	FTransform PreviousSteering=FTransform::Identity;
	FTransform FrameStartSteering=FTransform::Identity;
#endif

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
};

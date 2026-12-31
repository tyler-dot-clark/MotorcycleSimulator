#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "County.h"
#include "CourseEvaluation.h"
#include "MotorcyclePawn.generated.h"

class UAssistedRide;
class UBikeVisuals;
class UCameraComponent;
class UEngineVoice;

UCLASS()
class MOTORCYCLESIMULATOR_API AMotorcyclePawn : public APawn
{
	GENERATED_BODY()

public:
	AMotorcyclePawn();
	void CycleView();
	bool IsInspecting() const { return ViewIndex != 0; }
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	const UAssistedRide& GetRide() const { return *Ride; }
	int32 VoiceCallbacks() const;
	ECourseStage GetStage() const { return Course.GetStage(); }
	int32 GetResetCount() const { return ResetCount; }
	const FTransform& GetSafePose() const { return SafePose; }
	bool IsFlint() const { return bFlint; }
	bool IsCounty() const { return bCounty; }
	bool IsLoadingCockpit() const { return CockpitLoading.IsValid(); }
	const FCountyPosition& CountyPosition() const;
	bool OffRoute() const { return bOffRoute; }
	double RouteMetres() const { return Progress; }
	int32 Laps() const { return Completed; }
	void RequestStation(bool bHome);
	bool RequestTravel(const FString& Id);
	bool AtMotorWorks() const;
	bool HasPendingTravel() const { return PendingTravelEdge!=INDEX_NONE; }
	void RequestRecovery() { bRecover=true; }
	void Park(bool bTitle);
	void Dolly(float Age);
#if WITH_DEV_AUTOMATION_TESTS
	bool bTestDark=false;
	int32 CameraIndex() const { return ViewIndex; }
	const struct FNeutralBench* GetEngineBench() const { return Bench.Get(); }
	UAssistedRide& TestRide() { return *Ride; }
	TOptional<FVector2D> RoadTestInput;
#endif

private:
	TSharedPtr<struct FCockpitLoading> CockpitLoading;
	TSharedPtr<class FFlintEnvironment> Environment;
	void UpdateEnvironment(bool bHardMute=false);
#if WITH_DEV_AUTOMATION_TESTS
	TSharedPtr<struct FNeutralBench> Bench;
#endif
	friend class FRideTuning;
	friend struct FWorksVerification;
	friend struct FFireTowerVerification;
	friend struct FRiderReview;
	friend struct FCrashReview;
	void PreviewTuning();
	void UpdateView(float DeltaSeconds, float TravelCm);
	void RememberRideView();
	void FollowCrash(float DeltaSeconds);
	void UpdateSplash(float DeltaSeconds);
	void UpdateCrashMarks(float DeltaSeconds);
	void ClearCrashMarks();
	UPROPERTY(Transient)
	TObjectPtr<class UProceduralMeshComponent> Debris;
	TSharedPtr<struct FCrashMarks> Marks;
	FVector PreviousFocus=FVector::ZeroVector, ViewTrail=FVector::ZeroVector;
	double ViewWidth=0., ViewClearance=1., BrushHold=0.;
	UPROPERTY(Transient)
	TObjectPtr<class UProceduralMeshComponent> Spray;
	int32 SplashSerial=0;
	double SplashAge=0.;
	FVector SplashDrift=FVector::ZeroVector;
	TArray<FVector> SprayPoints;
	TArray<FColor> SprayColors;
	double EntryYaw = 0.;
	FVector ViewArm = FVector(-32., 0., 89.);
	FQuat ViewGaze = FQuat::Identity;
	float ViewLens = 90.f;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAssistedRide> Ride;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UEngineVoice> Voice;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBikeVisuals> Bike;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Helmet;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> PeripheralMaterial;
	bool bForcePeriphery=false;
	bool bPeripheryActive=false;

	void UpdatePeriphery(float Amount);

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

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="0", ClampMax="110", Units="deg"))
	float LookYawLimit = 65.f;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="0", ClampMax="45", Units="deg"))
	float LookPitchLimit = 20.f;

	UPROPERTY(EditDefaultsOnly, Category="Helmet", meta=(ClampMin="1", ClampMax="20"))
	float LookResponse = 8.f;

	UPROPERTY(EditDefaultsOnly, Category="Cockpit", meta=(ClampMin="0", ClampMax="30", Units="deg"))
	float BarAngle = 12.f;

	int32 ViewIndex = 0;
	bool bRecover=false;
	float RearBlend=0.f;
	FTransform Start;
	void UpdateRoad();
	bool bFlint = false;
	bool bCounty = false;
	int32 CountyStop = 0;
	bool bWorksRecovery = false;
	void TrackRecovery();
	FTransform SafePose;
	FCountyPosition SafeTowerLane;
	bool TowerClear(const FTransform& Candidate,bool Clay=false) const;
    int32 OvalSense=0;
    FTransform ApproachLane=FTransform::Identity;
    bool ClayLanding(FVector P,int32 Sense,FTransform& Out) const;
    bool RememberClay();
    bool ResolveClay();
	bool bOffRoute = false;
	double Progress = 0.;
	int32 Completed = 0;
	int32 NextSector = 1;
	int32 PendingStation = INDEX_NONE;
	int32 PendingTravelEdge = INDEX_NONE;
	FTransform PendingTravelPose;
	FCourseEvaluation Course;
	double LastActiveTick = 0.;
	double ActiveWallSeconds = 0.;
	double MaxWallFrame = 0.;
	float HeadYaw = 0.f;
	float HeadPitch = 0.f;
	int32 ResetCount = 0;
};

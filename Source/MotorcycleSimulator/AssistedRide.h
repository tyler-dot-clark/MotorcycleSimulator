#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RiderActuators.h"
#include "SimulationClock.h"
#include "CourseEvaluation.h"
#include "MT07Drive.h"
#include "ManualDrive.h"
#include "AssistedSteering.h"
#include "RideUnits.h"
#include "County.h"
#include "CrashBody.h"
#include "CrashSound.h"
#include "CountySurface.h"
#include "RiderMotion.h"
#include "AssistedRide.generated.h"

// Four seconds at 30 Hz, independent of rendering and whether telemetry is visible.
struct FBrakeHistory
{
	struct FPoint { float Front, Rear, LeanDeg; };
	static constexpr int32 Intervals = 120;
	FPoint Samples[Intervals+1] = {};
	int32 Head = 0, Phase = 0;

	void Record(const FRiderCommands& Input, float Lean)
	{
		if (++Phase != 4) return;
		Phase = 0;
		Head = (Head+1) % UE_ARRAY_COUNT(Samples);
		Samples[Head] = {Input.FrontBrake, Input.RearBrake, Lean};
	}

	const FPoint& At(int32 Index) const { return Samples[(Head+1+Index) % UE_ARRAY_COUNT(Samples)]; }
};

/** Fixed-step motion. Only this component moves the upright collision box. */
UCLASS()
class MOTORCYCLESIMULATOR_API UAssistedRide : public UActorComponent
{
	GENERATED_BODY()

public:
	UAssistedRide();
	bool IsMT07() const { return bMT07; }
	bool IsManual() const { return bManual; }
	bool UsesWheels() const { return Manual.bUseWheels; }
	bool UsesBalance() const { return Manual.bUseBalance; }
	bool UsesRoadModel() const { return Manual.bRoadModel; }
	bool UsesCoupled() const { return Manual.bCoupled; }
	FRiderMotionPose RiderPose() const { return RiderMotion.Pose(); }
	bool UsesRevisedRider() const { return bRevisedRider; }
	void PauseRiderMotion() { RiderMotion.Pause(); }
	bool IsFallen() const { return IsCrashed() || (UsesBalance() && Balance().bFallen); }
	bool IsCrashed() const { return bDynamic && Crash.bCrashed; }
	bool IsSlidingBody() const { return IsCrashed() && Crash.bSupported && !Crash.bSleeping && !Crash.bStranded; }
	float SlidingGrassShare() const { return IsSlidingBody() ? Crash.GrassShare : 0.f; }
	bool IsAirborne() const { return bDynamic && !Crash.bCrashed && !Crash.bStranded; }
	bool IsStranded() const { return bDynamic && Crash.bStranded; }
	bool IsOffRoad() const { return bLeftPavement; }
	bool CanCredit() const { return (!UsesCoupled() || bEligible) && !bDynamic && CountyPose.bValid && !bLeftPavement && !bBlocked; }
	uint32 MotionEpoch=0;
	FString MotionDebug() const;
	struct FImpactEvent { uint32 Serial=0; double NormalMps=0.; bool bScrape=false, bGrass=false; };
	const FImpactEvent& LastImpact() const { return ImpactEvent; }
	FCrashSound CrashSound;
	const FCrashBody& BodyState() const { return Crash; }
	const FBalanceState& Balance() const { return Manual.Balance.State; }
	const FBalanceSettings& BalanceSetup() const { return Manual.Balance.Setup; }
	const FBrakeHistory& BrakeHistory() const { return History; }
	const FWheelState& Wheels() const { return Manual.Wheels; }
	const FWheelSettings& WheelSetup() const { return Manual.WheelSetup; }
	bool IsCutting() const { return bManual ? Shaft().bCut : MT07.IsCutting(); }
	uint32 CutSerial() const { return bManual ? Shaft().CutSerial : MT07.CutSerial; }
	const FManualState& Shaft() const { return Manual.State; }
	const FManualSettings& Setup() const { return Manual.Settings; }
	float AudioVolume() const { return Volume; }
	int32 GetGear() const { return bManual ? Shaft().Gear : bMT07 ? MT07.GetGear() : -1; }
	float GetRpm() const { return bManual ? float(Shaft().Rpm) : bMT07 ? MT07.GetRpm() : 0.f; }
	void Reset(const FTransform& Start);
	void Park(const FTransform& Pose) { if (bManual) Manual.ResetOff(); Reset(Pose); }
	float Advance(float DeltaSeconds, const FRiderCommands& Input, FRiderBuffer* Events,
		FRiderActuators* Actuators=nullptr, FCourseEvaluation* Course=nullptr);
	void ApplyPendingKill(FRiderBuffer& Events)
	{
		if (!Events.KillPending()) return;
		Events.Consume(FPlatformTime::Seconds());
		if (bManual) Manual.Kill();
	}
	FSimulationClock Clock;

	float GetSignedSpeedKmh() const { return Speed * 3.6f; }
	float GetSpeedKmh() const { return FMath::Abs(GetSignedSpeedKmh()); }
	int32 GetDisplaySpeedMph() const { return FMath::RoundToInt(GetSpeedKmh() * RideUnits::MphPerKmh); }
	float GetLeanDegrees() const { return LeanDegrees; }
	float GetAppliedSteer() const { return UsesBalance() ? float(FMath::RadiansToDegrees(Balance().BarRad)/35.) : bMT07 ? Steering.GetTravel() : Commands.Steer; }
	const FRiderCommands& GetCommands() const { return Commands; }
	bool IsBlocked() const { return bBlocked; }
	void EnableGrades() { bGrades = UsesBalance(); }
	FCountyPosition CountyPose;
	bool bCounty = false;
	bool bLeftPavement = false;
	void StopOffRoad()
	{
		Commands = {};
		Speed = LeanDegrees = 0.f;
		MT07.Reset();
		Manual.Recover();
		Steering.Reset();
		bBlocked = true;
	}
	int32 GetDroppedFrames() const { return int32(FMath::Min(Clock.Total.Capped,uint64(MAX_int32))); }
#if WITH_DEV_AUTOMATION_TESTS
	TFunction<void(const UAssistedRide&, TConstArrayView<ERiderEvent>)> ManualRecorder;
#endif

private:
	friend class FRideTuning;
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FLiveVerification;
	friend struct FWorksVerification;
	friend struct FFireTowerVerification;
	friend struct FCrashReview;
	friend struct FRiderReview;
	friend struct FFlintSoundReview;
#endif
	float StepLive(double Dt,TConstArrayView<ERiderEvent> Edges);
	// Presentation observer only. Never participates in force or input calculations.
	FRiderMotion RiderMotion;
	void ResetRiderMotion() { RiderMotion.Reset(); bHasViewAnchor=false; }
	FVector ViewAnchor=FVector::ZeroVector;
	bool bHasViewAnchor=false;
	bool bRiderMotion = true;
	bool bRevisedRider = true;
	void Transfer(const FTransform& Pose,bool Fallen,const TCHAR* Why);
	void RunBody(double Dt,bool bFullStep=true);
	void Strand(const TCHAR* Why);
	void SetEligibility(bool Eligible);
	void RecordImpact(double NormalSpeed,bool Scrape,bool Grass=false);
	bool bDynamic=false,bEligible=false;
	FCrashBody Crash;
	uint32 HeardContacts=0;
	FImpactEvent ImpactEvent;
	double ImpactCooldown=0.;
	const TCHAR* Reason=TEXT("spawn");
	CountySurface::FHit FrontPatch,RearPatch;
	bool bMT07 = true;
	bool bManual = false;
	FManualDrive Manual;
	FBrakeHistory History;
	float Volume = .45f;
	FMT07Drive MT07;
	FAssistedSteering Steering;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.1", ClampMax="12", Units="m/s^2"))
	float DriveAcceleration = 3.6f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.05", ClampMax="0.8"))
	float TaperFraction = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.1", ClampMax="10", Units="m/s^2"))
	float FrontDeceleration = 4.5f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0.1", ClampMax="10", Units="m/s^2"))
	float RearDeceleration = 2.8f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0", ClampMax="3", Units="m/s^2"))
	float CoastDeceleration = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="1", ClampMax="64", Units="m/s"))
	float CruiseSpeed = 14.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="2", ClampMax="30", Units="m"))
	float TurnRadius = 6.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="10", ClampMax="90", Units="deg/s"))
	float MaxYawRate = 48.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="0", ClampMax="25", Units="deg"))
	float MaxLean = 18.f;

	UPROPERTY(EditDefaultsOnly, Category="Assistance", meta=(ClampMin="1", ClampMax="20"))
	float LeanResponsePerSecond = 9.f;

	FRiderCommands Commands;
	float Speed = 0.f;
	float LeanDegrees = 0.f;
	bool bBlocked = false;
	bool bGrades = false;
};

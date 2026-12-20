#include "AssistedRide.h"
#include "CountyContact.h"
#include "FlintScene.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"

UAssistedRide::UAssistedRide()
{
	const auto Flag=[](const TCHAR* Key){ return FParse::Param(FCommandLine::Get(),Key); };
	const bool Legacy=Flag(TEXT("LegacyRide"));
	const bool Bench=Flag(TEXT("EngineBench")) || Flag(TEXT("EngineTest"));
	const bool Drive=Flag(TEXT("ManualRide")), WheelsRequested=Flag(TEXT("WheelRide"));
	const bool BalanceRequested=Flag(TEXT("BalanceRide")), Classic=Flag(TEXT("ClassicDynamics"));
	const bool Road18=Flag(TEXT("Road18"));
#if WITH_DEV_AUTOMATION_TESTS
	bRiderMotion=!Flag(TEXT("OriginalRiderExperience"));
	bRevisedRider=bRiderMotion && !Flag(TEXT("PreviousRiderExperience"));
#endif
	bMT07=!Legacy;
	bManual=bMT07 && Drive && !Bench;
	Manual.bUseWheels=bManual && WheelsRequested;
	Manual.bUseBalance=UsesWheels() && BalanceRequested;
	Manual.bRoadModel=UsesBalance() && County::Enabled() && !Classic;
	Manual.bCoupled=UsesRoadModel() && !Road18;
	if (HasAnyFlags(RF_ClassDefaultObject) && ((Drive && !bManual) || (WheelsRequested && !UsesWheels()) ||
		(BalanceRequested && !UsesBalance()) || (Road18 && !UsesRoadModel()) ||
		(Classic && !(UsesBalance() && County::Enabled()))))
	{
		UE_LOG(LogTemp,Warning,TEXT("Incompatible ride flags. Selected manual=%d wheels=%d balance=%d road=%d coupled=%d"),
			int32(bManual),int32(UsesWheels()),int32(UsesBalance()),int32(UsesRoadModel()),int32(UsesCoupled()));
	}
	if (bManual) Manual.ResetOff();
	if (bMT07)
	{
		DriveAcceleration = 9.f;
		CruiseSpeed = 63.f;
		FrontDeceleration = 6.2f;
		RearDeceleration = 3.2f;
		CoastDeceleration = 0.f;
	}
}

void UAssistedRide::Reset(const FTransform& Start)
{
	Commands = {};
	MT07.Reset();
	Manual.Recover();
	Steering.Reset();
	History = {};
	Speed = LeanDegrees = 0.f;
	Clock.Recover();
	ResetRiderMotion();
	bBlocked = false;
	bLeftPavement = false;
	bDynamic=false;
	Crash={};
	CrashSound.Reset();
	HeardContacts=0;
	FrontPatch={};
	RearPatch={};
	bEligible=false;
	ImpactCooldown=0.;
	ImpactEvent={};
	Reason=TEXT("reset");
	++MotionEpoch;
	if (bCounty)
		CountyPose=FCounty::Get().Locate(Start.GetLocation()*.01-FVector(0,0,.96),Start.GetRotation().GetForwardVector(),{});
	GetOwner()->SetActorTransform(Start, false, nullptr, ETeleportType::TeleportPhysics);
}

float UAssistedRide::Advance(float DeltaSeconds, const FRiderCommands& Input, FRiderBuffer* Events,
	FRiderActuators* Actuators, FCourseEvaluation* Course)
{
	constexpr double Step = FEngineModel::StepSeconds;
	const int32 Count=Clock.Consume(DeltaSeconds);
	if (Clock.Total.Capped==1 && Clock.Total.Consecutive==1)
		UE_LOG(LogTemp,Warning,TEXT("Ride catch-up capped at %d steps (frame %.3f s)"),FSimulationClock::MaxSteps,DeltaSeconds);
	FRiderCommands Sample=Input;
	// A fresh coast/brake sample can be inhibited for drive while the bike
	// still moves. A focus-loss placeholder has no acquisition timestamp.
	bool bObserve=bRiderMotion && (Input.bValid || (Input.Sequence && Input.SampleTimeSeconds>0.));
	if (Count && Events)
	{
		const double Now=FPlatformTime::Seconds();
		if (Actuators && Sample.Sequence && (Now<Sample.SampleTimeSeconds ||
			Now-Sample.SampleTimeSeconds>FRiderBuffer::Timeout))
		{
			Events->Clear(true);
			bObserve=false;
			Sample={};
		}
		Events->Consume(Now);
		if (Events->Awaiting() && Sample.bValid)
		{
			Sample={};
			Sample.FrontBrake=Input.FrontBrake;
			Sample.RearBrake=Input.RearBrake;
		}
	}
	if (!Sample.bValid)
	{
		if (Actuators) Actuators->Reset();
		if (Course) Course->Interrupt();
		Commands={};
		if (bManual && Manual.State.Gear) Manual.State.bNeedClutch=true;
		if (bManual) Manual.State.CrankSteps=0;
	}
	if (!Sample.bSteeringValid) Steering.Reset();
	if (UsesBalance() && (!Sample.bSteeringValid || !Sample.bValid)) Manual.Balance.ClearInput();
	if (!bObserve || DeltaSeconds>.25f) ResetRiderMotion();
	if (!Count) return 0.f;

	AActor* Bike = GetOwner();
	const UBoxComponent* Body = CastChecked<UBoxComponent>(Bike->GetRootComponent());
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(RideSupport), false, Bike);
	const FVector Start = Bike->GetActorLocation();
	if (bHasViewAnchor && !ViewAnchor.Equals(Start,1.)) ResetRiderMotion();
	const bool bSupported = UsesWheels() || GetWorld()->LineTraceTestByChannel(Start,
		Start - FVector(0, 0, Body->GetScaledBoxExtent().Z + 5.), ECC_Visibility, Query);
	const double YawLimit = FMath::DegreesToRadians(double(MaxYawRate));
	float TravelCm = 0.f;
	if (bManual)
	{
		auto& Params = Manual.Settings;
		Params.RiderKg = MT07.RiderKg;
		Params.DriveScale = MT07.DriveScale;
		Params.FrontDecel = FrontDeceleration;
		Params.RearDecel = RearDeceleration;
		Params.CoastDecel = CoastDeceleration;
		Params.AccelerationLimit = DriveAcceleration;
		Params.SpeedLimit = CruiseSpeed;
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Previous=Course ? Bike->GetActorLocation() : FVector::ZeroVector;
		Commands=Actuators ? Actuators->Step(Sample) : Sample;
		Commands.Throttle=Commands.bValid ? FMath::Clamp(Commands.Throttle,0.f,1.f) : 0.f;
		Commands.Steer=Commands.bSteeringValid ? FMath::Clamp(Commands.Steer,-1.f,1.f) : 0.f;
		Commands.FrontBrake=FMath::Clamp(Commands.FrontBrake,0.f,1.f);
		Commands.RearBrake=FMath::Clamp(Commands.RearBrake,0.f,1.f);
		if (bCounty && UsesCoupled())
		{
			const TConstArrayView<ERiderEvent> Edges=Index==0 && Events ?
				TConstArrayView<ERiderEvent>(Events->Last,Events->LastCount) : TConstArrayView<ERiderEvent>();
			if (bDynamic)
			{
				Commands={};
				Commands.LookYaw=Sample.LookYaw;
				Commands.LookPitch=Sample.LookPitch;
			}
			TravelCm+=StepLive(Step,Edges);
			if (bObserve)
			{
				if (IsCrashed() || IsStranded()) ResetRiderMotion();
				else if (!bDynamic) RiderMotion.Step(Step,Speed,Wheels(),Balance(),bRevisedRider);
				if (Index==Count-1)
				{
					ViewAnchor=Bike->GetActorLocation();
					bHasViewAnchor=true;
				}
			}
			if (!bDynamic) History.Record(Commands,LeanDegrees);
#if WITH_DEV_AUTOMATION_TESTS
			if (ManualRecorder) ManualRecorder(*this,Edges);
#endif
			continue;
		}
		const float Braking=Commands.FrontBrake*FrontDeceleration+Commands.RearBrake*RearDeceleration;
		// A held throttle must not re-launch the bike in the small gap left by a blocking sweep.
		// Keep the MT-07 parked at impact until the rider resets.
		if (!bSupported || (bMT07 && bBlocked))
		{
			if (!Index && Events && Events->LastCount && Events->Last[0]==ERiderEvent::Kill) Manual.Kill();
			Speed = 0.f;
			MT07.Reset();
			Manual.Recover();
		}
		else if (bManual)
		{
			if (UsesWheels())
			{
				// Both bridge decks and graded land share the two patch probes.
				Manual.Contact.SlopeSin = bGrades ? Bike->GetActorForwardVector().Z : 0.;
				const FVector Center = Bike->GetActorLocation();
				const FVector Offset = Bike->GetActorForwardVector() * (50. * WheelDynamics::WheelbaseM);
				const auto Supported = [&](const FVector& P)
				{
					return GetWorld()->LineTraceTestByChannel(P - FVector(0,0,70),
						P - FVector(0,0,Body->GetScaledBoxExtent().Z + 5.), ECC_Visibility, Query);
				};
				Manual.Contact.Front = Supported(Center + Offset);
				Manual.Contact.Rear = Supported(Center - Offset);
				if (UsesRoadModel() && bCounty)
				{
					Manual.Contact.Roughness = Manual.WheelSetup.Roughness;
					CountyContact::Sample(CountyPose,Center*.01 - FVector(0,0,.96),
						Bike->GetActorForwardVector(),Manual.Contact);
				}
				if (!UsesBalance()) Manual.Contact.YawDemand = Steering.Step(Commands.Steer, Speed, TurnRadius, YawLimit);
			}
			const TConstArrayView<ERiderEvent> Edges = Index == 0 && Events ?
				TConstArrayView<ERiderEvent>(Events->Last, Events->LastCount) : TConstArrayView<ERiderEvent>();
			Speed = float(Manual.Step(Speed, Commands, Edges));
		}
		else if (bMT07)
		{
			Speed = MT07.Step(Speed, Commands.Throttle, Braking, CoastDeceleration, DriveAcceleration, CruiseSpeed, !Commands.bValid);
		}
		else if (Braking > 0.f || Commands.Throttle <= 0.f)
		{
			Speed = FMath::Max(0.f, Speed - float(Step) * (Braking > 0.f ? Braking : CoastDeceleration));
		}
		else if (Speed > CruiseSpeed)
		{
			// Easing down to a newly lowered setting avoids an instantaneous jump in speed.
			Speed = FMath::Max(CruiseSpeed, Speed - float(Step) * DriveAcceleration);
		}
		else
		{
			const float Taper = FMath::Clamp((CruiseSpeed - Speed) / (TaperFraction * CruiseSpeed), 0.f, 1.f);
			Speed = FMath::Min(CruiseSpeed, Speed + float(Step) * Commands.Throttle * DriveAcceleration * Taper);
		}

		// The cockpit and path use the same completed steering state.
		const double YawRate = UsesWheels() ? Manual.Wheels.YawRate : bMT07
			? Steering.Step(Commands.bSteeringValid ? Commands.Steer : 0.f, Speed, TurnRadius, YawLimit)
			: Commands.Steer * FMath::Min(double(Speed) / TurnRadius, YawLimit);
		const double Yaw = FMath::RadiansToDegrees(Step * YawRate);
		if (Speed != 0.f)
		{
			const FVector From = Bike->GetActorLocation();
			const FRotator Heading = Bike->GetActorRotation();
			FRotator Next(0., Heading.Yaw + Yaw, 0.);
			FVector Delta = FRotator(bGrades ? Heading.Pitch : 0., Heading.Yaw + Yaw * .5, 0.).RotateVector(
				FVector(Speed, UsesBalance() ? Balance().SideMps : 0., 0.)) * (Step * 100.);
			FCountyPosition Proposed;
			if (bCounty)
			{
				Proposed=FCounty::Get().Locate((From+Delta)*.01-FVector(0,0,.96),Next.Vector(),CountyPose);
				if (!Proposed.bValid)
				{
					bLeftPavement=true;
					StopOffRoad();
					Clock.Cancel(Count-Index-1);
					break;
				}
				Delta.Z=Proposed.Z*100.+96.-From.Z;
				Next.Pitch=FMath::RadiansToDegrees(FMath::Atan(Proposed.Grade));
			}
			else if (bGrades)
			{
				const auto& Route=FFlintRoute::Get();
				const auto Point=Route.Nearest((From+Delta)*.01);
				Delta.Z=Point.P.Z*100.+96.-From.Z;
				Next.Pitch=FMath::RadiansToDegrees(FMath::Atan(Route.Grade(Point.D)*Point.T.Dot(Next.Vector())));
			}
			// A sweep alone doesn't cover the final rotation at the corners of the box.
			bBlocked = Yaw != 0. && GetWorld()->OverlapBlockingTestByProfile(From + Delta, Next.Quaternion(),
				Body->GetCollisionProfileName(), Body->GetCollisionShape(), Query);
			if (!bBlocked)
			{
				FHitResult Hit;
				Bike->SetActorLocationAndRotation(From + Delta, Next, true, &Hit);
				bBlocked = Hit.bBlockingHit;
				if (bCounty && !bBlocked) CountyPose=Proposed;
				TravelCm += FVector::Dist2D(From, Bike->GetActorLocation());
			}
			if (bBlocked)
			{
				Speed = 0.f;
				MT07.Reset();
				Manual.Recover();
			}
		}
		if (Course) Course->Step(Previous,Bike->GetActorLocation(),Speed,Commands.bValid && bSupported &&
			!bBlocked && !IsFallen() && (!UsesWheels() || Manual.Contact.Front || Manual.Contact.Rear));
		if (UsesBalance())
		{
			LeanDegrees = float(FMath::RadiansToDegrees(Balance().RollRad));
			if (!bBlocked && !IsFallen()) History.Record(Commands,LeanDegrees);
		}
#if WITH_DEV_AUTOMATION_TESTS
		if (ManualRecorder && bManual)
		{
			const int32 Num = Index == 0 && Events ? Events->LastCount : 0;
			ManualRecorder(*this, TConstArrayView<ERiderEvent>(Num ? Events->Last : nullptr, Num));
		}
#endif
		if (UsesBalance()) continue;
		const float Target = FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan(Speed * YawRate / 9.81))), -MaxLean, MaxLean);
		LeanDegrees = FMath::FInterpTo(LeanDegrees, Target, float(Step), LeanResponsePerSecond);
	}
	return TravelCm;
}

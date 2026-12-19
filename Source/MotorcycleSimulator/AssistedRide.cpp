#include "AssistedRide.h"
#include "CountyContact.h"
#include "FlintScene.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"

UAssistedRide::UAssistedRide()
{
	bMT07 = !FParse::Param(FCommandLine::Get(), TEXT("LegacyRide"));
	bManual = bMT07 && FParse::Param(FCommandLine::Get(), TEXT("ManualRide")) &&
		!FParse::Param(FCommandLine::Get(), TEXT("EngineBench"));
	Manual.bUseWheels = bManual && FParse::Param(FCommandLine::Get(), TEXT("WheelRide"));
	Manual.bUseBalance = UsesWheels() && FParse::Param(FCommandLine::Get(), TEXT("BalanceRide"));
	Manual.bRoadModel = UsesBalance() && County::Enabled() && !FParse::Param(FCommandLine::Get(), TEXT("ClassicDynamics"));
	Manual.bCoupled = UsesRoadModel() && !FParse::Param(FCommandLine::Get(), TEXT("Road18"));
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
	Remainder = 0.;
	bBlocked = false;
	bLeftPavement = false;
	if (bCounty)
		CountyPose=FCounty::Get().Locate(Start.GetLocation()*.01-FVector(0,0,.96),Start.GetRotation().GetForwardVector(),{});
	GetOwner()->SetActorTransform(Start, false, nullptr, ETeleportType::TeleportPhysics);
}

float UAssistedRide::Advance(float DeltaSeconds, const FRiderCommands& Input, FRiderBuffer* Events)
{
	constexpr double Step = FEngineModel::StepSeconds;
	constexpr int32 MaxSteps = 8;
	Commands = Input;
	Commands.Throttle = Input.bValid ? FMath::Clamp(Input.Throttle, 0.f, 1.f) : 0.f;
	Commands.FrontBrake = FMath::Clamp(Input.FrontBrake, 0.f, 1.f);
	Commands.RearBrake = FMath::Clamp(Input.RearBrake, 0.f, 1.f);
	Commands.Steer = FMath::Clamp(Input.Steer, -1.f, 1.f);
	if (!Input.bSteeringValid) Steering.Reset();
	if (UsesBalance() && (!Input.bSteeringValid || !Input.bValid)) Manual.Balance.ClearInput();
	Remainder += DeltaSeconds;
	const int32 Requested = FMath::FloorToInt(Remainder / Step);
	Remainder -= Requested * Step;
	if (Requested > MaxSteps && ++DroppedFrames == 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("Ride catch-up capped at %d steps (frame %.3f s)"), MaxSteps, DeltaSeconds);
	}

	AActor* Bike = GetOwner();
	const UBoxComponent* Body = CastChecked<UBoxComponent>(Bike->GetRootComponent());
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(RideSupport), false, Bike);
	const FVector Start = Bike->GetActorLocation();
	const bool bSupported = UsesWheels() || GetWorld()->LineTraceTestByChannel(Start,
		Start - FVector(0, 0, Body->GetScaledBoxExtent().Z + 5.), ECC_Visibility, Query);
	const float Braking = Commands.FrontBrake * FrontDeceleration + Commands.RearBrake * RearDeceleration;
	const double YawLimit = FMath::DegreesToRadians(double(MaxYawRate));
	float TravelCm = 0.f;
	if (bManual)
	{
		// Even a zero-step frame must remember that control was lost.
		if (!Commands.bValid && Manual.State.Gear) Manual.State.bNeedClutch = true;
		auto& Params = Manual.Settings;
		Params.RiderKg = MT07.RiderKg;
		Params.DriveScale = MT07.DriveScale;
		Params.FrontDecel = FrontDeceleration;
		Params.RearDecel = RearDeceleration;
		Params.CoastDecel = CoastDeceleration;
		Params.AccelerationLimit = DriveAcceleration;
		Params.SpeedLimit = CruiseSpeed;
	}

	for (int32 Index = 0; Index < FMath::Min(Requested, MaxSteps); ++Index)
	{
		if (Index == 0 && Events)
		{
			Events->Consume(FPlatformTime::Seconds());
			if (Events->Awaiting() && Commands.bValid)
			{
				Commands = {};
				Steering.Reset();
			}
		}
		// A held throttle must not re-launch the bike in the small gap left by a blocking sweep.
		// Keep the MT-07 parked at impact until the rider resets.
		if (!bSupported || (bMT07 && bBlocked))
		{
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

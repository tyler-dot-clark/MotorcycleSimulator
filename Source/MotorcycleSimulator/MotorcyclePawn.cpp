#include "MotorcyclePawn.h"

#include "AssistedRide.h"
#include "BikeVisuals.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "EngineBench.h"
#include "Engine/World.h"
#include "RiderController.h"

namespace
{
	constexpr float OriginHeight = 96.f; // cm above flat pavement
}

AMotorcyclePawn::AMotorcyclePawn()
{
	PrimaryActorTick.bCanEverTick = true;
	auto* Body = CreateDefaultSubobject<UBoxComponent>(TEXT("UprightBody"));
	SetRootComponent(Body);
	Body->InitBoxExtent(FVector(101, 37, OriginHeight - 2));
	Body->SetCollisionProfileName(TEXT("Pawn"));
	Body->SetGenerateOverlapEvents(false);
	Ride = CreateDefaultSubobject<UAssistedRide>(TEXT("AssistedRide"));
	Bike = CreateDefaultSubobject<UBikeVisuals>(TEXT("Standard"));
	Bike->SetupAttachment(Body);
	Bike->SetRelativeLocation(FVector(0, 0, -OriginHeight));
	Helmet = CreateDefaultSubobject<UCameraComponent>(TEXT("Helmet"));
	Helmet->SetupAttachment(Body);
	Helmet->bUsePawnControlRotation = false;
}

void AMotorcyclePawn::BeginPlay()
{
	Super::BeginPlay();
	Start = GetActorTransform();
#if WITH_DEV_AUTOMATION_TESTS
	if (GetWorld()->WorldType == EWorldType::Game && FNeutralBench::Requested())
	{
		Bench = MakeShared<FNeutralBench>();
	}
#endif
	PreviewTuning();
	UE_LOG(LogTemp, Display, TEXT("Ride ready at %s. %s. Assisted balance, helmet %.0f cm, %.0f deg FOV"),
		*Start.GetLocation().ToString(), Ride->IsMT07() ? TEXT("MT-07") : TEXT("Legacy"), EyeHeight, HorizontalFOV);
}

void AMotorcyclePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ARiderController* Rider = Cast<ARiderController>(GetController());
	if (Rider) Rider->TickControls();
	if (Rider && (Rider->IsTuningOpen() || Rider->IsBenchOpen())) return;
	const FRiderCommands Input = Rider ? Rider->SampleCommands(DeltaSeconds) : FRiderCommands{};
	if (Input.bReset)
	{
		Rider->RequireNeutral();
#if WITH_DEV_AUTOMATION_TESTS
		if (Bench) *Bench = FNeutralBench{};
#endif
		Ride->Reset(Start);
		HeadYaw = HeadPitch = StopTimer = 0.f;
		Stage = ECourseStage::RightGate;
		++ResetCount;
		ViewIndex = 0;
		UpdateView(0.f, 0.f);
		return;
	}
#if WITH_DEV_AUTOMATION_TESTS
	if (Bench)
	{
		// Reuse the normalized rear brake as a bench load. Never feed throttle into assisted motion.
		const int32 Count = Bench->Clock.Consume(DeltaSeconds);
		if (Count && Rider) Rider->Events.Consume(FPlatformTime::Seconds());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (!Bench->Engine.Step(Input.Throttle, 2. * Input.RearBrake))
			{
				Bench->Engine.Reset();
				if (Rider) Rider->RequireNeutral();
				break;
			}
		}
		UpdateView(DeltaSeconds, 0.f);
		return;
	}
#endif
	const FVector Previous = GetActorLocation();
	const float TravelCm = Ride->Advance(DeltaSeconds, Input, Rider ? &Rider->Events : nullptr);
	UpdateCourse(Previous, DeltaSeconds);
	UpdateView(DeltaSeconds, TravelCm);
}

void AMotorcyclePawn::UpdateCourse(const FVector& Previous, float DeltaSeconds)
{
	const FVector Here = GetActorLocation();
	if (Stage == ECourseStage::RightGate && Previous.Y < 0 && Here.Y >= 0 && FMath::Abs(Here.X - 2200) <= 200)
	{
		Stage = ECourseStage::LeftGate;
	}
	else if (Stage == ECourseStage::LeftGate && Previous.X < 3400 && Here.X >= 3400 && FMath::Abs(Here.Y - 1200) <= 200)
	{
		Stage = ECourseStage::StopBox;
	}
	if (Stage == ECourseStage::StopBox)
	{
		StopTimer = Ride->GetSpeedKmh() < 0.72f ? StopTimer + DeltaSeconds : 0.f;
		if (StopTimer >= 0.5f)
		{
			const bool bInside = FMath::Abs(Here.X - 4400) <= 300 && FMath::Abs(Here.Y - 1200) <= 200;
			Stage = bInside ? ECourseStage::Hit : ECourseStage::Miss;
		}
	}
}

void AMotorcyclePawn::PreviewTuning()
{
	Helmet->SetFieldOfView(HorizontalFOV);
	UpdateView(0.f, 0.f);
}

void AMotorcyclePawn::CycleView()
{
	ViewIndex = (ViewIndex + 1) % 4;
	UpdateView(0.f, 0.f);
}

void AMotorcyclePawn::UpdateView(float DeltaSeconds, float TravelCm)
{
	const auto& Controls = Ride->GetCommands();
	const float Roll = Ride->GetLeanDegrees();
	int32 Rpm = FMath::RoundToInt(Ride->GetRpm());
	int32 Gear = Ride->GetGear();
#if WITH_DEV_AUTOMATION_TESTS
	if (Bench)
	{
		Rpm = FMath::RoundToInt(Bench->Engine.Read().Rpm);
		Gear = 0;
	}
#endif
	Bike->UpdatePose(Roll, BarAngle * Ride->GetAppliedSteer(), TravelCm, Ride->GetDisplaySpeedMph(), Rpm, Gear);
	if (ViewIndex)
	{
		// Cosmetic inspection angles, relative to the upright collision body.
		static const FVector Eyes[] = {{125, 275, 18}, {265, -165, 17}, {-260, 195, 35}};
		const FVector Eye = Eyes[ViewIndex - 1];
		Helmet->SetFieldOfView(58.f);
		Helmet->SetRelativeLocationAndRotation(Eye, (FVector(0, 0, -32) - Eye).Rotation());
		return;
	}
	Helmet->SetFieldOfView(HorizontalFOV);
	HeadYaw = FMath::FInterpTo(HeadYaw, LookYawLimit * Controls.LookYaw, DeltaSeconds, LookResponse);
	HeadPitch = FMath::FInterpTo(HeadPitch, LookPitchLimit * Controls.LookPitch, DeltaSeconds, LookResponse);
	const double Angle = FMath::DegreesToRadians(double(Roll));
	const double Offset = EyeHeight - 30.;
	Helmet->SetRelativeLocationAndRotation(
		FVector(EyeForward, Offset * FMath::Sin(Angle), 30. + Offset * FMath::Cos(Angle) - OriginHeight),
		FRotator(ViewPitch + HeadPitch, HeadYaw, Roll * RollFraction));
}

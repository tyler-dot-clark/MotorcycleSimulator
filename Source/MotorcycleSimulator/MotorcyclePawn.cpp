#include "MotorcyclePawn.h"
#include "Waterfront.h"
#include "CountyClock.h"
#include "CountyLoading.h"
#include "Engine/GameViewportClient.h"

#include "AssistedRide.h"
#include "BikeVisuals.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "CountyDestinations.h"
#include "CountyGraphics.h"
#include "MotorWorks.h"
#include "EngineBench.h"
#include "EngineVoice.h"
#include "FireTower.h"
#include "RideSupport.h"
#include "Saddle.h"
#include "WheelDynamics.h"
#include "FlintEnvironment.h"
#include "Engine/World.h"
#include "FlintScene.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR
#include "MaterialShared.h"
#include "ShaderCore.h"
#endif
#include "RiderController.h"
#include "PlayerExperience.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && WITH_DEV_AUTOMATION_TESTS
#include "P021Park.inl"
#endif

namespace
{
	constexpr float OriginHeight = 96.f; // cm above flat pavement

#if WITH_EDITOR
	// In -game the editor can defer these shaders until the first draw, then
	// substitute a dark default border. Queue only this material, never wait.
	bool PreparePeriphery(UMaterialInterface& Material)
	{
		if (!FApp::CanEverRender()) return true;
		auto* Resource=Material.GetMaterialResource(GMaxRHIShaderPlatform);
		if (!Resource) return false;
		if (Resource->IsGameThreadShaderMapComplete()) return true;
		// UE deduplicates requests at the same priority for this shader map.
		Resource->SubmitCompileJobs_GameThread(EShaderCompileJobPriority::High);
		return false;
	}
#endif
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
	Voice = CreateDefaultSubobject<UEngineVoice>(TEXT("EngineVoice"));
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
	bFlint = GetWorld()->GetMapName().EndsWith(TEXT("FlintBend"));
	bCounty=bFlint && County::Enabled();
	if (bCounty)
	{
		if (FireTower::Enabled())
		{
			if (!FireTower::Ready())
			{
				// The load error has requested exit. Never fall back to Valley Store.
				SetActorTickEnabled(false);
				return;
			}
			CountyStop=FireTower::Edge();
			Start=SafePose=FireTower::Start();
			if (FireTower::M5() || Saddle::IsNetwork())
				SafeTowerLane=FireTower::Locate(Start.GetLocation()*.01,Start.GetRotation().GetForwardVector(),{},true);
		}
		else Start=SafePose=FCounty::Get().Spawn(0,25.);
		Ride->bCounty=true;
		Ride->EnableGrades();
		// Preview only on initial entry. Home and safe recovery remain on FC-0063.
		FTransform Initial=Start;
		Waterfront::ReviewPose(Initial);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && WITH_DEV_AUTOMATION_TESTS
		if (Saddle::Performance02()) P021Park::Setup(*this,Helmet,Initial);
#endif
		Ride->Reset(Initial);
	}
	else if (bFlint && FFlintRoute::Get().bValley)
	{
		Start = FFlintRoute::Get().Spawn(0.);
		Ride->EnableGrades();
		Ride->Reset(Start);
	}
#if WITH_DEV_AUTOMATION_TESTS
	bForcePeriphery=FParse::Param(FCommandLine::Get(),TEXT("RiderPeriphery"));
#endif
	if (bCounty && Ride->UsesRevisedRider() && !IsRunningDedicatedServer())
	{
		if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_RiderPeriphery.M_RiderPeriphery")))
		{
#if WITH_EDITOR
			const double Started=FPlatformTime::Seconds();
			const bool bReady=PreparePeriphery(*Material);
			UE_LOG(LogTemp,Display,TEXT("Rider periphery prepare material=%s alreadyReady=%d submitMs=%.2f"),
				*Material->GetPathName(),int32(bReady),1000.*(FPlatformTime::Seconds()-Started));
#endif
			PeripheralMaterial=UMaterialInstanceDynamic::Create(Material,this);
		}
	}
#if WITH_DEV_AUTOMATION_TESTS
	if (GetWorld()->WorldType == EWorldType::Game && FNeutralBench::Requested())
	{
		Bench = MakeShared<FNeutralBench>();
	}
#endif
	PreviewTuning();
	if (bCounty && GetWorld()->WorldType==EWorldType::Game && FPlayerExperience::WantsCockpitLoading())
	{
		if (auto* Client=GetWorld()->GetGameViewport()) CockpitLoading=MakeShared<FCockpitLoading>(*Client);
	}
	UE_LOG(LogTemp, Display, TEXT("Ride ready at %s. %s. %s, helmet %.0f cm, %.0f deg FOV"),
		*Start.GetLocation().ToString(), Ride->IsManual() ? TEXT("MT-07 manual") : Ride->IsMT07() ? TEXT("MT-07") : TEXT("Legacy"),
		Ride->UsesBalance() ? TEXT("Dynamic balance") : TEXT("Assisted balance"), EyeHeight, HorizontalFOV);
}

void AMotorcyclePawn::EndPlay(const EEndPlayReason::Type Reason)
{
	CockpitLoading.Reset();
	Environment.Reset();
	UE_LOG(LogTemp,Display,TEXT("Timing20 pawn activeWallSec=%.6f maxWallMs=%.3f"),ActiveWallSeconds,MaxWallFrame*1000.);
#if WITH_DEV_AUTOMATION_TESTS
	if (Bench) Bench->Clock.Report(TEXT("Neutral"));
	else
#endif
		Ride->Clock.Report(TEXT("Ride"));
	Super::EndPlay(Reason);
}

int32 AMotorcyclePawn::VoiceCallbacks() const { return Voice->RenderCount(); }

void AMotorcyclePawn::UpdateEnvironment(bool bHardMute)
{
	if (!bCounty || !GetWorld()->AllowAudioPlayback()) return;
	const auto* Rider=Cast<ARiderController>(GetController());
	if (!Rider || !Rider->Experience) return;
#if WITH_DEV_AUTOMATION_TESTS
	if (FParse::Param(FCommandLine::Get(),TEXT("SoundBefore"))) return;
#endif
	const auto& E=*Rider->Experience;
	if (!Environment) Environment=MakeShared<FFlintEnvironment>();
	Environment->Update(*this,E.Settings.Master*E.Settings.Environment,E.WorldAudible(),bHardMute,
		E.Settings.EnvironmentMix,E.EnvironmentPreviewRow());
}

void AMotorcyclePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ARiderController* Rider = Cast<ARiderController>(GetController());
	if (CockpitLoading)
	{
		// Keep the world drawing and streaming at the spawn. Do not simulate a hidden departure.
		bool bSceneReady=true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::IsNetwork())
			bSceneReady=Saddle::PinCells(GetActorLocation()*.01,SafePose.GetLocation()*.01) && Saddle::ExpansionSettled();
		else if (FireTower::Streaming())
			bSceneReady=FireTower::AdvanceStream(GetActorLocation()*.01,FVector::ZeroVector,Ride->CountyPose.D,nullptr);
#endif
		if (!CockpitLoading->Finished(bSceneReady && Rider,Bike->RearViewStarted()))
		{
			Ride->Clock.Pause();
			UpdateView(0.f,0.f);
			return;
		}
		// Sample the neutral gate on this first visible tick, before drawing the HUD.
		CockpitLoading.Reset();
		if (Rider) Rider->RequireNeutral();
	}
	if (Rider) Rider->TickControls();
	if (Rider && (Rider->SuspendForFocus() || Rider->IsTuningOpen() || Rider->IsBenchOpen() || Rider->IsMapOpen() || Rider->IsGraphicsOpen() ||
		(Rider->Experience && Rider->Experience->IsOpen())))
	{
		Ride->ApplyPendingKill(Rider->Events);
		UpdatePeriphery(0.f);
		LastActiveTick=0.;
		Ride->Clock.Pause();
		Ride->PauseRiderMotion();
#if WITH_DEV_AUTOMATION_TESTS
		if (Bench) Bench->Clock.Pause();
#endif
		const auto* E=Rider->Experience.Get();
		bool bMenu=E && E->Enabled() && E->IsOpen() && !E->IsTitle();
#if WITH_DEV_AUTOMATION_TESTS
		bMenu &= !FParse::Param(FCommandLine::Get(),TEXT("SoundBefore"));
#endif
		if (bMenu)
			Voice->HoldForMenu(Ride->IsManual() ? EngineVoice::PhaseOf(Ride->Shaft()) : EVoicePhase::Running,
				Ride->AudioVolume()*E->Settings.Master*E->Settings.Motor,uint32(ResetCount));
		else Voice->UpdateVoice(0.f, 0.f, 0.f, EVoicePhase::Paused, 0.f,false,0,0,0.f,0.f,uint32(ResetCount));
		UpdateEnvironment(!bMenu);
		return;
	}
	// Independent monotonic, unscaled measurement. Fixed-rate tests deliberately
	// deliver game delta that need not match the host's tick intervals.
	const double Now=FPlatformTime::Seconds();
	if (LastActiveTick>0.)
	{
		ActiveWallSeconds+=Now-LastActiveTick;
		MaxWallFrame=FMath::Max(MaxWallFrame,Now-LastActiveTick);
	}
	LastActiveTick=Now;
	FRiderCommands Input = Rider ? Rider->SampleCommands(DeltaSeconds) : FRiderCommands{};
#if WITH_DEV_AUTOMATION_TESTS
	if (RoadTestInput && Input.bValid)
	{
		Input.Throttle = float(RoadTestInput->X);
		Input.Steer = float(RoadTestInput->Y);
	}
#endif
	const bool bTravel=HasPendingTravel();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	if (Saddle::IsNetwork())
	{
		const bool Home=PendingStation!=INDEX_NONE;
		const auto& Pose=Home ? Start : SafePose;
		const FVector Target=Pose.GetLocation()*.01;
		const FVector Approach=Ride->IsCrashed() ? Ride->BodyState().Velocity :
            GetActorForwardVector()*(Ride->GetSignedSpeedKmh()/3.6);
        bool bLive=Saddle::PinCells(GetActorLocation()*.01,SafePose.GetLocation()*.01,Home ? &Target : nullptr,Approach);
		const bool bReset=Rider && (Input.bReset || bRecover || Home);
        // An unreadable neighbouring cell must not lock out an explicit
        // return to the permanent start. Keep the exact recovery tests below.
        if (!bLive && Home && bReset && Saddle::Expansion02() && Saddle::Generation(Saddle::Cell(Target)))
            bLive=true;
		if (bLive && bReset && !Home && OvalSense)
        {
            bLive=ResolveClay();
        }
        else if (bLive && bReset)
        {
			const auto Restored=FireTower::Locate(Target,Pose.GetRotation().GetForwardVector(),{},true);
			const int32 Expected=Home ? FireTower::Edge() : SafeTowerLane.Edge;
			const int32 Sign=Home ? FireTower::Direction() : SafeTowerLane.Direction;
			FTransform Valid;
			bLive=Restored.bValid && Restored.Edge==Expected && Restored.Direction==Sign &&
				FireTower::RecoveryTarget(Restored,Valid) && Valid.GetLocation().Equals(Pose.GetLocation(),15.) &&
				TowerClear(Pose);
			if (bLive) SafeTowerLane=Restored;
		}
		if (!bLive)
		{
			bRecover|=bReset;
			if (Rider) Ride->ApplyPendingKill(Rider->Events);
			Ride->Clock.Pause();
			LastActiveTick=0.;
			return;
		}
	}
	if (FireTower::Streaming())
	{
		// Scripted tests that reposition the rider drive the planner explicitly.
		static const bool bAutomation=FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
		static const bool bDrive=FParse::Param(FCommandLine::Get(),TEXT("FireTowerM3Drive")) ||
			FParse::Param(FCommandLine::Get(),TEXT("FireTowerM5Drive")) ||
			FParse::Param(FCommandLine::Get(),TEXT("FireTowerM5Pace"));
		if (!bAutomation || bDrive || FireTower::FaultGate())
		{
			const bool bReset=Rider && (Input.bReset || bRecover || PendingStation!=INDEX_NONE);
			const FVector Target=(PendingStation!=INDEX_NONE ? Start:SafePose).GetLocation()*.01;
			const FVector Velocity=Ride->IsCrashed() ? Ride->BodyState().Velocity :
				GetActorForwardVector()*(Ride->GetSignedSpeedKmh()/3.6);
			bool bLive=FireTower::AdvanceStream(GetActorLocation()*.01,Velocity,Ride->CountyPose.D,bReset ? &Target:nullptr);
			if (bLive && bReset && FireTower::M5())
			{
				const auto& Pose=PendingStation!=INDEX_NONE ? Start:SafePose;
				const auto Restored=FireTower::Locate(Target,Pose.GetRotation().GetForwardVector(),{},true);
				const int32 Expected=PendingStation!=INDEX_NONE ? FireTower::Edge():SafeTowerLane.Edge;
				const int32 Sign=PendingStation!=INDEX_NONE ? FireTower::Direction():SafeTowerLane.Direction;
				FTransform Valid;
				bLive=Restored.bValid && Restored.Edge==Expected && Restored.Direction==Sign &&
					FireTower::RecoveryTarget(Restored,Valid) &&
					Valid.GetLocation().Equals(Pose.GetLocation(),15.) && TowerClear(Pose);
				if (bLive)
				{
					SafeTowerLane=Restored;
					UE_LOG(LogTemp,Display,TEXT("M5Recovery edge=%d s=%.3f dir=%d gen=%d"),Expected,Restored.D,Sign,Restored.SurfaceGeneration);
				}
			}
			if (!bLive)
			{
				// Preserve the old pose and latched recovery, never accumulate missed physics.
				bRecover|=bReset;
				if (Rider) Ride->ApplyPendingKill(Rider->Events);
				Ride->Clock.Pause();
				LastActiveTick=0.;
				return;
			}
		}
	}
#endif
	if (bCounty && Rider && !bTravel) CountyClock::Advance(GetWorld(),DeltaSeconds);
	if (Rider && (Input.bReset || bRecover || PendingStation!=INDEX_NONE || bTravel))
	{
		bRecover=false;
		Ride->ApplyPendingKill(Rider->Events);
		Rider->RequireNeutral();
#if WITH_DEV_AUTOMATION_TESTS
		if (Bench) { Bench->Clock.Recover(); Bench->Engine.Reset(); }
#endif
		FTransform Restart = Start;
		if (bCounty)
		{
			if (FireTower::Enabled())
			{
				// Home uses the selected end. Ordinary recovery retains the last safe lane.
				if (PendingStation!=INDEX_NONE) { SafePose=Start; OvalSense=0; }
				PendingTravelEdge=PendingStation=INDEX_NONE;
			}
			else if (bTravel)
			{
				CountyStop=PendingTravelEdge;
				PendingTravelEdge=PendingStation=INDEX_NONE;
				SafePose=PendingTravelPose;
			}
			else if (PendingStation!=INDEX_NONE)
			{
				CountyStop=PendingStation;
				PendingStation=INDEX_NONE;
				const auto& Graph=FCounty::Get();
				SafePose=Graph.Spawn(CountyStop,25.);
			}
			else if (AtMotorWorks() || bWorksRecovery)
			{
				// Do not return a rider who entered by road to the far side of the gate.
				// Prefer the workshop apron, then the remaining safe poses if obstructed.
				bool bClear=false;
				for (int32 N=0;N<Works::StartCount && !bClear;++N)
					bClear=ResolveWorksStart(*this,N,SafePose);
				if (!bClear) return;
			}
			bWorksRecovery=!FireTower::Enabled() && Works::Paved(SafePose.GetLocation()*.01);
			if (bWorksRecovery)
				UE_LOG(LogTemp,Display,TEXT("Motor Works reset pose cm=%s yaw=%.2f"),*SafePose.GetLocation().ToString(),SafePose.Rotator().Yaw);
			bOffRoute=false;
			Restart=SafePose;
		}
		else if (bFlint)
		{
			const auto& Route = FFlintRoute::Get();
			if (PendingStation != INDEX_NONE)
			{
				Progress = Route.Stations[PendingStation];
				NextSector = PendingStation==0 ? 1 : INDEX_NONE;
				Completed = 0;
				PendingStation = INDEX_NONE;
			}
			bOffRoute = false;
			Restart = Route.Spawn(Progress);
		}
		// A regular recovery retries a stall at idle. Travel must instead
		// require a fresh start after a stall. Normal Reset retains a kill.
		if (bTravel && Ride->IsManual() && Ride->Shaft().bStalled) Ride->Park(Restart);
		else Ride->Reset(Restart);
		HeadYaw = HeadPitch = RearBlend = 0.f;
		Course.Reset();
		++ResetCount;
		if (bTravel && Rider->Experience) Rider->Experience->TravelApplied();
		UpdateEnvironment();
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
			const auto Command=Rider ? Rider->Actuators.Step(Input) : FRiderCommands{};
			if (!Bench->Engine.Step(Command.Throttle, 2. * Command.RearBrake))
			{
				Bench->Clock.Cancel(Count-Index);
				Bench->Engine.Reset();
				if (Rider) Rider->RequireNeutral();
				break;
			}
		}
		UpdateView(DeltaSeconds, 0.f);
		return;
	}
#endif
	const bool bLegacyStop=bOffRoute && !(bCounty && Ride->UsesCoupled());
	if (bLegacyStop && Rider) Ride->ApplyPendingKill(Rider->Events);
	const float TravelCm = bLegacyStop ? 0.f : Ride->Advance(DeltaSeconds, Input, Rider ? &Rider->Events : nullptr,
		Rider ? &Rider->Actuators : nullptr,bFlint ? nullptr : &Course);
	if (bCounty)
	{
		bOffRoute=Ride->bLeftPavement;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (FireTower::Streaming() && Ride->Wheels().Front.bContact && Ride->Wheels().Rear.bContact)
			FireTower::UseTires(GetActorLocation()*.01,GetActorForwardVector(),Ride->CountyPose.D);
#endif
		TrackRecovery();
	}
	else if (bFlint) UpdateRoad();
	UpdateView(DeltaSeconds, TravelCm);
	UpdateEnvironment();
}

const FCountyPosition& AMotorcyclePawn::CountyPosition() const { return Ride->CountyPose; }

bool AMotorcyclePawn::AtMotorWorks() const
{
	return bCounty && !FireTower::Enabled() && Works::Inside(GetActorLocation()*.01);
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "HalfMoonRecovery.inl"
#endif

bool AMotorcyclePawn::TowerClear(const FTransform& Candidate,bool Clay) const
{
	const FVector Forward=Candidate.GetRotation().GetForwardVector();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TowerLanding),true,this);
	for (const double Side:{-.5,.5})
	{
		const FVector Patch=Candidate.GetLocation()*.01-FVector(0.,0.,.96)+Forward*(Side*WheelDynamics::WheelbaseM);
		const auto Expected=FireTower::Probe(Patch,Forward,{});
		if (!Expected.bValid) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Clay)
        {
            double Z=0.;
            if (!HalfMoonRecovery::OnClay(Patch,Forward,Z) || FMath::Abs(Patch.Z-Z)>.08) return false;
        }
        else
#endif
        if (!Expected.Road.Recovery || Expected.Road.SurfaceGeneration<=0) return false;
		FHitResult Hit;
		const FVector Up(0.,0.,35.);
		if (!GetWorld()->LineTraceSingleByChannel(Hit,Patch*100.+Up,Patch*100.-Up,ECC_Visibility,Params) ||
			FMath::Abs(Hit.ImpactPoint.Z-Expected.Z*100.)>1.) return false;
	}
	const auto* Box=CastChecked<UBoxComponent>(GetRootComponent());
	return !GetWorld()->OverlapBlockingTestByChannel(Candidate.GetLocation(),Candidate.GetRotation(),ECC_Pawn,
		Box->GetCollisionShape(),FCollisionQueryParams(SCENE_QUERY_STAT(TowerClearance),false,this));
}

void AMotorcyclePawn::TrackRecovery()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Open=FParse::Param(FCommandLine::Get(),TEXT("Valley02"));
    if (Open && Saddle::IsNetwork() && RememberClay()) return;
#endif
	const auto& Here=Ride->CountyPose;
	if (Here.bWorks)
	{
		// A recovery request resolves and checks the selected start at the
		// moment of use. Keep this flag through slides and verge excursions.
		bWorksRecovery=true;
		return;
	}
	if (!Here.bValid || Here.Node!=INDEX_NONE || (Here.bLot && !bWorksRecovery) ||
		Ride->IsBlocked() || Ride->IsFallen() || (Ride->UsesCoupled() &&
		(!Ride->CanCredit() || !Ride->Wheels().Front.bContact || !Ride->Wheels().Rear.bContact))) return;
	FTransform Candidate;
	if (FireTower::M5() || Saddle::IsNetwork())
	{
		if (Saddle::IsNetwork())
		{
			// The centre can enter an exit lane a half-wheelbase before
			// the trailing tire. Hold the approach until both tires agree.
			const FVector F=GetActorForwardVector();
			for (double Side:{-.5,.5})
			{
				const FVector P=GetActorLocation()*.01+F*(Side*WheelDynamics::WheelbaseM);
				const auto Tire=FireTower::Locate(P,F,Here,true);
				if (!Tire.Recovery || Tire.Edge!=Here.Edge || Tire.Direction!=Here.Direction) return;
			}
		}
		if (Ride->IsCrashed() || !FireTower::RecoveryTarget(Here,Candidate) || !TowerClear(Candidate)) return;
		SafePose=Candidate;
		SafeTowerLane=FireTower::Locate(Candidate.GetLocation()*.01,Candidate.GetRotation().GetForwardVector(),{},true);
		return;
	}
	if (FireTower::Enabled())
	{
		if (Here.Edge!=CountyStop || !FireTower::Spawn(Here.D,Here.Direction,Candidate)) return;
	}
	else Candidate=FCounty::Get().Spawn(Here.Edge,Here.D,Here.Direction);
	const auto* RootBox=CastChecked<UBoxComponent>(GetRootComponent());
	if (!GetWorld()->OverlapBlockingTestByChannel(Candidate.GetLocation(),Candidate.GetRotation(),ECC_Pawn,
		RootBox->GetCollisionShape(),FCollisionQueryParams(SCENE_QUERY_STAT(RecoveryPose),false,this)))
	{
		SafePose=Candidate;
		bWorksRecovery=false;
	}
}

bool AMotorcyclePawn::RequestTravel(const FString& Id)
{
	if (!bCounty || FireTower::Enabled() || !Cast<ARiderController>(GetController()) || HasPendingTravel()) return false;
	// The atlas commits only on confirmation. Leave all state alone on failure.
	if (!ResolveCountyTravel(*this,Id,PendingTravelPose,PendingTravelEdge)) return false;
	PendingStation=INDEX_NONE;
	bRecover=false;
	return true;
}

void AMotorcyclePawn::RequestStation(bool bHome)
{
	if (!bFlint) return;
	if (FireTower::Enabled())
	{
		if (bHome && bCounty) PendingStation=CountyStop;
		return;
	}
	if (bCounty)
	{
		PendingStation=bHome ? 0 : (CountyStop+1)%FCounty::Get().Edges.Num();
		return;
	}
	const auto& Route = FFlintRoute::Get();
	PendingStation = bHome ? 0 : (Route.Sector(Progress)+1)%Route.Stations.Num();
}

void AMotorcyclePawn::UpdateRoad()
{
	const auto& Route = FFlintRoute::Get();
	const FVector Here = GetActorLocation() * .01;
	const auto Nearest = Route.Nearest(Here);
	const double Offset = FVector::Dist2D(Nearest.P,Here);
	const bool bBridge = Route.bValley ? FMath::Abs(Here.X)<54. : FMath::Abs(Here.X-FFlintScene::RiverX(Here.Y))<36.;
	if (Offset > (Route.bValley ? 5.3 : 12.) || (bBridge && Offset > 4.65))
	{
		bOffRoute = true;
		Ride->StopOffRoad();
	}
	// Only a forward crossing after every ordered sector counts. Station jumps cancel partial laps.
	if (Progress > Route.Length-10. && Nearest.D < 10.)
	{
		if (NextSector == Route.Stations.Num()) ++Completed;
		NextSector = 1;
	}
	else if (NextSector>0 && NextSector<Route.Stations.Num() &&
		Progress < Route.Stations[NextSector] && Nearest.D >= Route.Stations[NextSector] && Nearest.D-Progress<10.)
	{
		++NextSector;
	}
	Progress = Nearest.D;
}

void AMotorcyclePawn::Park(bool bTitle)
{
	if (!FireTower::Enabled()) CountyStop=0;
	ViewIndex=0;
	bWorksRecovery=false;
	PendingTravelEdge=PendingStation=INDEX_NONE;
	OvalSense=0;
	SafePose=Start;
	if (FireTower::M5() || Saddle::IsNetwork()) SafeTowerLane=FireTower::Locate(Start.GetLocation()*.01,Start.GetRotation().GetForwardVector(),{},true);
	bOffRoute=bRecover=false;
	HeadYaw=HeadPitch=RearBlend=0.f;
	Course.Reset();
	Ride->Park(bTitle && !FireTower::Enabled() ? FCounty::Get().Spawn(0,64.) : Start);
	Bike->ResetTrip();
	UpdateView(0.f,0.f);
}

void AMotorcyclePawn::Dolly(float Age)
{
	const double Phase=.16*Age;
	const FVector Eye(301.+38.*FMath::Sin(Phase),-402.+17.*FMath::Cos(Phase),-24.+9.*FMath::Sin(.74*Phase));
	Helmet->SetFieldOfView(41.f);
	Helmet->SetRelativeLocationAndRotation(Eye,(FVector(59,44,-31)-Eye).Rotation());
}

void AMotorcyclePawn::PreviewTuning()
{
	Helmet->SetFieldOfView(HorizontalFOV);
	UpdateView(0.f, 0.f);
}

void AMotorcyclePawn::CycleView()
{
	ViewIndex = (ViewIndex + 1) % 4;
	if (auto* Rider=Cast<ARiderController>(GetController()); Rider && Rider->PlayerCameraManager &&
		!Ride->IsCrashed() && !Ride->IsStranded())
		Rider->PlayerCameraManager->StartCameraFade(.42f,0.f,.14f,FLinearColor::Black);
	UpdateView(0.f, 0.f);
}

void AMotorcyclePawn::UpdatePeriphery(float Amount)
{
	if (!PeripheralMaterial) return;
#if WITH_EDITOR
	// Also handle a new shader map after a material quality change.
	if (Amount>0.f && !PreparePeriphery(*PeripheralMaterial)) Amount=0.f;
#endif
	if (Amount<=0.f)
	{
		if (bPeripheryActive) Helmet->PostProcessSettings.RemoveBlendable(PeripheralMaterial);
		bPeripheryActive=false;
		return;
	}
	PeripheralMaterial->SetScalarParameterValue(TEXT("SpeedMix"),Amount);
	if (!bPeripheryActive) Helmet->PostProcessSettings.AddBlendable(PeripheralMaterial,1.f);
	bPeripheryActive=true;
}

void AMotorcyclePawn::UpdateView(float DeltaSeconds, float TravelCm)
{
	const auto& Controls = Ride->GetCommands();
	const bool bFollow = Ride->IsCrashed() || Ride->IsStranded();
	const bool bRigid = bFollow || Ride->IsAirborne();
	if (SplashSerial || Ride->BodyState().SplashCount) UpdateSplash(DeltaSeconds);
	const float Roll = bRigid ? 0.f : Ride->GetLeanDegrees();
	int32 Rpm = FMath::RoundToInt(Ride->GetRpm());
	int32 Gear = Ride->GetGear();
	float AudioThrottle = Controls.Throttle;
	float Load = Controls.bValid ? AudioThrottle : 0.f;
	EVoicePhase Phase = EVoicePhase::Running;
	bool bCut = Ride->IsCutting();
	uint32 CutSerial = Ride->CutSerial();
	if (Ride->IsManual())
	{
		const auto& Shaft = Ride->Shaft();
		Phase = EngineVoice::PhaseOf(Shaft);
		Load = FMath::Clamp(float(Shaft.ClutchNm / 68.), -1.f, 1.f);
	}
#if WITH_DEV_AUTOMATION_TESTS
	if (Bench)
	{
		Rpm = FMath::RoundToInt(Bench->Engine.Read().Rpm);
		AudioThrottle = float(Bench->Engine.Read().Throttle);
		bCut = Bench->Engine.Read().bLimiter;
		CutSerial = Bench->Engine.Read().CutSerial;
		Load = 0.f;
		Gear = 0;
	}
#endif
	// The simulated fork can point opposite the requested turn during roll-in.
	const float Bars = Ride->UsesBalance() ? float(FMath::RadiansToDegrees(Ride->Balance().BarRad))
		: BarAngle * Ride->GetAppliedSteer();
	Bike->UpdatePose(Roll, Bars, TravelCm, Ride->GetDisplaySpeedMph(), Rpm, Gear,
		Ride->UsesWheels() ? &Ride->Wheels() : nullptr, bRigid);
	const auto* Rider=Cast<ARiderController>(GetController());
	bool bProject=true;
#if WITH_DEV_AUTOMATION_TESTS
	bProject=!bTestDark;
#endif
	Bike->SetLighting(Rider && Rider->bHighBeam,Rider ? Rider->TurnSignal : 0,
		Controls.FrontBrake>.001f || Controls.RearBrake>.001f,DeltaSeconds,bProject);
	RearBlend=FMath::FInterpTo(RearBlend,Rider && Rider->bRearLook ? 1.f : 0.f,DeltaSeconds,13.f);
	if (DeltaSeconds > 0.f && Ride->IsMT07())
	{
		float Gain=Ride->AudioVolume();
		if (Rider && Rider->Experience)
		{
			const auto& Mix=Rider->Experience->Settings;
			Gain*=Mix.Master*Mix.Motor;
		}
		Voice->UpdateVoice(float(Rpm), AudioThrottle, Load, Phase, Gain, bCut, CutSerial,
			Gear, Controls.bValid ? Controls.Clutch : 0.f, Ride->GetSignedSpeedKmh() / 3.6f,uint32(ResetCount),
			Ride->Shaft().IntakeDistress);
	}
	HeadYaw = FMath::FInterpTo(HeadYaw, LookYawLimit * Controls.LookYaw, DeltaSeconds, LookResponse);
	HeadPitch = FMath::FInterpTo(HeadPitch, LookPitchLimit * Controls.LookPitch, DeltaSeconds, LookResponse);
	if (PeripheralMaterial)
	{
		const bool Forward=!bRigid && !ViewIndex && RearBlend<.001f && FMath::Abs(HeadYaw)<.5f &&
			FMath::Abs(HeadPitch)<.5f && FMath::Abs(Controls.LookYaw)+FMath::Abs(Controls.LookPitch)<.01f;
		const bool Enabled=bForcePeriphery || CountyGraphics::Current().Periphery;
		UpdatePeriphery(Forward && Enabled ? FMath::SmoothStep(45.f,105.f,Ride->GetSpeedKmh()*.621371f) : 0.f);
	}
	if (bFollow)
	{
		FollowCrash(DeltaSeconds);
		return;
	}
	if (ViewIndex)
	{
		// Cosmetic inspection angles, relative to the upright collision body.
		static const FVector Eyes[] = {{125, 275, 18}, {265, -165, 17}, {-260, 195, 35}};
		// Track the center of the bike during a lift, keeping the road in view.
		const double Raise = Ride->Wheels().bCoupled ? .65*(Bike->GetRelativeLocation().Z + OriginHeight) : 0.;
		const auto& Rest=Eyes[ViewIndex-1];
		const double Orbit=Rest.Rotation().Yaw*(1.-RearBlend);
		const FVector Eye=FRotator(0,Orbit,0).Vector()*Rest.Size2D()+FVector(0,0,Raise+Rest.Z+57.*RearBlend);
		Helmet->SetFieldOfView(58.f);
		Helmet->SetRelativeLocationAndRotation(Eye, (FVector(0, 0, Raise-32.) - Eye).Rotation());
		RememberRideView();
		return;
	}
	const auto Motion=Ride->RiderPose();
	const double Facing=1.-RearBlend;
	Helmet->SetFieldOfView(float(FMath::Min(115.,HorizontalFOV+Facing*Motion.FovDeg)));
	const double Angle = FMath::DegreesToRadians(double(Roll));
	const double Offset = EyeHeight - 30.;
	// Keep the rider's gaze partly level while following the sprung chassis at the seat.
	const double Pitch = Ride->UsesWheels() ? Bike->GetRelativeRotation().Pitch : 0.;
	const double Heave = Ride->UsesWheels() ? Bike->GetRelativeLocation().Z + OriginHeight : 0.;
	const double SeatZ = Heave + EyeForward * FMath::Sin(FMath::DegreesToRadians(Pitch));
	FVector Eye(EyeForward, Offset * FMath::Sin(Angle), 30. + Offset * FMath::Cos(Angle) - OriginHeight + .65*SeatZ);
	if (Ride->Wheels().bCoupled)
	{
		// Follow the complete positional arc on lift and landing. Stabilize the gaze
		// separately so the bars cannot swing through a partially attached camera.
		// The head has less fore/aft reach than the simulated weight shift.
		const double Shift = Ride->Wheels().RiderShift;
		const double Reach = FMath::Clamp(EyeForward + 10.*Shift + Facing*Motion.ForwardCm, -65., 0.);
		const double Crouch = FMath::Min(3.*FMath::Max(Shift,0.), double(EyeHeight)-115.);
		// Project the residual motion along the leaned torso, then pitch the
		// complete eye about the original seat. Respect the existing eye limits.
		const double Up=FMath::Clamp(Facing*Motion.UpCm,115.-EyeHeight+Crouch,185.-EyeHeight+Crouch);
		const double Right=Facing*Motion.RightCm;
		const FVector LocalEye(Reach, (Offset+Up)*FMath::Sin(Angle)+Right*FMath::Cos(Angle),
			30.+(Offset+Up)*FMath::Cos(Angle)-Right*FMath::Sin(Angle)-Crouch);
		Eye = Bike->GetRelativeLocation() + FRotator(Pitch,0.,0.).RotateVector(LocalEye);
	}
	const double Nod=Facing*Motion.PitchDeg;
	const double Bank=Facing*Motion.RollDeg*FMath::Clamp(RollFraction/.35,0.,1.);
	Helmet->SetRelativeLocationAndRotation(Eye, FRotator(FMath::Lerp(ViewPitch+HeadPitch,-6.f,RearBlend)+.42*Pitch+Nod,
		FMath::Lerp(HeadYaw,180.f,RearBlend), Roll * RollFraction+Bank));
	if (bRigid)
	{
		// During a recoverable jump the root now owns roll and pitch. Keep the
		// helmet on the bike, but retain the same partial horizon compensation.
		const FRotator Body = GetActorRotation();
		Helmet->SetWorldRotation(FRotator(FMath::Lerp(ViewPitch+HeadPitch,-6.f,RearBlend)+.42*Body.Pitch+Nod,
			Body.Yaw+FMath::Lerp(HeadYaw,180.f,RearBlend), Body.Roll*RollFraction+Bank));
	}
	RememberRideView();
}

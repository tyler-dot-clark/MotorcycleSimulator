#include "AssistedRide.h"
#include "CrashBrush.h"
#include "CrashGeometry.h"
#include "Engine/World.h"
#include "FireTower.h"
#include "Saddle.h"
#include "RideSupport.h"

namespace LiveCounty
{
	using Kind=CountySurface::EKind;
	constexpr double Origin=.96;
	const FVector Up=FVector::UpVector;

	const TCHAR* Surface(Kind K)
	{
		switch (K)
		{
		case Kind::Asphalt:return TEXT("paved");
		case Kind::Gravel:return TEXT("gravel");
		case Kind::Grass:return TEXT("grass");
		case Kind::Water:return TEXT("water");
		case Kind::Outside:return TEXT("outside");
		default:return TEXT("air");
		}
	}

}

namespace RideSupport
{
	bool Enabled()
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("FireTowerFacePitch"));
		return FireTower::Enabled() && !Legacy;
#else
		return false;
#endif
	}

	enum class EReach { None, KeepAttitude, Pair };

	static EReach Resolve(FVector P, FRotator& Heading, const FCountyPosition& Last)
	{
		// Solve for the projected wheelbase at this pose. Pitch changes the
		// horizontal separation of the two probes. This is a bounded spatial
		// correction at fixed XY and yaw, independent of speed or frame time.
		FRotator Trial=Heading;
		FWheelContact Deck;
		CountySurface::FHit Front,Rear;
		for (int32 I=0; I<3; ++I)
		{
			const FVector Forward=Trial.Vector();
			CountySurface::Sample(P,Forward,Last,Deck,Front,Rear);
			if (!Deck.Front || !Deck.Rear)
			{
				// Reject a trial that moves a patch out of reach. The incoming
				// angle can still support the bike if the first pair was valid.
				return (I>0 || Deck.Front || Deck.Rear) ? EReach::KeepAttitude : EReach::None;
			}
			const double Before=Trial.Pitch;
			Trial.Pitch=FMath::RadiansToDegrees(FMath::Atan2(Front.Z-Rear.Z,WheelDynamics::WheelbaseM*Forward.Size2D()));
			if (FMath::Abs(Trial.Pitch-Before)<1.e-6) break;
		}
		Heading.Pitch=Trial.Pitch;
		return EReach::Pair;
	}

	bool GroundPitch(FVector P, FRotator& Heading, const FCountyPosition& Last)
	{
		return Resolve(P,Heading,Last)==EReach::Pair;
	}

	bool AlignSpawn(FTransform& Pose)
	{
		if (!Enabled()) return true;
		FRotator Heading=Pose.Rotator();
		if (!GroundPitch(Pose.GetLocation()*.01-LiveCounty::Up*LiveCounty::Origin,Heading,{})) return false;
		Pose.SetRotation(Heading.Quaternion());
		return true;
	}
}

void UAssistedRide::SetEligibility(bool Eligible)
{
	if (Eligible!=bEligible)
	{
		++MotionEpoch;
		bEligible=Eligible;
		if (!bDynamic) Reason=Eligible ? TEXT("paved") : bLeftPavement ? TEXT("verge") : TEXT("load/slip");
	}
}

void UAssistedRide::RecordImpact(double NormalSpeed,bool Scrape,bool Grass)
{
	if (ImpactCooldown>0. && NormalSpeed<=ImpactEvent.NormalMps) return;
	ImpactEvent={ImpactEvent.Serial+1,NormalSpeed,Scrape,Grass};
	ImpactCooldown=.12;
}

void UAssistedRide::Strand(const TCHAR* Why)
{
	Reason=Why;
	bDynamic=true;
	SetEligibility(false);
	Crash.bStranded=true;
	if (Crash.Stop==FCrashBody::EStop::None) Crash.Stop=FCrashBody::EStop::Invalid;
	Crash.Velocity=Crash.Omega=FVector::ZeroVector;
	Speed=0.f;
	Manual.Kill();
	CountyPose={};
}

void UAssistedRide::Transfer(const FTransform& Pose,bool Fallen,const TCHAR* Why)
{
	using namespace LiveCounty;
	auto& W=Manual.Wheels;
	auto& S=Manual.Balance.State;
	const auto K=FCrashBody::Capture(Pose,W,S,Speed);
	W.RigidForkM=K.ForkM;
	W.RigidSwingRad=K.SwingRad;
	HeardContacts=0;
	Crash.Begin(K,W,Manual.WheelSetup,183.+Manual.Settings.RiderKg,Fallen);
	if (Crash.bStranded) { Strand(TEXT("invalid")); return; }
	bDynamic=true;
	Reason=Why;
	SetEligibility(false);
	CountyPose={};
	if (Fallen) { Manual.CommitCrash(); Commands.Throttle=0.f; }
	UE_LOG(LogTemp,Display,TEXT("Live23 transfer %s speed=%.3f side=%.3f vertical=%.3f roll=%.3f pitch=%.3f spin=%.3f/%.3f"),
		Why,Speed,S.SideMps,K.Velocity.Z,S.RollRad,W.PitchRad,W.Front.Omega,W.Rear.Omega);
}

void UAssistedRide::RunBody(double Dt,bool bFullStep)
{
	using namespace LiveCounty;
	const bool WasDown=Crash.bCrashed;
	if (Dt>1.e-7) Crash.Step(*GetOwner(),Dt,bFullStep);
	// Include the initial sweep strike even on a zero-remainder transfer.
	const auto* Strongest=static_cast<const FCrashBody::FEvent*>(nullptr);
	for (uint32 I=FMath::Min<uint32>(Crash.EventCount-HeardContacts,FCrashBody::EventCapacity);I;--I)
	{
		const auto& Event=Crash.Events[(Crash.EventCount-I)%FCrashBody::EventCapacity];
		if (Crash.bCrashed || Event.bWater || Event.bObstacle) CrashSound.Contact(Event);
		if (!Strongest || Event.NormalMps>Strongest->NormalMps) Strongest=&Event;
	}
	HeardContacts=Crash.EventCount;
	if (Strongest) RecordImpact(Strongest->NormalMps,Strongest->bObstacle && Strongest->NormalMps<2.,Strongest->bGrass);
	// Sample the rendered shrub/canopy volumes only for presentation.
	// There is no blocking shape, resistance or change to the ride sweep.
	if (Crash.bCrashed && !Crash.bSleeping && !Crash.bStranded && !Crash.bSubmerged &&
		Crash.Elapsed-Crash.LastBrush>=.085+.055*double((Crash.BrushSerial*2654435761u)>>24)/255. && Crash.Velocity.SizeSquared()>1.)
	{
		const auto Root=Crash.Root();
		const auto Q=Root.GetRotation();
		const FVector Center=Root.GetLocation()*.01-CrashModel::RootOffset*Q.GetAxisZ();
		for (double Offset:{.65,0.,-.65})
		{
			const FVector Probe=Center+Offset*Q.GetAxisX();
			FVector Plant;
			if (!CrashBrush::Overlap(*GetWorld(),Probe,.35,Plant)) continue;
			Crash.BrushPointM=Probe+(Plant-Probe).GetClampedToMaxSize(.35);
			Crash.LastBrush=Crash.Elapsed;
			Crash.BrushSpeedMps=Crash.Velocity.Size();
			++Crash.BrushSerial;
			CrashSound.Brush(Crash.BrushSpeedMps);
			break;
		}
	}
	CrashSound.Surface(Crash,Dt);
	if (Crash.bStranded && Crash.Stop!=FCrashBody::EStop::DeepWater)
	{
		Strand(Crash.Stop==FCrashBody::EStop::Outside ? TEXT("boundary") : TEXT("invalid"));
		return;
	}
	if (Crash.bStranded) Reason=TEXT("deep water");
	else if (!WasDown && Crash.bCrashed) Reason=TEXT("landing impact");
	FTransform Pose=Crash.Root();
	if (Pose.ContainsNaN()) { Strand(TEXT("invalid")); return; }
	Speed=float(Crash.Velocity.Size2D());
	auto& W=Manual.Wheels;
	auto& S=Manual.Balance.State;
	W.Front.Omega=Crash.FrontSpin;
	W.Rear.Omega=Crash.RearSpin;
	if (Crash.bCrashed)
	{
		Manual.CommitCrash();
		Commands.Throttle=0.f;
		// If Manual.Step already integrated the crank on this tick, never
		// double charge it for the fraction following an obstacle strike.
		if (bFullStep) Manual.StepCrash(Pose.GetRotation(),Crash.IntakeDepthM);
	}
	for (FWheelEnd* End:{&W.Front,&W.Rear})
	{
		End->bContact=false;
		End->LoadN=End->LongN=End->LateralN=End->BudgetN=End->Usage=0.;
		if (bFullStep) End->Angle=FMath::Fmod(End->Angle+Dt*End->Omega,2.*UE_DOUBLE_PI);
	}
	if (Crash.bLanded && !Crash.bCrashed)
	{
		const FRotator Body=Pose.Rotator();
		const FVector Foot=Pose.GetLocation()*.01-Pose.GetRotation().GetAxisZ()*Origin;
		const FVector Aim=FRotator(0.,Body.Yaw,0.).Vector();
		// Carry the post-contact tangential velocity through the unused
		// fraction. Normal velocity has already been projected away.
		const FVector Exit=Foot+Crash.RemainingSeconds*Crash.Velocity;
		const auto Floor=CountySurface::Query(Exit,Aim,{});
		FRotator Facing(Body.Pitch,Body.Yaw,0.);
		const bool UseSpan=RideSupport::Enabled();
		if (!Floor.bValid || FMath::Abs(Exit.Z-Floor.Z)>.45 ||
			(UseSpan && RideSupport::Resolve(FVector(Exit.X,Exit.Y,Floor.Z),Facing,Floor.Road)==RideSupport::EReach::None))
		{
			Crash.bLanded=false;
		}
		else
		{
			if (!UseSpan)
			{
				const double Grade=-Floor.Normal.Dot(Aim)/FMath::Max(.1,Floor.Normal.Z);
				Facing.Pitch=FMath::RadiansToDegrees(FMath::Atan(Grade));
			}
			Pose=FTransform(Facing,100.*FVector(Exit.X,Exit.Y,Floor.Z+Origin));
			CountyPose=Floor.Road;
			Speed=float(Crash.Velocity.Dot(Facing.Vector()));
			S.SideMps=Crash.Velocity.Dot(Pose.GetRotation().GetAxisY());
			S.RollRad=FMath::DegreesToRadians(Body.Roll);
			S.RollRate=-Crash.Omega.Dot(Facing.Vector());
			S.YawRate=Crash.Omega.Z;
			S.AirSteps=0;
			W.bInitialized=false;
			W.PitchRate=-Crash.Omega.Dot(Pose.GetRotation().GetAxisY());
			W.AccelMps2=W.SpinTorqueNm=W.LimitForceN=0.;
			LeanDegrees=float(Body.Roll);
			bDynamic=false;
			Reason=TEXT("touchdown");
			UE_LOG(LogTemp,Display,TEXT("Live23 clean landing speed=%.3f impact=%.3f"),Speed,Crash.Impact);
		}
	}
	// Body sweeps already resolved contact. Preserve frame-to-frame render velocity.
	GetOwner()->SetActorTransform(Pose,false,nullptr,ETeleportType::None);
}

float UAssistedRide::StepLive(double Dt,TConstArrayView<ERiderEvent> Edges)
{
	using namespace LiveCounty;
	ImpactCooldown-=Dt;
	CrashSound.Advance(Dt);
	if (bDynamic)
	{
		if (Edges.Contains(ERiderEvent::Kill)) Manual.Kill();
		RunBody(Dt);
		return 0.f;
	}

	AActor* Bike=GetOwner();
	const FVector From=Bike->GetActorLocation()*.01;
	const FVector P=From-Up*Origin;
	const FRotator Heading=Bike->GetActorRotation();
	if (P.ContainsNaN() || Heading.ContainsNaN() || !FMath::IsFinite(Speed)) { Strand(TEXT("invalid")); return 0.f; }
	auto& W=Manual.Wheels;
	auto& S=Manual.Balance.State;
	auto& C=Manual.Contact;
	W.bLiveMotion=true;
	C.Roughness=Manual.WheelSetup.Roughness;
	CountySurface::Sample(P,Heading.Vector(),CountyPose,C,FrontPatch,RearPatch);
	if (!C.Front && !C.Rear)
	{
		if (Edges.Contains(ERiderEvent::Kill)) Manual.Kill();
		Transfer(Bike->GetActorTransform(),false,TEXT("drop"));
		RunBody(Dt);
		return 0.f;
	}
	const bool Paved=FrontPatch.Kind==Kind::Asphalt && RearPatch.Kind==Kind::Asphalt;
	const FVector Normal=((C.Front ? FrontPatch.Normal : FVector::ZeroVector)+
		(C.Rear ? RearPatch.Normal : FVector::ZeroVector)).GetSafeNormal();
	W.SideGravity=Paved ? 0. : 9.81*Normal.Z*Normal.Dot(Bike->GetActorRightVector());
	const auto Start=FCrashBody::Capture(Bike->GetActorTransform(),W,S,Speed);
	Speed=float(Manual.Step(Speed,Commands,Edges));
	LeanDegrees=float(FMath::RadiansToDegrees(S.RollRad));
	if (!FMath::IsFinite(Speed+S.RollRad+S.SideMps+S.YawRate+W.HeaveRate+W.PitchRad))
	{
		Strand(TEXT("invalid"));
		return 0.f;
	}
	const bool InFlight=!W.Front.bContact && !W.Rear.bContact &&
		(W.Front.GapM+W.Rear.GapM>.02 || !C.Front || !C.Rear);
	const double Yaw=FMath::RadiansToDegrees(Dt*W.YawRate);
	FRotator Next(0.,Heading.Yaw+Yaw,0.);
	const FVector V=FRotator(Heading.Pitch,Heading.Yaw+.5*Yaw,0.).RotateVector(FVector(Speed,S.SideMps,0.));
	FVector Target=P+V*Dt;
	auto Floor=CountySurface::Query(Target,Next.Vector(),CountyPose);
	const double Limit=.12+.4*V.Size()*Dt;
	const bool Ledge=Floor.bValid && Floor.Z>Target.Z+Limit;
	bool Free=S.bFallen || W.bPitchFall || InFlight || !Floor.bValid || Floor.Z<Target.Z-Limit || Ledge;
	if (Free)
	{
		Target+=Up*Origin;
		Next.Pitch=Heading.Pitch;
	}
	else if (RideSupport::Enabled())
	{
		// Leave the real center height, ledge/drop tests and both tire loads
		// intact. The chord is a deck reference, not a second suspension
		// solve. A wheelie still has its own chassis pitch and wheel gap.
		// A single patch cannot define a chord. Keep the entering attitude.
		// With no patch sweep the free pose and hand off without snapping.
		Next.Pitch=Heading.Pitch;
		Free=RideSupport::Resolve(FVector(Target.X,Target.Y,Floor.Z),Next,Floor.Road)==RideSupport::EReach::None;
		if (!Free) Target.Z=Floor.Z;
		Target+=Up*Origin;
	}
	else
	{
		Target.Z=Floor.Z+Origin;
		const double Grade=Floor.Road.bValid && Floor.Kind==Kind::Asphalt ? Floor.Road.Grade :
			-Floor.Normal.Dot(Next.Vector())/FMath::Max(.1,Floor.Normal.Z);
		Next.Pitch=FMath::RadiansToDegrees(FMath::Atan(Grade));
	}
	FHitResult Hit;
	int32 Probe;
	bBlocked=false;
	const auto Finish=FCrashBody::Capture(FTransform(Next,Target*100.),W,S,Speed);
	if (FCrashBody::Sweep(*Bike,Start,Finish,Hit,Probe))
	{
		const FVector N=Hit.Normal;
		const double Closing=FMath::Max(0.,-V.Dot(N));
		const FVector First=FMath::Lerp(From,Target,double(Hit.Time));
		Target=First+N*(.012+.01*Hit.PenetrationDepth);
		const FVector Center=Finish.VisualRoot.GetLocation()*.01-Finish.VisualRoot.GetRotation().GetAxisZ()*.39;
		const FVector AtPart=Finish.Velocity+Finish.Omega.Cross(Hit.ImpactPoint*.01-Center);
		const double Approach=-AtPart.Dot(N);
		if (Free || Approach>2.25 || (Approach>1. && FMath::Abs(LeanDegrees)>27.f))
		{
			const FQuat AtHit=FQuat::Slerp(Bike->GetActorQuat(),Next.Quaternion(),Hit.Time);
			Transfer(FTransform(AtHit,Target*100.),S.bFallen || W.bPitchFall || Ledge || !Free || Approach>2.25,TEXT("impact"));
			if (!Crash.bStranded)
			{
				Crash.Strike(Hit.ImpactPoint*.01,N,Probe,&Hit);
				if (Crash.EventCount) Crash.Events[0].RepairM=(Target-First).Size();
				RunBody(Dt*(1.-Hit.Time),false);
			}
			return 0.f;
		}
		// Project out only the approaching component. The wheel model
		// handles the remaining slip, without a fresh acceleration impulse.
		const FVector Along=V+Closing*N;
		Speed=float(Along.Dot(Next.Vector()));
		S.SideMps=Along.Dot(Next.Quaternion().GetAxisY());
		RecordImpact(Closing,true);
		const auto Core=UCrashScenery::Resolve(Hit);
		CrashSound.Glance(Closing,Along.Size(),Core.Material,CrashModel::FShape(Finish).Probes[Probe].Kind,Core.Id);
		bBlocked=true;
		Floor=CountySurface::Query(Target-Up*Origin,Next.Vector(),CountyPose);
		// A shallow strike shortened the sweep. The original endpoint is
		// no longer where the wheels will sample on the following step.
		if (RideSupport::Enabled() && Floor.bValid)
		{
			Next.Pitch=Heading.Pitch;
			RideSupport::GroundPitch(Target-Up*Origin,Next,Floor.Road);
		}
	}
	if (Free)
	{
		const bool Down=S.bFallen || W.bPitchFall || Ledge;
		Transfer(FTransform(Next,Target*100.),Down,W.bPitchFall ? TEXT("pitch") :
			S.bFallen ? TEXT("roll/slip") : Ledge ? TEXT("ledge") : InFlight ? TEXT("crest") : TEXT("drop"));
		RunBody(0.,false);
		return 0.f;
	}
	CountyPose=Floor.Road;
	bLeftPavement=!Paved || Floor.Kind!=Kind::Asphalt || !Floor.Road.bValid;
	if (FireTower::M5() || Saddle::Enabled())
	{
		const auto OnRoad=[](const CountySurface::FHit& Patch)
		{
			const auto& R=Patch.Road;
			return R.bValid && (R.SurfaceRole==FireTowerData::Lane ||
				R.SurfaceRole==FireTowerData::Cap || R.SurfaceRole==FireTowerData::Apron);
		};
		bLeftPavement=!(OnRoad(FrontPatch) && OnRoad(RearPatch) && OnRoad(Floor));
	}
	const bool Sliding=W.Front.bLocked || W.Rear.bLocked || W.Rear.bSpinning ||
		FMath::Max(FMath::Abs(S.FrontSlipRad),FMath::Abs(S.RearSlipRad))>.14;
	SetEligibility(!bBlocked && !Sliding && !bLeftPavement && W.Front.bContact && W.Rear.bContact);
	if (bBlocked) Reason=TEXT("scrape");
	// Continuous movement needs previous transforms for cockpit reprojection.
	// Reserve TeleportPhysics for discontinuities such as Reset and fast travel.
	Bike->SetActorLocationAndRotation(Target*100.,Next,false,nullptr,ETeleportType::None);
	return Speed*float(Dt*100.);
}

FString UAssistedRide::MotionDebug() const
{
	using namespace LiveCounty;
	const auto& W=Manual.Wheels;
	const TCHAR* Mode=IsStranded() ? TEXT("stranded") : IsAirborne() ? TEXT("flight") :
		IsCrashed() ? (Crash.bSleeping ? TEXT("rest") : TEXT("crash")) : IsOffRoad() ? TEXT("verge") : TEXT("ride");
	const FVector V=bDynamic ? Crash.Velocity :
		GetOwner()->GetActorRotation().RotateVector(FVector(Speed,Balance().SideMps,0.));
	return FString::Printf(TEXT("%s / %s   XYZ %.1f %.1f %.1f m/s\nF %s %.0f N x%.2f   R %s %.0f N x%.2f\nHit %.1f m/s   slide %.1f m"),
		Mode,Reason,V.X,V.Y,bDynamic ? V.Z : W.HeaveRate,bDynamic ? TEXT("free") : Surface(FrontPatch.Kind),W.Front.LoadN,W.Front.SurfaceGrip,
		bDynamic ? TEXT("free") : Surface(RearPatch.Kind),W.Rear.LoadN,W.Rear.SurfaceGrip,FMath::Max(Crash.Impact,ImpactEvent.NormalMps),Crash.Distance);
}

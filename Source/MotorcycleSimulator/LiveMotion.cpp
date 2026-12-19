#include "AssistedRide.h"
#include "Engine/World.h"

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

	// Approximate the two rounded tread supports used by BikeVisuals. The
	// physical origin follows the loaded end on lift, never the camera.
	FTransform Chassis(const FTransform& Pose,const FWheelState& W,const FBalanceState& S)
	{
		const FQuat Body=FRotator(FMath::RadiansToDegrees(W.PitchRad),0.,FMath::RadiansToDegrees(S.RollRad)).Quaternion();
		const FVector Hub=W.PitchRad>=0. ? FVector(-.70,0.,.315) : FVector(.70,0.,.30);
		const double Shift=Hub.X-Body.RotateVector(Hub).X;
		const double Camber=FMath::Abs(Body.UnrotateVector(Up).Y);
		const double Round=.3075*FMath::Sqrt(FMath::Max(0.,1.-Camber*Camber))+FMath::Max(0.,.058*Camber-.017);
		const double Heave=Round-.3075*Body.GetAxisZ().Z+.5*(W.Front.RoadOffsetM+W.Rear.RoadOffsetM+
			W.Front.GapM+W.Rear.GapM-W.Front.CompressionM-W.Rear.CompressionM);
		const FQuat Full=Pose.GetRotation()*Body;
		return FTransform(Full,Pose.TransformPosition(100.*FVector(Shift,0.,Heave-Origin))+Full.GetAxisZ()*96.);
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
	const FTransform Body=Chassis(Pose,W,S);
	const FQuat Frame=Pose.GetRotation();
	const FVector RollAxis=Body.GetRotation().GetAxisX();
	const FVector Omega=Up*S.YawRate-RollAxis*S.RollRate-Frame.GetAxisY()*W.PitchRate;
	FVector V=Frame.RotateVector(FVector(Speed,S.SideMps,0.));
	V.Z=W.HeaveRate;
	// The sprung model already measures CG heave and pitch about the CG.
	// Banking carries the CG sideways around the tire support line.
	V+=FVector::CrossProduct(-RollAxis*S.RollRate,Body.GetRotation().GetAxisZ()*.57);
	if (Body.ContainsNaN() || V.ContainsNaN() || Omega.ContainsNaN())
	{
		Strand(TEXT("invalid"));
		return;
	}
	Crash.Begin(Body,V,Omega,Fallen);
	if (Crash.bStranded) { Strand(TEXT("invalid")); return; }
	bDynamic=true;
	Reason=Why;
	SetEligibility(false);
	CountyPose={};
	if (Fallen) Manual.Kill();
	UE_LOG(LogTemp,Display,TEXT("Live23 transfer %s speed=%.3f side=%.3f vertical=%.3f roll=%.3f pitch=%.3f spin=%.3f/%.3f"),
		Why,Speed,S.SideMps,V.Z,S.RollRad,W.PitchRad,W.Front.Omega,W.Rear.Omega);
}

void UAssistedRide::RunBody(double Dt)
{
	using namespace LiveCounty;
	if (Crash.bStranded || Crash.bSleeping) return;
	const bool WasDown=Crash.bCrashed;
	const uint32 Before=Crash.EventCount;
	if (Dt>1.e-7) Crash.Step(*GetOwner(),Dt);
	if (Before!=Crash.EventCount)
	{
		const auto& Last=Crash.Events[(Crash.EventCount-1)%FCrashBody::EventCapacity];
		RecordImpact(Last.NormalMps,Last.bObstacle && Last.NormalMps<2.,Last.bGrass);
	}
	if (Crash.bStranded)
	{
		Strand(Crash.Stop==FCrashBody::EStop::DeepWater ? TEXT("deep water") :
			Crash.Stop==FCrashBody::EStop::Outside ? TEXT("boundary") : TEXT("invalid"));
		return;
	}
	if (!WasDown && Crash.bCrashed) { Manual.Kill(); Reason=TEXT("landing impact"); }
	FTransform Pose=Crash.Root();
	if (Pose.ContainsNaN()) { Strand(TEXT("invalid")); return; }
	Speed=float(Crash.Velocity.Size2D());
	auto& W=Manual.Wheels;
	auto& S=Manual.Balance.State;
	for (FWheelEnd* End:{&W.Front,&W.Rear})
	{
		End->bContact=false;
		End->LoadN=End->LongN=End->LateralN=End->BudgetN=End->Usage=0.;
		End->Omega*=FMath::Exp(-Dt*(Crash.bCrashed ? 2.2 : .08));
		End->Angle=FMath::Fmod(End->Angle+Dt*End->Omega,2.*UE_DOUBLE_PI);
	}
	if (Crash.bLanded && !Crash.bCrashed)
	{
		const FRotator Body=Pose.Rotator();
		const FVector Foot=Pose.GetLocation()*.01-Pose.GetRotation().GetAxisZ()*Origin;
		const FVector Aim=FRotator(0.,Body.Yaw,0.).Vector();
		const auto Floor=CountySurface::Query(Foot,Aim,{});
		if (!Floor.bValid || FMath::Abs(Foot.Z-Floor.Z)>.45)
		{
			Crash.bLanded=false;
		}
		else
		{
			const double Grade=-Floor.Normal.Dot(Aim)/FMath::Max(.1,Floor.Normal.Z);
			const FRotator Facing(FMath::RadiansToDegrees(FMath::Atan(Grade)),Body.Yaw,0.);
			Pose=FTransform(Facing,100.*FVector(Foot.X,Foot.Y,Floor.Z+Origin));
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
	Speed=float(Manual.Step(Speed,Commands,Edges));
	LeanDegrees=float(FMath::RadiansToDegrees(S.RollRad));
	if (!FMath::IsFinite(Speed+S.RollRad+S.SideMps+S.YawRate+W.HeaveRate+W.PitchRad))
	{
		Strand(TEXT("invalid"));
		return 0.f;
	}
	const bool InFlight=!W.Front.bContact && !W.Rear.bContact &&
		(W.Front.GapM+W.Rear.GapM>.02 || !C.Front || !C.Rear);
	if (S.bFallen || W.bPitchFall || InFlight)
	{
		const bool Down=S.bFallen || W.bPitchFall;
		Transfer(Bike->GetActorTransform(),Down,W.bPitchFall ? TEXT("pitch") :
			Down ? TEXT("roll/slip") : TEXT("crest"));
		// Suspension already integrated vertical gravity for this step.
		RunBody(0.);
		return 0.f;
	}

	const double Yaw=FMath::RadiansToDegrees(Dt*W.YawRate);
	FRotator Next(0.,Heading.Yaw+Yaw,0.);
	const FVector V=FRotator(Heading.Pitch,Heading.Yaw+.5*Yaw,0.).RotateVector(FVector(Speed,S.SideMps,0.));
	FVector Target=P+V*Dt;
	auto Floor=CountySurface::Query(Target,Next.Vector(),CountyPose);
	const double Limit=.12+.4*V.Size()*Dt;
	if (!Floor.bValid || Floor.Z<Target.Z-Limit || Floor.Z>Target.Z+Limit)
	{
		const bool StepUp=Floor.bValid && Floor.Z>Target.Z+Limit;
		Transfer(Bike->GetActorTransform(),StepUp,StepUp ? TEXT("ledge") : TEXT("drop"));
		RunBody(0.);
		return 0.f;
	}
	Target.Z=Floor.Z+Origin;
	const double Grade=Floor.Road.bValid && Floor.Kind==Kind::Asphalt ? Floor.Road.Grade :
		-Floor.Normal.Dot(Next.Vector())/FMath::Max(.1,Floor.Normal.Z);
	Next.Pitch=FMath::RadiansToDegrees(FMath::Atan(Grade));
	FHitResult Hit;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(LiveRide),false,Bike);
	bBlocked=false;
	if (GetWorld()->SweepSingleByChannel(Hit,From*100.,Target*100.,Next.Quaternion(),ECC_Pawn,
		FCollisionShape::MakeBox(FVector(90.,33.,90.)),Query))
	{
		const FVector N=Hit.Normal;
		const double Closing=FMath::Max(0.,-V.Dot(N));
		const FVector First=FMath::Lerp(From,Target,double(Hit.Time));
		Target=First+N*(.012+.01*Hit.PenetrationDepth);
		if (Closing>2.25 || (Closing>1. && FMath::Abs(LeanDegrees)>27.f))
		{
			Transfer(FTransform(Next,Target*100.),true,TEXT("impact"));
			if (!Crash.bStranded)
			{
				Crash.Strike(Hit.ImpactPoint*.01,N);
				RecordImpact(Closing,false);
				RunBody(Dt*(1.-Hit.Time));
			}
			return 0.f;
		}
		// Project out only the approaching component. The wheel model
		// handles the remaining slip, without a fresh acceleration impulse.
		const FVector Along=V+Closing*N;
		Speed=float(Along.Dot(Next.Vector()));
		S.SideMps=Along.Dot(Next.Quaternion().GetAxisY());
		RecordImpact(Closing,true);
		bBlocked=true;
		Floor=CountySurface::Query(Target-Up*Origin,Next.Vector(),CountyPose);
	}
	CountyPose=Floor.Road;
	bLeftPavement=!Paved || Floor.Kind!=Kind::Asphalt || !Floor.Road.bValid;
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

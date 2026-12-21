#include "CrashGeometry.h"
#include "RiderBalance.h"
#include "WheelDynamics.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace CrashModel
{
	// Same cambered tread cross section and stroke limits as UBikeVisuals.
	static double Tread(double AxleZ,double R,double Width)
	{
		const double A=FMath::Sqrt(FMath::Max(0.,1.-AxleZ*AxleZ));
		const double B=FMath::Abs(AxleZ)*Width;
		return FMath::Max(FMath::Max(R*A,(R-.002)*A+.25*B),
			FMath::Max((R-.008)*A+.52*B,(R-.02)*A+.78*B));
	}
}

FCrashBody::FSnapshot FCrashBody::Capture(const FTransform& Deck,const FWheelState& W,const FBalanceState& S,double SpeedMps)
{
	using namespace CrashModel;
	FSnapshot Out;
	const FQuat Frame=Deck.GetRotation();
	const FQuat Body=FRotator(FMath::RadiansToDegrees(W.PitchRad),0.,FMath::RadiansToDegrees(S.RollRad)).Quaternion();
	const FQuat Full=Frame*Body;
	const FVector Up=Body.UnrotateVector(FVector::UpVector);
	const FQuat Bars(Axis,S.BarRad);
	const double FrontZ=Tread(Bars.UnrotateVector(Up).Y,.30,.06)+W.Front.RoadOffsetM+W.Front.GapM;
	const double RearZ=Tread(Up.Y,.315,.09)+W.Rear.RoadOffsetM+W.Rear.GapM;
	const double Heave=.5*(FrontZ+RearZ-Up.Dot(Front+Rear)-W.Front.CompressionM-W.Rear.CompressionM);
	const FVector& Anchor=W.PitchRad>=0. ? Rear : Front;
	const double Shift=Anchor.X-Body.RotateVector(Anchor).X;
	const FVector Foot=Deck.TransformPosition(100.*FVector(Shift,0.,Heave-.96));
	Out.VisualRoot=FTransform(Full,Foot+Full.GetAxisZ()*96.);

	Out.SteeringRad=S.BarRad;
	Out.ForkM=FMath::Clamp((FrontZ-Heave-Up.Dot(Front))/FMath::Max(.1,Up.Dot(Axis)),-.12,.12);
	Out.FrontHub=Front+Axis*Out.ForkM;
	const FVector Arm=Rear-Pivot;
	const double Span=Arm.Size()*FMath::Max(1.e-6,FMath::Sqrt(Up.X*Up.X+Up.Z*Up.Z));
	Out.SwingRad=FMath::Atan2(Up.Dot(Arm),Up.X*Arm.Z-Up.Z*Arm.X)
		-FMath::Asin(FMath::Clamp((RearZ-Heave-Up.Dot(Pivot))/Span,-1.,1.));
	Out.RearHub=Pivot+FRotator(FMath::RadiansToDegrees(Out.SwingRad),0.,0.).RotateVector(Arm);

	const FVector Roll=-Full.GetAxisX()*S.RollRate;
	Out.Omega=FVector::UpVector*S.YawRate+Roll-Frame.GetAxisY()*W.PitchRate;
	Out.Velocity=Frame.RotateVector(FVector(SpeedMps,S.SideMps,0.));
	Out.Velocity.Z=W.HeaveRate;
	Out.Velocity+=Roll.Cross(Full.GetAxisZ()*Height);
	return Out;
}

void FCrashBody::Begin(FTransform VisualRoot,FVector VelocityMps,FVector OmegaRad,bool bCommitted)
{
	*this=FCrashBody{};
	if (VisualRoot.ContainsNaN() || VelocityMps.ContainsNaN() || OmegaRad.ContainsNaN() ||
		!VisualRoot.GetRotation().IsNormalized() || VelocityMps.SizeSquared()>250.*250. || OmegaRad.SizeSquared()>150.*150.)
	{
		Strand(EStop::Invalid);
		return;
	}
	Orientation=VisualRoot.GetRotation();
	Center=VisualRoot.GetLocation()*.01-Orientation.GetAxisZ()*CrashModel::RootOffset;
	Velocity=VelocityMps;
	Omega=OmegaRad;
	bCrashed=bCommitted;
}

void FCrashBody::Begin(const FSnapshot& Snapshot,const FWheelState& W,const FWheelSettings& Settings,double Mass,bool bCommitted)
{
	Begin(Snapshot.VisualRoot,Snapshot.Velocity,Snapshot.Omega,bCommitted);
	if (bStranded) return;
	if (!FMath::IsFinite(Mass+W.Front.Omega+W.Rear.Omega+Snapshot.SteeringRad+Settings.FrontInertia+Settings.RearInertia)
		|| Mass<1. || Settings.FrontInertia<=0. || Settings.RearInertia<=0. ||
		Snapshot.FrontHub.ContainsNaN() || Snapshot.RearHub.ContainsNaN())
	{
		Strand(EStop::Invalid);
		return;
	}
	MassKg=Mass;
	FrontHub=Snapshot.FrontHub;
	RearHub=Snapshot.RearHub;
	SteeringRad=Snapshot.SteeringRad;
	FrontSpin=W.Front.Omega;
	RearSpin=W.Rear.Omega;
	FrontInertia=Settings.FrontInertia;
	RearInertia=Settings.RearInertia;
}

FTransform FCrashBody::Root() const
{
	return FTransform(Orientation,100.*(Center+Orientation.GetAxisZ()*CrashModel::RootOffset));
}

FCrashBody::FSnapshot FCrashBody::Current() const
{
	FSnapshot S;
	S.VisualRoot=Root();
	S.YieldedTrim=YieldedTrim;
	S.FrontHub=FrontHub;
	S.RearHub=RearHub;
	S.SteeringRad=SteeringRad;
	return S;
}

double FCrashBody::WheelJ() const
{
	return .5*(FrontInertia*FrontSpin*FrontSpin+RearInertia*RearSpin*RearSpin);
}

double FCrashBody::KineticJ() const
{
	const FVector Local=Orientation.UnrotateVector(Omega);
	return .5*MassKg*(Velocity.SizeSquared()+Local.Dot(Local*InertiaPerKg()))+WheelJ();
}

// One collision representation for riding, flight and crash. Query only Pawn
// blockers. Clearance of decorative foliage and terrain is handled elsewhere.
bool FCrashBody::Sweep(AActor& Bike,const FSnapshot& Start,const FSnapshot& End,FHitResult& Hit,int32& ProbeIndex)
{
	using namespace CrashModel;
	ProbeIndex=INDEX_NONE;
	const FQuat A=Start.VisualRoot.GetRotation(), B=End.VisualRoot.GetRotation();
	const FVector From=Start.VisualRoot.GetLocation()*.01-A.GetAxisZ()*RootOffset;
	const FVector To=End.VisualRoot.GetLocation()*.01-B.GetAxisZ()*RootOffset;
	auto* World=Bike.GetWorld();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(CrashBody),false,&Bike);
	if (!World->OverlapBlockingTestByChannel(From*100.,FQuat::Identity,ECC_Pawn,
		FCollisionShape::MakeSphere(float(100.*(Radius+(To-From).Size()))),Query)) return false;
	const FShape First(Start), Last(End);
	for (int32 I=0; I<Count; ++I)
	{
		const auto& P=First.Probes[I];
		if (P.TrimBit & Start.YieldedTrim) continue;
		const FVector X=From+A.RotateVector(P.Position);
		const FVector Y=To+B.RotateVector(Last.Probes[I].Position);
		FHitResult H;
		if (!World->SweepSingleByChannel(H,X*100.,Y*100.,FQuat::Identity,ECC_Pawn,
			FCollisionShape::MakeSphere(float(P.Radius*100.)),Query)) continue;
		if (!H.Normal.IsNormalized() || H.Normal.ContainsNaN()) continue;
		const double Approach=(X-Y).Dot(H.Normal);
		if (H.PenetrationDepth<=0. && Approach<=1.e-8) continue;
		if (ProbeIndex==INDEX_NONE || H.Time<Hit.Time || (H.Time==Hit.Time && H.PenetrationDepth>Hit.PenetrationDepth))
		{
			ProbeIndex=I;
			Hit=H;
			Hit.ImpactPoint=100.*(FMath::Lerp(X,Y,double(H.Time))-H.Normal*P.Radius);
		}
	}
	return ProbeIndex!=INDEX_NONE;
}

void FCrashBody::Move(AActor& Bike,double Dt)
{
	using namespace CrashModel;
	// Reconstruct the angular velocity after each rotation from world angular
	// momentum, including both spinning wheels. Midpoint limits orientation drift.
	for (int32 Attempt=0;Attempt<4 && Dt>1.e-8;++Attempt)
	{
		const FVector L=Momentum(*this,Orientation);
		auto Rate=[&](const FQuat& Q){ return InvI(Q,(L-SpinMomentum(*this,Q))/MassKg); };
		const auto Start=Current();
		auto End=Start;
		const FQuat Future=Turn(Orientation,Rate(Turn(Orientation,Omega,Dt*.5)),Dt);
		End.VisualRoot=FTransform(Future,100.*(Center+Velocity*Dt+Future.GetAxisZ()*RootOffset));
		FHitResult Hit;
		int32 Index;
		const bool Blocked=Sweep(Bike,Start,End,Hit,Index);
		const double Fraction=Blocked ? double(Hit.Time) : 1.;
		const double Slice=Dt*Fraction;
		Center+=Velocity*Slice;
		Orientation=Blocked ? FQuat::Slerp(Orientation,Future,Fraction).GetNormalized() : Future;
		Omega=Rate(Orientation);
		Elapsed+=Slice;
		Dt-=Slice;
		if (!Blocked) return;
		const uint32 Serial=EventCount;
		Strike(.01*Hit.ImpactPoint,Hit.Normal,Index,&Hit);
		const double Correction=YieldedTrim!=Start.YieldedTrim ? 0. : FMath::Min(.15,.01*Hit.PenetrationDepth)+Skin;
		Center+=Hit.Normal*Correction;
		RepairJ+=G*MassKg*Hit.Normal.Z*Correction;
		if (EventCount!=Serial) Events[(EventCount-1)%EventCapacity].RepairM=Correction;
	}
	// At corners the remaining unresolved fraction cannot be allowed through
	// an obstacle. Record any clamp and consume only its clock time.
	if (Dt>1.e-7) ++Exhausted;
	Elapsed+=Dt;
}

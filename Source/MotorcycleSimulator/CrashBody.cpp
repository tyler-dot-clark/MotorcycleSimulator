#include "CrashBody.h"
#include "CountySurface.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace CrashModel
{
	// Provisional combined body. Local metres before shifting the origin
	// from the contact plane into the mass frame. Two octagonal tread rings,
	// cases, tank, seat, tail, fork, bars and mirrors. No invisible rider box.
	constexpr double Height=.57, RootOffset=.96-Height;
	constexpr double Skin=.001;
	struct FProbe
	{
		FVector Offset;
		double Radius;
	};
	const FProbe Probes[]={
		{{.70,0.,.09},.09}, {{.849,0.,.151},.09}, {{.91,0.,.30},.09}, {{.849,0.,.449},.09},
		{{.70,0.,.51},.09}, {{.551,0.,.449},.09}, {{.49,0.,.30},.09}, {{.551,0.,.151},.09},
		{{-.70,0.,.105},.105}, {{-.551,0.,.166},.105}, {{-.49,0.,.315},.105}, {{-.551,0.,.464},.105},
		{{-.70,0.,.525},.105}, {{-.849,0.,.464},.105}, {{-.91,0.,.315},.105}, {{-.849,0.,.166},.105},
		{{-.19,0.,.40},.232}, {{.15,0.,.44},.238}, {{.09,0.,.79},.212},
		{{-.32,0.,.72},.15}, {{-.68,0.,.82},.135}, {{.50,0.,.76},.155},
		{{.24,.35,1.11},.070}, {{.24,-.35,1.11},.070},
		{{.39,.39,1.34},.078}, {{.39,-.39,1.34},.078}
	};
	constexpr int32 Wheels=16;
	FVector Arm(const FQuat& Q,const FProbe& Probe)
	{
		return Q.RotateVector(Probe.Offset-FVector(0.,0.,Height));
	}

	// Impulse per unit mass. Approximate principal moments divided by mass
	// (m^2). The free-flight approximation neglects gyroscopic precession.
	FVector InvI(const FQuat& Q,FVector Torque)
	{
		return Q.RotateVector(Q.UnrotateVector(Torque)*FVector(1./.14,1./.36,1./.31));
	}
	FQuat Turn(FQuat Q,FVector W,double Dt)
	{
		const double Speed=W.Size();
		return Speed<1.e-9 ? Q : (FQuat(W/Speed,Speed*Dt)*Q).GetNormalized();
	}

	// In free flight, narrow the first intersecting tread or frame probe to
	// within 1/128 of a substep. Evaluate actual triangle support each time,
	// rather than extending one deck plane across a bank or a bridge edge.
	double Touchdown(FVector Center,FQuat Q,FVector V,FVector W,double Dt)
	{
		double First=Dt;
		const FQuat Future=Turn(Q,W,Dt);
		for (const auto& Probe:Probes)
		{
			auto Contact=[&](double T,const FQuat& R)
			{
				const FVector P=Center+V*T+Arm(R,Probe);
				const auto Surface=CountySurface::Query(P,R.GetAxisX(),{});
				return Surface.bValid && (P.Z-Surface.Z)*Surface.Normal.Z<=Probe.Radius;
			};
			if (!Contact(Dt,Future)) continue;
			double Lo=0.,Hi=Dt;
			for (int32 I=0;I<7;++I)
			{
				const double Mid=(Lo+Hi)*.5;
				if (Contact(Mid,Turn(Q,W,Mid))) Hi=Mid;
				else Lo=Mid;
			}
			First=FMath::Min(First,Hi);
			if (Lo==0.) break;
		}
		return First;
	}

	struct FConstraint
	{
		FVector ArmM, Normal, FrictionImpulse=FVector::ZeroVector;
		double Depth=0., Mu=0., Target=0., NormalImpulse=0.;

		double InverseMass(const FQuat& Q,FVector Axis) const
		{
			const FVector Torque=ArmM.Cross(Axis);
			return 1.+Torque.Dot(InvI(Q,Torque));
		}

		// Accumulated projected impulses allow neighbouring contacts to
		// redistribute support. Restitution is set only once on approach.
		void Solve(const FQuat& Q,FVector& V,FVector& W)
		{
			const double Closing=Target-(V+W.Cross(ArmM)).Dot(Normal);
			const double Delta=FMath::Max(-NormalImpulse,Closing/InverseMass(Q,Normal));
			NormalImpulse+=Delta;
			V+=Normal*Delta;
			W+=InvI(Q,ArmM.Cross(Normal*Delta));

			const FVector Slip=FVector::VectorPlaneProject(V+W.Cross(ArmM),Normal);
			const FVector NewImpulse=(FrictionImpulse-Slip/InverseMass(Q,Slip.GetSafeNormal())).GetClampedToMaxSize(Mu*NormalImpulse);
			const FVector Change=NewImpulse-FrictionImpulse;
			V+=Change;
			W+=InvI(Q,ArmM.Cross(Change));
			FrictionImpulse=NewImpulse;
		}
	};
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

FTransform FCrashBody::Root() const
{
	return FTransform(Orientation,100.*(Center+Orientation.GetAxisZ()*CrashModel::RootOffset));
}

void FCrashBody::Strand(EStop Why)
{
	bStranded=bCrashed=true;
	bLanded=false;
	Velocity=Omega=FVector::ZeroVector;
	Stop=Why;
}

void FCrashBody::Record(FVector PointM,FVector Normal,bool bObstacle,bool bGrass)
{
	const FVector AtPoint=Velocity+Omega.Cross(PointM-Center);
	const double Closing=FMath::Max(0.,-AtPoint.Dot(Normal));
	Impact=FMath::Max(Closing,Impact);
	const double Slip=FVector::VectorPlaneProject(AtPoint,Normal).Size();
	if (EventDelay<=0. && (Closing>1.1 || Slip>1.7))
	{
		Events[EventCount++%EventCapacity]={PointM,Closing,Slip,bObstacle,bGrass};
		EventDelay=.12;
	}
}

void FCrashBody::Strike(FVector PointM,FVector Normal)
{
	using namespace CrashModel;
	Normal=Normal.GetSafeNormal();
	if (Normal.IsNearlyZero() || Normal.ContainsNaN() || PointM.ContainsNaN()) return;
	Record(PointM,Normal,true);
	// Do not let a poor initial overlap manifold supply an unbounded lever.
	FConstraint Wall;
	Wall.ArmM=(PointM-Center).GetClampedToMaxSize(1.25);
	Wall.Normal=Normal;
	Wall.Mu=.29;
	const double Approach=-(Velocity+Omega.Cross(Wall.ArmM)).Dot(Normal);
	if (Approach>1.5) Wall.Target=FMath::Min(2.5,.12*Approach);
	if (Approach>2.4) bCrashed=true;
	for (int32 Iter=0;Iter<4;++Iter) Wall.Solve(Orientation,Velocity,Omega);
	if (Omega.SizeSquared()>16.) bCrashed=true;
}

void FCrashBody::Move(AActor& Bike,double Dt)
{
	using namespace CrashModel;
	auto* World=Bike.GetWorld();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(CrashBody),false,&Bike);
	// A broad phase encompassing the compounds at both ends makes open
	// ground cheap. The deck responds only to Visibility and is handled by
	// Ground. Obstructions respond to Pawn independently of graphics LOD.
	const double Radius=1.27+Velocity.Size()*Dt;
	if (!World->OverlapBlockingTestByChannel(Center*100.,FQuat::Identity,ECC_Pawn,
		FCollisionShape::MakeSphere(float(Radius*100.)),Query))
	{
		Orientation=Turn(Orientation,Omega,Dt);
		Center+=Velocity*Dt;
		return;
	}

	// Conservative limit at obstacle corners: keep any unresolved motion
	// for the next step rather than advancing through a fifth impact.
	for (int32 Attempt=0;Attempt<4 && Dt>1.e-7;++Attempt)
	{
		const FVector End=Center+Velocity*Dt;
		const FQuat Future=Turn(Orientation,Omega,Dt);
		double First=1., Penetration=0.;
		FVector Normal=FVector::ZeroVector;
		const FProbe* Contact=nullptr;
		for (const auto& Probe:Probes)
		{
			const FVector A=Center+Arm(Orientation,Probe);
			const FVector B=End+Arm(Future,Probe);
			FHitResult Hit;
			if (!World->SweepSingleByChannel(Hit,A*100.,B*100.,FQuat::Identity,ECC_Pawn,
				FCollisionShape::MakeSphere(float(100.*Probe.Radius)),Query)) continue;
			// Ignore an initial tangent or separating sweep at zero depth.
			const double Depth=Hit.bStartPenetrating ? .01*Hit.PenetrationDepth : 0.;
			if (Depth<=0. && (B-A).Dot(Hit.Normal)>=0.) continue;
			if (!Contact || Hit.Time<First || (Hit.Time==First && Depth>Penetration))
			{
				First=Hit.Time;
				Normal=Hit.Normal.GetSafeNormal();
				Penetration=Depth;
				Contact=&Probe;
			}
		}
		if (!Contact) { Center=End; Orientation=Future; return; }
		Center+=Velocity*(Dt*First);
		Orientation=Turn(Orientation,Omega,Dt*First);
		Strike(Center+Arm(Orientation,*Contact)-Normal*Contact->Radius,Normal);
		Center+=Normal*(FMath::Min(Penetration,.15)+Skin);
		Dt*=1.-First;
	}
}

void FCrashBody::Ground(double Dt)
{
	using namespace CrashModel;
	FConstraint Contacts[UE_ARRAY_COUNT(Probes)];
	int32 Count=0, GrassCount=0;
	GrassShare=0.f;
	bSupported=false;
	bool bTiresOnly=true;
	double Closing=0.;
	FVector Correction=FVector::ZeroVector;
	FVector Up=FVector::ZeroVector;
	const FVector Forward=Orientation.GetAxisX();
	for (int32 Index=0;Index<int32(UE_ARRAY_COUNT(Probes));++Index)
	{
		const auto& Probe=Probes[Index];
		const FVector Offset=Arm(Orientation,Probe);
		const FVector P=Center+Offset;
		const auto Surface=CountySurface::Query(P,Forward,{});
		if (Surface.Kind==CountySurface::EKind::Outside) return Strand(EStop::Outside);
		if (Surface.Kind==CountySurface::EKind::Water)
		{
			if (P.Z-Probe.Radius<Surface.Z-.12) return Strand(EStop::DeepWater);
			continue;
		}
		if (!Surface.bValid) continue;
		const FVector N=Surface.Normal;
		const double Depth=Probe.Radius-(P.Z-Surface.Z)*N.Z;
		if (Depth<0.) continue;
		auto& Hit=Contacts[Count++];
		Hit.ArmM=Offset-Probe.Radius*N;
		Hit.Normal=N;
		Hit.Depth=Depth;
		// Metal/plastic-on-ground sliding coefficient, not tire peak grip.
		Hit.Mu=FMath::Clamp(.21+.32*Surface.Grip,.28,.56);
		const double Speed=-(Velocity+Omega.Cross(Hit.ArmM)).Dot(N);
		Closing=FMath::Max(Closing,Speed);
		if (Speed>1.75) Hit.Target=FMath::Min(2.2,Speed*.15);
		const bool bGrass=Surface.Kind==CountySurface::EKind::Grass;
		if (bGrass) ++GrassCount;
		Record(Center+Hit.ArmM,N,false,bGrass);
		Up+=N;
		if (Index>=Wheels) bTiresOnly=false;
	}
	if (!Count) { QuietSeconds=0.; return; }
	GrassShare=float(GrassCount)/float(Count);
	bSupported=true;
	LastNormal=Up.GetSafeNormal();
	// Split position repair from velocity impulses. A second solver iteration
	// must not add energy, duplicate restitution or lift the bike per probe.
	for (int32 Iter=0;Iter<2;++Iter)
		for (int32 I=0;I<Count;++I)
		{
			const auto& C=Contacts[I];
			Correction+=C.Normal*FMath::Max(0.,C.Depth-C.Normal.Dot(Correction));
		}
	Center+=Correction.GetClampedToMaxSize(.20);

	if (!bCrashed && bTiresOnly && Closing<4.5 && Omega.SizeSquared()<16. &&
		Orientation.GetAxisZ().Dot(LastNormal)>.84 && FMath::Abs(Forward.Dot(LastNormal))<.25)
	{
		// A shallow crest landing returns tangential momentum to the rolling
		// tires. Never use sliding-body friction on a successful re-entry.
		Velocity-=LastNormal*FMath::Min(0.,Velocity.Dot(LastNormal));
		bLanded=true;
		return;
	}
	bCrashed=true;
	for (int32 Iter=0;Iter<8;++Iter)
		for (int32 I=0;I<Count;++I)
			Contacts[I].Solve(Orientation,Velocity,Omega);

	// Grounded rotational resistance models deformation and snagging.
	// Sleeping needs sustained valid support and a slope the contacts hold.
	Omega*=FMath::Exp(-1.55*Dt);
	const double Friction=Contacts[0].Mu;
	const bool Stable=LastNormal.Z>1./FMath::Sqrt(1.+Friction*Friction);
	QuietSeconds=Stable && Velocity.SizeSquared()<.0049 && Omega.SizeSquared()<.0225 ? QuietSeconds+Dt : 0.;
	if (QuietSeconds>=.45)
	{
		Velocity=Omega=FVector::ZeroVector;
		bSleeping=true;
	}
}

void FCrashBody::Step(AActor& Bike,double Dt)
{
	if (bSleeping || bLanded || bStranded) return;
	if (!FMath::IsFinite(Dt) || Dt<0. || Dt>1./120.+1.e-6 || Center.ContainsNaN() ||
		Velocity.ContainsNaN() || Omega.ContainsNaN() || !Orientation.IsNormalized() ||
		Velocity.SizeSquared()>250.*250. || Omega.SizeSquared()>150.*150.)
	{
		Strand(EStop::Invalid);
		return;
	}
	if (Dt<=0.) return;
	// At road speeds keep sample travel below 14 cm and angular chords
	// short, in addition to continuous obstacle sweeps. No catch-up queue.
	const int32 Steps=FMath::Clamp(FMath::CeilToInt((Velocity.Size()+1.27*Omega.Size())*Dt/.14),1,12);
	const double H=Dt/Steps;
	for (int32 I=0;I<Steps;++I)
	{
		EventDelay=FMath::Max(0.,EventDelay-H);
		const FVector Before=Center;
		Velocity.Z-=9.81*H;
		if (bCrashed)
		{
			Velocity*=FMath::Exp(-.002*Velocity.Size()*H);
			Omega*=FMath::Exp(-.28*H);
		}
		const double First=bSupported ? H : CrashModel::Touchdown(Center,Orientation,Velocity,Omega,H);
		Move(Bike,First);
		Ground(First);
		if (bCrashed && bSupported) Distance+=(Center-Before).Size();
		if (bLanded || bSleeping || bStranded) break;
		if (First<H)
		{
			const FVector Land=Center;
			Move(Bike,H-First);
			Ground(H-First);
			if (bCrashed && bSupported) Distance+=(Center-Land).Size();
		}
		if (bLanded || bSleeping || bStranded) break;
	}
}

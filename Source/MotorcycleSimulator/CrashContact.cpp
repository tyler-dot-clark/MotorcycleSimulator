#include "CrashGeometry.h"
#include "CountySurface.h"
#include "ExpansionBridge.h"
#include "CrashBrush.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace CrashModel
{
	using Material=CountySurface::EKind;
	using Event=FCrashBody::FEvent;

	static double Resistance(Part Piece,Material Ground)
	{
		const bool Tire=Piece==Part::FrontWheel || Piece==Part::RearWheel;
		const bool Edge=Piece==Part::Bar || Piece==Part::Fork;
		// Kinetic sliding at the *contact point*. A freely rolling tire pays
		// bearing and deformation loss separately and need not spend this budget.
		switch (Ground)
		{
		case Material::Grass: return Tire ? .48 : Edge ? .65 : Piece==Part::Mirror ? .51 : .43;
		case Material::Gravel: return Tire ? .54 : Edge ? .59 : Piece==Part::Mirror ? .44 : .37;
		case Material::Asphalt: return Tire ? .78 : Piece==Part::Mirror ? .40 : .51;
		case Material::Water: return .54; // sediment below the water
		default: return Tire ? .43 : .29; // obstacle
		}
	}

	// The spinning coordinate is the inertial rate at the axle. Remove that
	// torque component from the chassis when applying a tread impulse. This
	// partitions an external angular impulse exactly once between the two.
	struct FConstraint
	{
		Event E;
		FVector Tangent=FVector::ZeroVector, Axle=FVector::ZeroVector, SpinArm=FVector::ZeroVector;
		double* Spin=nullptr;
		double InvSpin=0., Depth=0., Mu=0., Target=0., Accum=0.;
		// Provisional trim impulse budgets in N s, scaled to the
		// solver's mass-normalized units. Limit accumulated normal load,
		// never individual solver iterations. Friction uses the same load.
		static constexpr double MirrorNs=30., BarNs=260.;
		uint8 TrimBit=0;
		double Limit=TNumericLimits<double>::Max();
		void SetTrim(uint8 Bit,double Mass)
		{
			if (!Bit) return;
#if WITH_DEV_AUTOMATION_TESTS
			// Audio-only comparison against the saved, pre-yield film.
			static const bool CompareRigid=FParse::Param(FCommandLine::Get(),TEXT("CrashWeight")) &&
				FParse::Param(FCommandLine::Get(),TEXT("CrashFrames")) &&
				FParse::Param(FCommandLine::Get(),TEXT("RigidTrim"));
			if (CompareRigid) return;
#endif
			TrimBit=Bit;
			Limit=(Bit<4 ? MirrorNs : BarNs)/Mass;
		}
		void CheckTrim(FCrashBody& B)
		{
			if (TrimBit && Accum>=Limit-1.e-8)
			{
				B.YieldedTrim|=TrimBit;
				if (TrimBit>=4) B.YieldedTrim|=TrimBit>>2;
				E.bYielded=true;
			}
		}

		FVector Speed(const FCrashBody& B) const
		{
			return B.Velocity+B.Omega.Cross(E.ArmM)+(Spin ? *Spin-B.Omega.Dot(Axle) : 0.)*SpinArm;
		}

		void Init(FCrashBody& B,const FQuat& Q,FVector Point,FVector Arm,FVector Normal,Part Piece,Material Ground)
		{
			E.PointM=Point;
			E.ArmM=Arm;
			E.Normal=Normal;
			E.Time=B.Elapsed;
			E.Part=Piece;
			E.BeforeVelocity=B.Velocity;
#if WITH_DEV_AUTOMATION_TESTS
			E.BeforeSpin=B.Omega;
#endif
			using SurfaceType=FlintContact::ESurface;
			E.Material=Ground==Material::Grass ? SurfaceType::Turf : Ground==Material::Gravel ? SurfaceType::Gravel :
				Ground==Material::Water ? SurfaceType::Water : Ground==Material::Asphalt ? SurfaceType::Pavement : SurfaceType::Barrier;
			E.bObstacle=Ground==Material::None;
			E.bGrass=Ground==Material::Grass;
			E.bGravel=Ground==Material::Gravel;
			E.bBed=Ground==Material::Water;
			Mu=Resistance(Piece,Ground);
			if (Piece==Part::FrontWheel || Piece==Part::RearWheel)
			{
				const bool IsFront=Piece==Part::FrontWheel;
				Axle=Q.RotateVector(IsFront ? FQuat(Axis,B.SteeringRad).GetAxisY() : FVector::RightVector);
				Spin=IsFront ? &B.FrontSpin : &B.RearSpin;
				InvSpin=B.MassKg/(IsFront ? B.FrontInertia : B.RearInertia);
				const FVector Hub=(IsFront ? B.FrontHub : B.RearHub)-FVector(0.,0.,Height);
				// The beads approximate one smooth tire. A rotating wheel
				// cannot inject normal velocity at each bead transition.
				SpinArm=FVector::VectorPlaneProject(Axle.Cross(Arm-Q.RotateVector(Hub)),Normal);
			}
			const FVector Relative=Speed(B);
			E.NormalMps=FMath::Max(0.,-Relative.Dot(Normal));
			E.SlipMps=FVector::VectorPlaneProject(Relative,Normal).Size();
			if (E.bObstacle && E.NormalMps>1.5) Target=FMath::Min(2.5,E.NormalMps*.12);
			if (!E.bObstacle && E.NormalMps>1.75)
				Target=FMath::Min(2.2,E.NormalMps*(Ground==Material::Asphalt ? .15 : .085));
		}

		FVector Lever(FVector D) const { return E.ArmM.Cross(D)-Axle*SpinArm.Dot(D); }
		double InverseMass(const FQuat& Q,FVector D) const
		{
			const FVector Torque=Lever(D);
			return 1.+Torque.Dot(InvI(Q,Torque))+InvSpin*FMath::Square(SpinArm.Dot(D));
		}
		void Apply(FCrashBody& B,const FQuat& Q,FVector Delta)
		{
			const FVector Before=Speed(B);
			B.Velocity+=Delta;
			B.Omega+=InvI(Q,Lever(Delta));
			if (Spin) *Spin+=InvSpin*SpinArm.Dot(Delta);
			E.WorkJ+=.5*B.MassKg*Delta.Dot(Before+Speed(B));
		}
		void Solve(FCrashBody& B,const FQuat& Q)
		{
			const double Closing=Target-Speed(B).Dot(E.Normal);
			const double Delta=FMath::Clamp(Closing/InverseMass(Q,E.Normal),-Accum,Limit-Accum);
			Accum+=Delta;
			Apply(B,Q,E.Normal*Delta);

			// The axle has much less inertia than the chassis. Resolve the
			// rolling and lateral directions separately inside one friction disc.
			const FVector Slip=FVector::VectorPlaneProject(Speed(B),E.Normal);
			FVector Direction=FVector::VectorPlaneProject(SpinArm,E.Normal).GetSafeNormal();
			if (Direction.IsZero()) Direction=Slip.GetSafeNormal();
			if (Direction.IsZero()) Direction=Tangent.GetSafeNormal();
			for (const FVector& D : {Direction,E.Normal.Cross(Direction)})
			{
				const double Friction=Speed(B).Dot(D)/InverseMass(Q,D);
				const FVector Next=(Tangent-Friction*D).GetClampedToMaxSize(Mu*Accum);
				Apply(B,Q,Next-Tangent);
				Tangent=Next;
				if (!Spin) break;
			}
		}
		Event Result(double Mass) const
		{
			Event Out=E;
			Out.NormalNs=Accum*Mass;
			Out.TangentNs=Tangent.Size()*Mass;
			Out.bStrike=E.NormalMps>=.70 && Out.NormalNs>4.;
			return Out;
		}
	};

	// A bridge overhead is not a solid ceiling for an object in the river.
	// Support below water comes from the actual triangles of the excavated bed.
	static CountySurface::FHit Surface(FVector P,FVector Forward,double CenterZ,double* WaterLevel=nullptr)
	{
		for (const auto& Span:ExpansionBridge::Spans())
		{
			if (!Span.WetBounds.ExpandBy(20.).IsInsideOrOnXY(P)) continue;
			// Do not let a probe rising from below reach through the slab.
			// Resolve the surveyed bed independently of the local water skin.
			P.Z=FMath::Min(P.Z,CenterZ);
			auto Contact=CountySurface::Query(P,Forward,{});
			double Level;
			if (Contact.bValid && !Contact.Road.bValid && ExpansionBridge::WaterHeight(P,Level) && Contact.Z<Level)
			{
				Contact.Kind=Material::Water;
				if (WaterLevel) *WaterLevel=Level;
			}
			return Contact;
		}
		auto Hit=CountySurface::Query(P,Forward,{});
		if (Hit.bValid && CenterZ<Hit.Z-.08 && Hit.Road.bValid && !Hit.Road.bWorks &&
			Hit.Road.Edge>=0 && FCounty::Get().Edges[Hit.Road.Edge].bBridge)
		{
			// Reject a deck returned to an upward probe of an underpassing body.
			if (County::TerrainPoint(P,Hit.Z,Hit.Normal)) Hit.Kind=Hit.Z<County::WaterZ ? Material::Water : Material::Grass;
		}
		if (Hit.Kind==Material::Water) Hit.bValid=County::TerrainPoint(P,Hit.Z,Hit.Normal);
		return Hit;
	}
}

void FCrashBody::Record(FEvent Event)
{
	Impact=FMath::Max(Impact,Event.NormalMps);
	ContactJ+=Event.WorkJ;
	if (Event.NormalNs<.02 && !Event.bWater) return;
#if WITH_DEV_AUTOMATION_TESTS
	Event.AfterVelocity=Velocity;
	Event.AfterSpin=Omega;
#endif
	Events[EventCount++%EventCapacity]=Event;
	if (!Event.bWater)
	{
		SupportNs+=Event.NormalNs;
		const double Weight=Event.NormalNs/SupportNs;
		auto Blend=[&](float& Out,double Value){ Out+=float(Weight*(Value-Out)); };
		Blend(SlipMps,Event.SlipMps);
		Blend(GrassShare,Event.bGrass ? 1. : 0.);
		Blend(GravelShare,Event.bGravel ? 1. : 0.);
		using SurfaceType=FlintContact::ESurface;
		Blend(MetalShare,Event.Material==SurfaceType::Steel ? 1. : 0.);
	}
}

void FCrashBody::Strike(FVector PointM,FVector Normal,int32 ProbeIndex,const FHitResult* Obstacle)
{
	using namespace CrashModel;
	Normal=Normal.GetSafeNormal();
	if (Normal.IsNearlyZero() || Normal.ContainsNaN() || PointM.ContainsNaN()) return;
	const Part Piece=ProbeIndex>=0 && ProbeIndex<Count ? FShape(Current()).Probes[ProbeIndex].Kind : Part::Frame;
	FConstraint Wall;
	Wall.Init(*this,Orientation,PointM,(PointM-Center).GetClampedToMaxSize(Radius),Normal,Piece,Material::None);
	if (Piece==Part::Mirror || Piece==Part::Bar) Wall.SetTrim(FShape(Current()).Probes[ProbeIndex].TrimBit,MassKg);
	if (Obstacle)
	{
		const auto Core=UCrashScenery::Resolve(*Obstacle);
		Wall.E.Material=Core.Material;
		Wall.E.ObjectId=Core.Id;
		Wall.E.bTrunk=Core.bTrunk;
#if WITH_DEV_AUTOMATION_TESTS
		if (const auto* Mesh=Cast<UInstancedStaticMeshComponent>(Obstacle->GetComponent()))
		{
			FTransform Instance;
			if (Mesh->GetInstanceTransform(Obstacle->Item,Instance,true))
			{
				Wall.E.InstancePoint=Instance.InverseTransformPosition(100.*PointM)*.01;
				Wall.E.InstanceNormal=Instance.InverseTransformVectorNoScale(Normal);
			}
		}
#endif
	}
	if (Wall.E.NormalMps>2.4) bCrashed=true;
	for (int32 I=0;I<6;++I) Wall.Solve(*this,Orientation);
	Wall.CheckTrim(*this);
	Record(Wall.Result(MassKg));
	if (Omega.SizeSquared()>16.) bCrashed=true;
}

// Locate first support before integrating ground work. A shallow return
// consumes only the time before contact. Re-sample at every trial position.
double FCrashBody::Touchdown(double Dt,bool bGravity) const
{
	using namespace CrashModel;
	double First=Dt;
	const FShape Shape(Current());
	for (const auto& P : Shape.Probes)
	{
		if (P.TrimBit & YieldedTrim) continue;
		auto Contact=[&](double T)
		{
			const FQuat Q=Turn(Orientation,Omega,T);
			const FVector C=Center+Velocity*T-FVector(0.,0.,bGravity ? G*T*T : 0.);
			const FVector X=C+Q.RotateVector(P.Position);
			const auto Hit=Surface(X,Q.GetAxisX(),C.Z);
			return Hit.bValid && (X.Z-Hit.Z)*Hit.Normal.Z<=P.Radius;
		};
		if (!Contact(First)) continue;
		double Lo=0.,Hi=First;
		for (int32 I=0;I<8;++I)
		{
			const double Mid=(Lo+Hi)*.5;
			if (Contact(Mid)) Hi=Mid;
			else Lo=Mid;
		}
		First=Hi;
		if (Lo==0.) break;
	}
	return First;
}

void FCrashBody::Ground(double Dt)
{
	using namespace CrashModel;
	const FShape Shape(Current());
	FConstraint Contacts[Count];
	int32 Num=0;
	bSupported=false;
	bool TiresOnly=true;
	double Closing=0., Wet=0., Total=0., Deepest=0.;
	FVector WetPoint=Center;
	double WetLevel=County::WaterZ;
	FVector Up=FVector::ZeroVector;
	const FVector Forward=Orientation.GetAxisX();
	for (const auto& Probe : Shape.Probes)
	{
		const FVector Offset=Orientation.RotateVector(Probe.Position);
		const FVector P=Center+Offset;
		double Level=County::WaterZ;
		const auto Hit=Surface(P,Forward,Center.Z,&Level);
		if (Hit.Kind==Material::Outside) return Strand(EStop::Outside);
		const double R=Probe.Radius;
		const double Weight=R*R*R;
		Total+=Weight;
		if (Hit.Kind==Material::Water)
		{
			const double Depth=Level+R-P.Z;
			// Spherical cap volume divided by full sphere volume, in [0,1].
			Wet+=Weight*FMath::SmoothStep(0.,2.*R,Depth);
			if (Depth>Deepest) { WetPoint=P; WetLevel=Level; Deepest=Depth; }
		}
		if (!Hit.bValid || (Probe.TrimBit & YieldedTrim)) continue;
		const FVector N=Hit.Normal;
		const double Depth=R-(P.Z-Hit.Z)*N.Z;
		if (Depth<0.) continue;
		auto& C=Contacts[Num++];
		C.Init(*this,Orientation,P-R*N,Offset-R*N,N,Probe.Kind,Hit.Kind);
		C.SetTrim(Probe.TrimBit,MassKg);
		C.Depth=Depth;
		Closing=FMath::Max(Closing,C.E.NormalMps);
		Up+=N;
		if (!C.Spin) TiresOnly=false;
	}

	MaxDepthM=Deepest;
	Immersion=FMath::Clamp(Wet/Total,0.,1.);
	bWet=Deepest>0.;
	bSubmerged=Immersion>=.985;
	IntakeDepthM=0.;
	if (bWet)
	{
		const FVector Intake=Center+Orientation.GetAxisZ()*(.765-Height);
		double Level=County::WaterZ;
		if (Surface(Intake,Forward,Center.Z,&Level).Kind==Material::Water) IntakeDepthM=FMath::Max(0.,Level-Intake.Z);
		if (FirstWetSeconds<0.) FirstWetSeconds=Elapsed;
		DrySeconds=0.;
		WetSeconds+=Dt;
		if (Immersion>.10 || IntakeDepthM>.001) bCrashed=true;
		if (!bSplashed && Immersion>.012 && Velocity.SizeSquared()>1.)
		{
			bSplashed=true;
			++SplashCount;
			SplashPointM=FVector(WetPoint.X,WetPoint.Y,WetLevel);
			SplashMps=FMath::Max(0.,-Velocity.Z)+.40*Velocity.Size2D();
			FEvent Splash;
			Splash.Material=FlintContact::ESurface::Water;
			Splash.PointM=SplashPointM;
			Splash.ArmM=SplashPointM-Center;
			Splash.Time=Elapsed;
			Splash.NormalMps=SplashMps;
			Splash.SlipMps=Velocity.Size2D();
			Splash.bWater=Splash.bStrike=true;
			Record(Splash);
		}
		Water(Dt);
	}
	else
	{
		DrySeconds+=Dt;
		if (DrySeconds>.40) bSplashed=false;
	}

	if (!Num) { QuietSeconds=0.; return; }
	bSupported=true;
	LastNormal=Up.GetSafeNormal();
	const bool ReturnToRide=!bCrashed && TiresOnly && Closing<4.5 && Omega.SizeSquared()<16. &&
		Orientation.GetAxisZ().Dot(LastNormal)>.84 && FMath::Abs(Forward.Dot(LastNormal))<.25;
	if (!ReturnToRide)
	{
		bCrashed=true;
		// Two grip probes on one side can touch in the same ground solve.
		// Share one budget without changing the order of the rigid probes.
		double BarLoad[2]={};
		for (int32 Iter=0;Iter<8;++Iter)
			for (int32 I=0;I<Num;++I)
			{
				auto& C=Contacts[I];
				if (C.TrimBit<4) { C.Solve(*this,Orientation); continue; }
				double& Used=BarLoad[C.TrimBit==4 ? 0 : 1];
				Used-=C.Accum;
				C.Limit=FMath::Max(0.,FConstraint::BarNs/MassKg-Used);
				C.Solve(*this,Orientation);
				Used+=C.Accum;
			}
		for (int32 I=0;I<Num;++I)
		{
			auto& C=Contacts[I];
			if (C.TrimBit>=4) C.Limit=C.Accum+FConstraint::BarNs/MassKg-BarLoad[C.TrimBit==4 ? 0 : 1];
			C.CheckTrim(*this);
		}
	}
	// Split unilateral position repair from the velocity solve. On common
	// ground, lift by the deepest penetration only and account for its work.
	FVector Repair=FVector::ZeroVector;
	for (int32 Iter=0;Iter<2;++Iter)
		for (int32 I=0;I<Num;++I)
		{
			const auto& C=Contacts[I];
			if (C.TrimBit & YieldedTrim) continue;
			Repair+=C.E.Normal*FMath::Max(0.,C.Depth-C.E.Normal.Dot(Repair));
		}
	Repair=Repair.GetClampedToMaxSize(.20);
	Center+=Repair;
	RepairJ+=G*MassKg*Repair.Z;

	if (ReturnToRide)
	{
		// Hand a shallow return back to the tire solver. Do not charge a
		// slide, a second suspension impulse or a crash voice for this event.
		const double Incoming=FMath::Min(0.,Velocity.Dot(LastNormal));
		Velocity-=LastNormal*Incoming;
		ContactJ-=.5*MassKg*Incoming*Incoming;
		bLanded=true;
		return;
	}

	double Carry=0., Budget=0.;
	FVector Support=FVector::ZeroVector;
	const double Before=KineticJ();
	for (int32 I=0;I<Num;++I)
	{
		auto& C=Contacts[I];
		C.E.RepairM=(C.TrimBit & YieldedTrim) ? 0. : FMath::Max(0.,C.E.Normal.Dot(Repair));
		Record(C.Result(MassKg));
		Support+=C.Accum*C.E.Normal;
		Carry+=C.Accum;
		Budget+=C.Mu*C.Accum;
		if (C.Spin)
		{
			// Load-dependent deformation resistance. C.Accum is N·s/kg.
			const double Loss=C.E.bGrass ? .064 : C.E.bGravel ? .047 : .016;
			const double Brake=Loss*C.Accum*C.InvSpin*C.SpinArm.Size();
			*C.Spin-=FMath::Clamp(*C.Spin,-Brake,Brake);
		}
	}
	DampingJ+=KineticJ()-Before;
	if (Carry>1.e-9) LastNormal=Support.GetSafeNormal();
	const bool Stable=Carry>0. && LastNormal.Size2D()*Carry<=LastNormal.Z*Budget;
	QuietSeconds=Stable && Velocity.SizeSquared()<.0049 && Omega.SizeSquared()<.0225 ? QuietSeconds+Dt : 0.;
	if (QuietSeconds>=.45)
	{
		DampingJ-=KineticJ()-WheelJ();
		Velocity=Omega=FVector::ZeroVector;
		bSleeping=true;
		if (bSubmerged) Strand(EStop::DeepWater);
	}
}

#if WITH_DEV_AUTOMATION_TESTS
bool CrashModel::CheckFriction()
{
	// Synthetic planar fixture with a contact through the mass centre. Isolate
	// the limiting friction law from changes to lever arm and support polygon.
	auto Incline=[](double Grade)
	{
		FCrashBody B;
		const FVector Normal=FVector(Grade,0.,1.).GetSafeNormal();
		for (int32 I=0;I<120;++I)
		{
			B.Velocity.Z-=G/120.;
			FConstraint C;
			C.Init(B,FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector,Normal,Part::Frame,Material::Grass);
			C.Solve(B,FQuat::Identity);
		}
		return B.Velocity.Size();
	};
	const double Grip=Resistance(Part::Frame,Material::Grass);
	const double Steady=Incline(Grip-.1), Sliding=Incline(Grip+.1);

	FCrashBody B;
	B.FrontSpin=40.;
	B.Velocity={12.,0.,-.6};
	FConstraint Wheel;
	Wheel.Init(B,FQuat::Identity,FVector::ZeroVector,FVector(WheelDynamics::HalfSpanM,0.,-Height),FVector::UpVector,
		Part::FrontWheel,Material::Asphalt);
	const double Slip=Wheel.E.SlipMps;
	const FVector L=Momentum(B,FQuat::Identity);
	const FVector V=B.Velocity;
	for (int32 I=0;I<8;++I) Wheel.Solve(B,FQuat::Identity);
	const double DeltaL=(Momentum(B,FQuat::Identity)-L-B.MassKg*Wheel.E.ArmM.Cross(B.Velocity-V)).Size();

	UE_LOG(LogTemp,Display,TEXT("CrashForce grass hold %.3f grades %.3f %.3f speeds %.6f %.6f m/s rolling slip %.6f angular residual %.9f"),
		Grip,Grip-.1,Grip+.1,Steady,Sliding,Slip,DeltaL);
	return Steady<.001 && Sliding>.5 && Slip<1.e-7 && DeltaL<1.e-6 &&
		Resistance(Part::Bar,Material::Grass)>Grip &&
		Resistance(Part::Bar,Material::Gravel)>Resistance(Part::Frame,Material::Gravel);
}
#endif

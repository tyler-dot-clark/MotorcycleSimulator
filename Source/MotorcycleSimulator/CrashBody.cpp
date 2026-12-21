#include "CrashBody.h"
#include "CrashGeometry.h"

void FCrashBody::Strand(EStop Why)
{
	bStranded=bCrashed=true;
	bLanded=false;
	Velocity=Omega=FVector::ZeroVector;
	Stop=Why;
}

void FCrashBody::Water(double Dt)
{
	// Bounded submerged-fraction proxy for a vented bike, not a sealed hull.
	// Displaced water tops out well below the vehicle's mass. Drag uses an
	// exponential decay so a fast entry cannot reverse in a single slice.
	const double Exposure=Dt*Immersion;
	const double Before=KineticJ();
	Velocity.Z+=CrashModel::G*.41*Exposure;
	const double Pushed=KineticJ();
	BuoyancyJ+=Pushed-Before;
	Velocity*=FMath::Exp(-(1.7+.50*Velocity.Size())*Exposure);
	Omega*=FMath::Exp(-3.8*Exposure);
	const double SpinDrag=FMath::Exp(-3.*Exposure);
	FrontSpin*=SpinDrag;
	RearSpin*=SpinDrag;
	DragJ+=KineticJ()-Pushed;
}

void FCrashBody::Damp(double Dt)
{
	const double Before=KineticJ();
	if (bCrashed)
	{
		Velocity*=FMath::Exp(-.002*Velocity.Size()*Dt);
		Omega*=FMath::Exp(-.09*Dt);
	}
	const double Coasting=FMath::Exp(-(bCrashed ? .20 : .08)*Dt);
	FrontSpin*=Coasting;
	RearSpin*=Coasting;
	DampingJ+=KineticJ()-Before;
}

void FCrashBody::Step(AActor& Bike,double Dt,bool bGravity)
{
	using namespace CrashModel;
	SupportNs=0.;
	GrassShare=GravelShare=MetalShare=SlipMps=0.f;
	WoodShare=StoneShare=BarrierShare=0.f;
	if (bLanded || (bStranded && !bSleeping)) return;
	auto Safe=[&]()
	{
		return !Center.ContainsNaN() && !Velocity.ContainsNaN() && !Omega.ContainsNaN() &&
			Orientation.IsNormalized() && FMath::IsFinite(FrontSpin+RearSpin) &&
			Velocity.SizeSquared()<=250.*250. && Omega.SizeSquared()<=150.*150.;
	};
	if (!FMath::IsFinite(Dt) || Dt<0. || Dt>1./120.+1.e-6 || !Safe()) return Strand(EStop::Invalid);
	RemainingSeconds=0.;
	if (Dt==0.) return;
	if (bSleeping)
	{
		// Coasting rotors can outlast the chassis motion. The sleeping pose
		// stays fixed, without residual water force or repeated impacts.
		const double Scale=FMath::Exp(-(.45+3.*Immersion)*Dt);
		const double Before=WheelJ();
		FrontSpin*=Scale;
		RearSpin*=Scale;
		DampingJ+=WheelJ()-Before;
		return;
	}
	RemainingSeconds=Dt;
	// Bound ground probe travel and the angular chord error between sweeps.
	// No unbounded catch-up. Split once more at earliest terrain contact.
	const int32 Needed=FMath::CeilToInt((Velocity.Size()+Radius*Omega.Size())*Dt/.14);
	const int32 Steps=FMath::Clamp(Needed,1,12);
	if (Needed>Steps) ++Exhausted;
	const double H=Dt/Steps;
	auto Integrate=[&](double Slice)
	{
		const FVector Before=Center;
		if (bGravity)
		{
			const double Z=Velocity.Z;
			Velocity.Z-=G*Slice;
			GravityJ+=.5*MassKg*(Velocity.Z-Z)*(Velocity.Z+Z);
		}
		Damp(Slice);
		Move(Bike,Slice);
		if (!Safe()) return Strand(EStop::Invalid);
		Ground(Slice);
		if (!Safe()) return Strand(EStop::Invalid);
		if (bCrashed && bSupported) Distance+=(Center-Before).Size();
		RemainingSeconds=FMath::Max(0.,RemainingSeconds-Slice);
	};
	for (int32 I=0;I<Steps;++I)
	{
		const double First=bSupported ? H : Touchdown(H,bGravity);
		Integrate(First);
		if (bLanded || bSleeping || bStranded) return;
		if (First<H) Integrate(H-First);
		if (bLanded || bSleeping || bStranded) return;
	}
	RemainingSeconds=0.;
}

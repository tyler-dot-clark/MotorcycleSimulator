#pragma once

#include "CrashBody.h"

namespace CrashModel
{
#if WITH_DEV_AUTOMATION_TESTS
	bool CheckFriction();
#endif
	using Part=FCrashBody::EPart;
	using Snapshot=FCrashBody::FSnapshot;
	constexpr double Height=.57, RootOffset=.96-Height;
	constexpr double G=9.81, Skin=.001;
	constexpr double Radius=1.29; // enclosing radius including full fork travel
	inline const FVector Head(WheelDynamics::SteeringXM,0.,1.), Front(WheelDynamics::HalfSpanM,0.,.30),
		Rear(-WheelDynamics::HalfSpanM,0.,.315), Pivot(WheelDynamics::SwingPivotXM,0.,.40);
	inline const FVector Axis=(Head-Front).GetSafeNormal();

	// Local SI coordinates from BikeVisuals. The bars and mirrors rotate about
	// the same inclined axis as the fork. Tread beads overlap on each ring.
	struct FProbe
	{
		FVector Position;
		double Radius;
		Part Kind;
		uint8 TrimBit=0;
	};
	constexpr int32 Beads=12;
	inline const FProbe Chassis[]={
		{{-.19,0.,.40},.232,Part::Frame}, {{.15,0.,.44},.238,Part::Frame},
		{{.09,0.,.79},.212,Part::Frame}, {{-.32,0.,.72},.15,Part::Frame},
		{{-.68,0.,.82},.135,Part::Frame}, {{-.49,0.,.77},.145,Part::Frame},
		{{.50,0.,.76},.155,Part::Fork}, {{.61,0.,.54},.129,Part::Fork},
		{{.24,.37,1.11},.042,Part::Bar}, {{.24,-.37,1.11},.042,Part::Bar},
		{{.285,.26,1.13},.075,Part::Bar}, {{.285,-.26,1.13},.075,Part::Bar},
		{{.39,.39,1.34},.070,Part::Mirror}, {{.39,-.39,1.34},.070,Part::Mirror}
	};
	constexpr int32 Count=2*Beads+UE_ARRAY_COUNT(Chassis);
	struct FShape
	{
		FProbe Probes[Count];
		explicit FShape(const Snapshot& S)
		{
			const FQuat Bars(Axis,S.SteeringRad);
			for (int32 I=0; I<Beads; ++I)
			{
				const double A=2.*UE_DOUBLE_PI*I/Beads;
				const FVector D(FMath::Sin(A),0.,-FMath::Cos(A));
				Probes[I]={S.FrontHub+Bars.RotateVector(.232*D),.068,Part::FrontWheel};
				Probes[Beads+I]={S.RearHub+.225*D,.09,Part::RearWheel};
			}
			for (int32 I=2*Beads; I<Count; ++I)
			{
				auto& P=Probes[I];
				P=Chassis[I-2*Beads];
				P.Position.X+=P.Kind==Part::Frame ? WheelDynamics::RigShiftM : -WheelDynamics::RigShiftM;
				// Bits 0/1 are mirror stalks. Grip and control pod share one
				// load path on each side, bits 2/3. Identity precedes steering.
				if (P.Kind==Part::Mirror) P.TrimBit=P.Position.Y>0. ? 1 : 2;
				if (P.Kind==Part::Bar) P.TrimBit=P.Position.Y>0. ? 4 : 8;
				if (P.Kind!=Part::Frame) P.Position=Head+Bars.RotateVector(P.Position-Head);
			}
			for (auto& P : Probes) P.Position.Z-=Height;
		}
	};

	inline FVector InvI(const FQuat& Q,FVector TorquePerKg)
	{
		return Q.RotateVector(Q.UnrotateVector(TorquePerKg)/FCrashBody::InertiaPerKg());
	}
	inline FVector SpinMomentum(const FCrashBody& B,const FQuat& Q)
	{
		const FVector FrontAxis=FQuat(Axis,B.SteeringRad).GetAxisY();
		return Q.RotateVector(FrontAxis*(B.FrontSpin*B.FrontInertia)+FVector::RightVector*(B.RearSpin*B.RearInertia));
	}
	inline FVector Momentum(const FCrashBody& B,const FQuat& Q)
	{
		return Q.RotateVector(Q.UnrotateVector(B.Omega)*FCrashBody::InertiaPerKg())*B.MassKg+SpinMomentum(B,Q);
	}
	inline FQuat Turn(FQuat Q,FVector W,double Dt)
	{
		const double Speed=W.Size();
		return Speed<1.e-9 ? Q : (FQuat(W/Speed,Speed*Dt)*Q).GetNormalized();
	}
}

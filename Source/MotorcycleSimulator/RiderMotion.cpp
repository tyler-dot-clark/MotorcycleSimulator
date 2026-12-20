#include "RiderMotion.h"
#include "RiderAirflow.h"
#include "CoreMinimal.h"
#include "RiderBalance.h"

namespace RiderMotionTuning
{
	// Internal presentation estimates. Retain critical damping when tuning Hz.
	constexpr double TorsoHz=2.45, NeckHz=3.6, VerticalHz=4.2, FieldHz=2.;
	constexpr double SurgeCmPerAccel=.32;   // cm per m/s²
	constexpr double TorsoFraction=.24;     // visible share of unbraced travel
	constexpr double SideCmPerAccel=.33;
	constexpr double VerticalFraction=.72; // inertial share of seat acceleration
	constexpr double WindSetbackCm=3.7, TuckCm=1.25, GustCm=.48;
	constexpr double WindStartMps=8., WindFullMps=FRiderAirflow::ReferenceMps, MaxFovDeg=3.2;
	constexpr double MaxSurgeCm=8., MaxSwayCm=2.6, MaxBounceCm=2.4;
	constexpr double MaxNodDeg=1.55, MaxBankDeg=.75;
	// Voluntary posture is deliberately slower than bracing and throttle transients.
	constexpr double PostureHz=.70, BeginTuckMps=42.*.44704, FullTuckMps=100.*.44704;
	constexpr double ReachCm=13.8, LowerCm=6.2;
	constexpr double SharedReachCm=7., SharedLowerCm=2.4;
	// Front wheel landing after supported lift. The soft rebound is restricted
	// to this response. All continuous helmet channels stay critically damped.
	constexpr double GroundSeconds=.060, MinLiftSeconds=.060, MinGapM=.015;
	constexpr double MinClosingMps=.15, FullClosingMps=1.80, FullGapM=.11;
	constexpr double LoadWindowSeconds=.035, RearmSeconds=.45;
	constexpr double LandingHz=2.2, LandingDamping=.56, MaxLandingCm=3.6;
	constexpr double ImpulseCmPerSec=89., ForwardFraction=.62, NodDegPerCm=.50;
	static_assert(PostureHz>0. && BeginTuckMps>0. && FullTuckMps>BeginTuckMps);
	static_assert(LandingHz>0. && LandingDamping>0. && LandingDamping<1.);
	static_assert(WindFullMps>WindStartMps && WindStartMps>=0.);
	static_assert(NeckHz>0. && TorsoHz>0. && VerticalHz>0. && FieldHz>0.);
}

double FRiderMotion::FSpring::Update(double Dt,double Hz,double Target,double Limit)
{
	// Exact critically damped solution for a fixed target during this step.
	const double W=2.*UE_DOUBLE_PI*Hz;
	const double Decay=FMath::Exp(-W*Dt);
	Target=FMath::Clamp(Target,-Limit,Limit);
	const double Error=Position-Target;
	const double Change=(Velocity+W*Error)*Dt;
	Position=Target+(Error+Change)*Decay;
	Velocity=(Velocity-W*Change)*Decay;
	if (FMath::Abs(Position)>=Limit)
	{
		Position=FMath::Clamp(Position,-Limit,Limit);
		if (Velocity*Position>0.) Velocity=0.;
	}
	return Position;
}

void FRiderMotion::Reset()
{
	*this=FRiderMotion{};
}

void FRiderMotion::Pause()
{
	// The frozen image is the initial condition on resume. Discard all
	// momentum and derivative history without snapping the lens back.
	Surge.Velocity=Sway.Velocity=Bounce.Velocity=0.;
	Nod.Velocity=Bank.Velocity=Field.Velocity=0.;
	Posture.Velocity=LandingRate=0.;
	SupportedSeconds=LiftSeconds=PeakGapM=PreviousClosing=0.;
	Result.TouchdownAge=-1.;
	Result.Touchdown=Result.ClosingMps=0.;
	bHasSample=false;
	PreviousVertical=PreviousSide=PreviousAccel=0.;
}

void FRiderMotion::UpdateLanding(double Dt,const FWheelState& W)
{
	using namespace RiderMotionTuning;
	if (Result.TouchdownAge>=0.) Result.TouchdownAge+=Dt;

	// Exact free response to the preceding contact impulses. Damping leaves
	// one small opposite excursion as the rider extends their arms again.
	double& Depth=Result.LandingCm;
	if (Depth!=0. || LandingRate!=0.)
	{
		constexpr double Natural=2.*UE_DOUBLE_PI*LandingHz;
		constexpr double Loss=LandingDamping*Natural;
		const double Osc=FMath::Sqrt(Natural*Natural-Loss*Loss);
		const double Decay=FMath::Exp(-Loss*Dt);
		const double C=Decay*FMath::Cos(Osc*Dt), S=Decay*FMath::Sin(Osc*Dt)/Osc;
		const double Next=(C+Loss*S)*Depth+S*LandingRate;
		LandingRate=(C-Loss*S)*LandingRate-Natural*Natural*S*Depth;
		Depth=FMath::Clamp(Next,-MaxLandingCm,MaxLandingCm);
		if (Depth!=Next && Depth*LandingRate>0.) LandingRate=0.;
		if (FMath::Abs(Depth)<.0001 && FMath::Abs(LandingRate)<.001) Depth=LandingRate=0.;
	}

	// The coupled fork velocity is in world space. Reconstruct the front
	// spring's ground rate from the center and road offsets, removing grade.
	const FWheelEnd& F=W.Front;
	const double FrontZ=.5*(F.RoadZ-F.RoadOffsetM+W.Rear.RoadZ-W.Rear.RoadOffsetM)+F.RoadOffsetM;
	const double Closing=FMath::Clamp((FrontZ-PreviousFrontZ)/Dt-F.VerticalMps,0.,8.);
	PreviousFrontZ=FrontZ;
	if (!W.bInitialized || !W.Rear.bContact)
	{
		SupportedSeconds=LiftSeconds=PeakGapM=PreviousClosing=0.;
		return;
	}
	if (!F.bContact)
	{
		if (SupportedSeconds>=GroundSeconds)
		{
			LiftSeconds+=Dt;
			PeakGapM=FMath::Max(PeakGapM,F.GapM);
			PreviousClosing=Closing;
		}
		else SupportedSeconds=0.;
		return;
	}

	// Contact has already decelerated the fork in this sample. Include
	// the last unloaded sample to retain the incoming approach speed.
	const double Incoming=FMath::Max(PreviousClosing,Closing);
	if (LiftSeconds>=MinLiftSeconds && PeakGapM>=MinGapM && Incoming>MinClosingMps &&
		(Result.TouchdownAge<0. || Result.TouchdownAge>=RearmSeconds))
	{
		Result.TouchdownAge=Result.Touchdown=0.;
		Result.ClosingMps=Incoming;
	}
	if (Result.TouchdownAge>=0. && Result.TouchdownAge<=LoadWindowSeconds)
	{
		// A long, gently lowered wheelie should still have a soft landing.
		// Admit only increases in measured severity as the fork takes load.
		const double SpeedWeight=FMath::SmoothStep(MinClosingMps,FullClosingMps,Result.ClosingMps);
		const double Stroke=FMath::SmoothStep(.15,1.65,F.TravelRate);
		const double Force=FMath::SmoothStep(500.,4500.,F.LoadN);
		const double LiftWeight=.55+.45*FMath::SmoothStep(MinGapM,FullGapM,PeakGapM);
		const double Severity=LiftWeight*(.6*SpeedWeight+.2*Stroke+.2*Force);
		if (Severity>Result.Touchdown)
		{
			LandingRate+=ImpulseCmPerSec*(Severity-Result.Touchdown);
			Result.Touchdown=Severity;
		}
	}
	if (LiftSeconds>0.) SupportedSeconds=0.;
	SupportedSeconds=FMath::Min(GroundSeconds,SupportedSeconds+Dt);
	LiftSeconds=PreviousClosing=0.;
	if (SupportedSeconds>=GroundSeconds) PeakGapM=0.;
}

void FRiderMotion::Step(double Dt,double SpeedMps,const FWheelState& W,const FBalanceState& B,bool bRevised)
{
	using namespace RiderMotionTuning;
	if (!FMath::IsFinite(Dt) || Dt<1.e-6 || Dt>.1 ||
		!FMath::IsFinite(SpeedMps+W.AccelMps2+W.TorsoM+W.PitchRate+W.HeaveRate+
			W.Front.RoadZ+W.Rear.RoadZ+W.Front.RoadOffsetM+W.Rear.RoadOffsetM+
			B.RollRad+B.RollRate+B.SideMps+B.YawRate+W.SideGravity) ||
		(bRevised && !FMath::IsFinite(W.RiderShift+W.Front.GapM+W.Front.VerticalMps+
			W.Front.LoadN+W.Front.TravelRate)))
	{
		Reset();
		return;
	}
	const double Speed=FMath::Min(80.,FMath::Abs(SpeedMps));
	const double Moving=FMath::SmoothStep(0.,2.5,Speed);
	const double Supported=W.bInitialized && (W.Front.bContact || W.Rear.bContact) ? Moving : 0.;

	// StepCoupled adds the previous longitudinal acceleration projected onto
	// this step's grade to its world vertical rate. Subtract that exact term.
	// Differencing speed * slope instead would kick the eye at terrain seams.
	const double GradeSin=FMath::Clamp(((W.Front.RoadZ-W.Front.RoadOffsetM)
		-(W.Rear.RoadZ-W.Rear.RoadOffsetM))/WheelDynamics::WheelbaseM,-1.,1.);
	const double VerticalAccel=bHasSample ? (W.HeaveRate-PreviousVertical)/Dt-PreviousAccel*GradeSin : 0.;
	const double SideAccel=bHasSample ? (B.SideMps-PreviousSide)/Dt : 0.;
	PreviousSide=B.SideMps;
	PreviousVertical=W.HeaveRate;
	PreviousAccel=W.AccelMps2;
	bHasSample=W.bInitialized && (W.Front.bContact || W.Rear.bContact);

	// Residual force across the rider tends to zero in a balanced bank.
	const double Lateral=FMath::Clamp(SideAccel+SpeedMps*B.YawRate-W.SideGravity,-14.,14.);
	const double Across=9.81*FMath::Sin(B.RollRad)-Lateral*FMath::Cos(B.RollRad);
	const double RollRate=FMath::Clamp(B.RollRate,-2.,2.);
	const double PitchRate=FMath::Clamp(W.PitchRate,-2.,2.);
	// Use the actual signed change of road speed and the existing bracing
	// displacement. RiderShift itself is already applied at the eye anchor.
	const double Accel=FMath::Clamp(W.AccelMps2,-13.,13.);
	const double LagCm=100.*TorsoFraction*FMath::Clamp(W.TorsoM,-.17,.17);
	const double ForeAft=LagCm-SurgeCmPerAccel*Accel;

	// Dynamic pressure sets the steady setback. Turbulence is smooth in
	// travelled distance, deterministic across differing render cadences.
	const double Target=FMath::SmoothStep(BeginTuckMps,FullTuckMps,SpeedMps);
	Result.Tuck=bRevised ? FMath::Clamp(Posture.Update(Dt,PostureHz,Target,1.),0.,1.) : 0.;
	const auto Flow=FRiderAirflow::Sample(Speed,Result.Tuck);
	const double AirMps=bRevised ? Flow.Airspeed*WindFullMps : Speed;
	const double Dynamic=FMath::Clamp((AirMps*AirMps-WindStartMps*WindStartMps)/
		(WindFullMps*WindFullMps-WindStartMps*WindStartMps),0.,1.);
	const double Pressure=Dynamic*Flow.Exposure;
	DistanceM+=Speed*Dt;
	if (DistanceM>=6144.) DistanceM-=6144.; // whole periods at all three scales
	const double Gust=Dynamic*Flow.Turbulence*GustCm;
	const double VerticalGust=Gust*(FMath::PerlinNoise1D(float(DistanceM/12.))+
		.45*FMath::PerlinNoise1D(float(DistanceM/4.+71.)));
	const double SideGust=Gust*FMath::PerlinNoise1D(float(DistanceM/8.+37.));

	// A base acceleration deflects a sprung head opposite to the seat.
	// Pitch and roll rates briefly oppose the original rigid camera arc.
	constexpr double Omega=2.*UE_DOUBLE_PI*VerticalHz;
	const double Recoil=-100.*VerticalFraction*FMath::Clamp(VerticalAccel,-22.,22.)/(Omega*Omega);
	Result.ForwardCm=Surge.Update(Dt,TorsoHz,Supported*(ForeAft+1.4*PitchRate)-WindSetbackCm*Pressure,MaxSurgeCm);
	Result.RightCm=Sway.Update(Dt,NeckHz,Supported*(SideCmPerAccel*Across-1.5*RollRate)+SideGust,MaxSwayCm);
	Result.UpCm=Bounce.Update(Dt,VerticalHz,Supported*(Recoil-.11*FMath::Abs(ForeAft))-TuckCm*Pressure+VerticalGust,MaxBounceCm);
	Result.PitchDeg=Nod.Update(Dt,NeckHz,Supported*(.11*Accel-.10*LagCm-.72*PitchRate)+.16*VerticalGust,MaxNodDeg);
	Result.RollDeg=Bank.Update(Dt,NeckHz,Supported*(.052*Across-.46*RollRate)+.13*SideGust,MaxBankDeg);
	const double FieldTarget=MaxFovDeg*FMath::SmoothStep(WindStartMps,WindFullMps+4.,Speed);
	Result.FovDeg=Field.Update(Dt,FieldHz,FieldTarget,MaxFovDeg);
	if (!bRevised) return;

	// Airspeed proxy only. Brief interruptions in drive do not prompt
	// the rider to sit up. Share some reach with the existing manual
	// shift at the helmet anchor without writing to the physical posture.
	const double ForwardShift=FMath::Clamp(W.RiderShift,0.,1.);
	Result.ForwardCm+=Result.Tuck*(ReachCm-SharedReachCm*ForwardShift);
	Result.UpCm-=Result.Tuck*(LowerCm-SharedLowerCm*ForwardShift);

	UpdateLanding(Dt,W);
	Result.UpCm-=Result.LandingCm;
	Result.ForwardCm+=ForwardFraction*Result.LandingCm;
	Result.PitchDeg-=NodDegPerCm*Result.LandingCm;
}

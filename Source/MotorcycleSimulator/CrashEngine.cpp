#include "CrashEngine.h"
#include "ManualDrive.h"

namespace CrashIgnition
{
	// Provisional simulator settings. No Yamaha switch calibration is assumed.
	constexpr double Dt=FEngineModel::StepSeconds;
	constexpr double TripDegrees=67.5, ReleaseDegrees=61., FilterSeconds=.04, DelaySeconds=.5;
	constexpr double WetStartM=.02, WetFullM=.14, FloodSeconds=.24, DrainRate=1.5;
	constexpr double MaxResidualNm=1.5, WetDragNm=13., CompressionNm=18.;
	static_assert(ReleaseDegrees>0. && ReleaseDegrees<TripDegrees && TripDegrees<90.);
	static_assert(FilterSeconds>0. && DelaySeconds>=Dt && WetFullM>WetStartM && FloodSeconds>=Dt);
}

void FCrashEngine::Sample(const FQuat& Orientation,double IntakeDepthM)
{
	using namespace CrashIgnition;
	if (!bCommitted || Stop!=EStop::None) return;

	// Dot with world up avoids Euler wrapping at inversion. A new sensor
	// starts at the current pose, with no pre-crash time credited.
	static const double Trip=FMath::Cos(FMath::DegreesToRadians(TripDegrees));
	static const double Release=FMath::Cos(FMath::DegreesToRadians(ReleaseDegrees));
	static const double Alpha=1.-FMath::Exp(-Dt/FilterSeconds);
	const double Up=Orientation.GetAxisZ().Z;
	FilteredUp=bPrimed ? FMath::Lerp(FilteredUp,Up,Alpha) : Up;
	bPrimed=true;
	bOverturned=FilteredUp<=(bOverturned ? Release : Trip);
	OverturnSeconds=bOverturned ? OverturnSeconds+Dt : 0.;

	// Count an equivalent time at full depth. A wet tire or spray alone
	// cannot flood the intake. Brief wetting drains as the bike clears it.
	const double Rate=IntakeDepthM<WetStartM ? 0. :
		.35+.65*FMath::SmoothStep(WetStartM,WetFullM,IntakeDepthM);
	WaterSeconds=FMath::Clamp(WaterSeconds+Dt*(Rate>0. ? Rate : -DrainRate),0.,FloodSeconds);
	if (WaterSeconds>0.)
	{
		const double Dose=WaterSeconds/FloodSeconds;
		// Intermittent weak strokes, driven by the same dose as shaft load.
		Distress=Dose*(.72+.28*FMath::Sin(2.*UE_DOUBLE_PI*Dose*(1.4+1.3*Dose)));
	}
	else Distress=0.;
	if (WaterSeconds>=FloodSeconds-1.e-9) Stop=EStop::Water;
	else if (OverturnSeconds>=DelaySeconds-1.e-9) Stop=EStop::Turnover;
}

void FManualDrive::CommitCrash()
{
	if (CrashEngine.bCommitted) return;
	auto& S=State;
	CrashEngine.bCommitted=true;
	if (S.bKilled) CrashEngine.Stop=FCrashEngine::EStop::Manual;
	if (S.Gear && Settings.CapacityNm>0.f)
		CrashEngine.Engaged=FMath::Clamp(S.CapacityNm/Settings.CapacityNm,0.,1.);

	// Open the drive path without altering wheel or running crank speed.
	// A starter cannot finish cranking unattended.
	S.DriveNm=S.ClutchNm=S.CapacityNm=S.StarterNm=S.FrontNm=S.RearNm=S.RoadForceN=0.;
	S.SlipJ=S.BrakeJ=S.LimitJ=0.;
	S.ShiftSteps=S.CrankSteps=S.StallSteps=0;
	S.bLocked=S.bCut=false;
	S.bNeedClutch=S.Gear!=0;
	if (!S.bRunning) S.Omega=S.Rpm=0.;
	else S.Rpm=S.Omega*(30./UE_DOUBLE_PI);
}

void FManualDrive::StepCrash(const FQuat& Orientation,double IntakeDepthM)
{
	using namespace CrashIgnition;
	auto& S=State;
	if (!CrashEngine.bCommitted) return;
	if (S.bRunning)
	{
		CrashEngine.Sample(Orientation,IntakeDepthM);
		if (CrashEngine.Stop!=FCrashEngine::EStop::None)
		{
			// One Running -> Killed edge starts the recorded shutdown.
			// Keep integrating passive crank spin even on a sleeping body.
			S.bRunning=false;
			S.bKilled=true;
		}
	}
	S.IntakeDistress=S.bRunning ? float(CrashEngine.Distress) : 0.f;
	S.SlipRadSec=S.Gear ? S.Omega-S.Ratio*Wheels.Rear.Omega : 0.;
	// Only residual loss on the faster input side of the open clutch.
	// No backdrive, wheel torque or second contact solve under crash control.
	const double Residual=MaxResidualNm*CrashEngine.Engaged*FMath::Clamp(S.SlipRadSec/130.,0.,1.);
	S.IdleNm=S.bRunning ? Engine.IdleTorqueNm(S.Rpm,0.,S.IdleStep++)*(1.-S.IntakeDistress) : 0.;
	S.DragNm=S.Omega>0. ? Engine.DragNm(S.Rpm)+Residual+(S.bRunning ? WetDragNm*S.IntakeDistress : CompressionNm) : 0.;
	S.Omega=FMath::Max(0.,S.Omega+Dt*(S.IdleNm-S.DragNm)/Engine.InertiaKgM2);
	S.Rpm=S.Omega*(30./UE_DOUBLE_PI);
	// Only crank energy belongs to this disconnected model.
	S.StoredJ=.5*Engine.InertiaKgM2*S.Omega*S.Omega;
}

#include "ManualDrive.h"
#include "MT07Reference.h"

namespace ManualGearbox
{
	constexpr double RpmPerRadSec = 30. / UE_DOUBLE_PI;
	constexpr int32 ShiftDuration = 12, StallDuration = 12, StarterDuration = 36;

	void Process(FManualState& S, const FRiderCommands& Input, ERiderEvent Event, double V, double RearOmega, float Open)
	{
		if (!Input.bValid) return;
		if (Event == ERiderEvent::Start)
		{
			if (!S.bRunning && !S.CrankSteps && (!S.Gear || Input.Clutch >= Open))
			{
				S.CrankSteps = StarterDuration;
				S.bKilled = false;
				S.bStalled = false;
			}
			else ++S.Rejected;
			return;
		}
		// Full pedal strokes bypass neutral in motion. At walking speed use a
		// separate stroke through neutral in either direction.
		const bool bUp = Event == ERiderEvent::Up;
		int32 Target = S.Gear + (bUp ? 1 : -1);
		if (!S.Gear) Target = bUp ? 2 : 1;
		else if (V < 2. && ((S.Gear == 1 && bUp) || (S.Gear == 2 && !bUp))) Target = 0;
		if (Input.Clutch < Open || S.ShiftSteps || S.CrankSteps || (S.Gear == 1 && !bUp) || Target < 0 || Target > 6 ||
			(Target && FMath::Max(V, RearOmega * MT07::RadiusM) * MT07::RadPerMetre(Target) * RpmPerRadSec > 10000.))
		{
			++S.Rejected;
			return;
		}
		S.Gear = Target;
		S.ShiftSteps = ShiftDuration;
	}
}

void FManualDrive::ResetOff(bool bKilled)
{
	Reset();
	State.bRunning = false;
	State.bKilled = bKilled;
	State.Omega = State.Rpm = 0.;
}

void FManualDrive::Kill()
{
	if (CrashEngine.bCommitted && CrashEngine.Stop==FCrashEngine::EStop::None)
		CrashEngine.Stop=FCrashEngine::EStop::Manual;
	State.IntakeDistress=0.f;
	State.bKilled = true;
	State.bStalled = State.bRunning = State.bCut = State.bLocked = false;
	State.CrankSteps = State.StallSteps = State.ShiftSteps = 0;
	State.Omega = State.Rpm = State.DriveNm = State.ClutchNm = State.StarterNm = State.CapacityNm = 0.;
	State.bNeedClutch = State.Gear != 0;
}

void FManualDrive::Recover()
{
	// Even during the turnover delay or while upright after a hit, a
	// committed crash must return parked and wait for a fresh starter edge.
	if (CrashEngine.bCommitted) { ResetOff(true); return; }
	// Keep quick retries after riding or stalling. Repositioning must never
	// start a parked or killed bike, or turn an unfinished crank into a start.
	if (State.bRunning || State.bStalled) Reset();
	else ResetOff(State.bKilled);
}

double FManualDrive::Step(double V, const FRiderCommands& Input, TConstArrayView<ERiderEvent> Events)
{
	using namespace ManualGearbox;
	constexpr double Dt = FEngineModel::StepSeconds;
	FManualState& S = State;
	const FManualSettings& P = Settings;
	// Prioritize stop even for synthetic event spans or a fallen chassis.
	for (ERiderEvent Event : Events)
		if (Event == ERiderEvent::Kill) { Kill(); Events = {}; break; }
	if (CrashEngine.bCommitted) return V;
	if (bUseBalance && Balance.State.bFallen) return 0.;
	if (!FMath::IsFinite(V) || (!bCoupled && V < 0.)) { Recover(); return 0.; }
	if (!FMath::IsFinite(Input.RiderShift)) return Step(V,FRiderCommands{},Events);
	for (float Value : {Input.Throttle, Input.Clutch, Input.FrontBrake, Input.RearBrake})
	{
		if (!(Value >= 0.f && Value <= 1.f)) return Step(V, FRiderCommands{}, Events);
	}
	const float Open = FMath::Max(.8f, P.BitePull);
	if (!Input.bValid)
	{
		S.bNeedClutch = S.Gear != 0;
		S.CrankSteps = 0;
	}
	else if (Input.Clutch >= Open) S.bNeedClutch = false;
	for (ERiderEvent Event : Events)
	{
		Process(S, Input, Event, FMath::Abs(V), bUseWheels ? FMath::Abs(Wheels.Rear.Omega) : 0., Open);
	}
	if (S.CrankSteps && S.Gear && Input.Clutch < Open) S.CrankSteps = 0;
	const bool bStarting = S.CrankSteps > 0;
	const double U = Input.bValid && S.bRunning ? Input.Throttle : 0.;
	// Locked shafts decelerate more slowly with the reflected bike mass.
	// Halve the cut band while locked, without adding braking or forcing RPM.
	const double Resume = S.bLocked ? .5 * (Engine.CutRpm + Engine.ResumeRpm) : Engine.ResumeRpm;
	const bool bWasCut = S.bCut;
	S.bCut = S.bRunning && (bWasCut ? S.Rpm > Resume : S.Rpm >= Engine.CutRpm);
	if (S.bCut && !bWasCut) ++S.CutSerial;
	S.DragNm = S.bRunning || bStarting ? Engine.DragNm(S.Rpm) : 0.;
	S.DriveNm = S.IdleNm = S.StarterNm = 0.;
	if (S.bRunning && !S.bCut)
	{
		S.DriveNm = U * (P.DriveScale * Engine.FullThrottleNm(S.Rpm) + S.DragNm);
		S.IdleNm = Engine.IdleTorqueNm(S.Rpm, U, S.IdleStep);
	}
	else if (bStarting)
	{
		// A bounded starter drives the free shaft. Abort if the lever is released in gear.
		S.StarterNm = S.DragNm + Engine.InertiaKgM2 * Engine.IdleRpm / (RpmPerRadSec * Dt * StarterDuration);
		if (!--S.CrankSteps) S.bRunning = true;
	}

	if (S.bRunning && !bStarting) ++S.IdleStep;
	else S.IdleStep = 0;
	const double Mass = MT07::CurbKg + P.RiderKg;
	const double M = Mass + MT07::WheelsKg;
	const double J = Engine.InertiaKgM2;
	const double K = S.Gear ? MT07::RadPerMetre(S.Gear) : 0.;
	S.Ratio = K * MT07::RadiusM;
	S.FrontNm = M * P.FrontDecel * Input.FrontBrake * (bUseWheels ? WheelDynamics::FrontRadiusM : MT07::RadiusM);
	S.RearNm = M * P.RearDecel * Input.RearBrake * MT07::RadiusM;
	const bool bSupported = !bUseWheels || Contact.Front || Contact.Rear;
	S.RoadForceN = (bSupported ? Mass * 9.81 * MT07::Rolling + M * (1. - U) * P.CoastDecel : 0.)
		+ .5 * 1.225 * MT07::CdAreaM2 * V * V;
	// Coupled mode resolves gravity and signed drag inside the contact solve.
	// A recovery must never send the unattended bike down a slope.
	if (bCoupled)
	{
		if (!Input.bValid && V==0.) bParked=true;
		else if (V!=0. || (Input.bValid && (Input.Clutch>0.f || S.Gear ||
			Input.FrontBrake>0.f || Input.RearBrake>0.f))) bParked=false;
	}
	else if (bUseWheels && bSupported && (V>0. || Contact.SlopeSin>0.))
		S.RoadForceN += Mass * 9.81 * Contact.SlopeSin;
	const double FreeOmega = FMath::Max(0., S.Omega + Dt * (S.DriveNm + S.IdleNm + S.StarterNm - S.DragNm) / J);
	const bool bConnect = S.Gear && !S.ShiftSteps && Input.bValid && S.bRunning && !bStarting && !S.bNeedClutch;
	if (S.ShiftSteps) --S.ShiftSteps;
	const double Release = FMath::Clamp((P.BitePull - Input.Clutch) / (P.BitePull - P.FullPull), 0.f, 1.f);
	S.CapacityNm = bConnect ? P.CapacityNm * Release * Release : 0.;

	const double Limit = FMath::Min(FMath::Max(0.,V) + Dt*P.AccelerationLimit, FMath::Max(double(P.SpeedLimit), V - Dt*P.AccelerationLimit));
	const double Next = bUseWheels ? SolveWheels(V,FreeOmega,Limit,Input) : SolveIdeal(V,FreeOmega,Limit);
	if (bUseBalance && Balance.State.bFallen)
	{
		if (Wheels.bLiveMotion) return Next;
		// End the attempt. Preserve the fall pose until deliberate recovery.
		State = {};
		State.bRunning = false;
		State.Omega = State.Rpm = 0.;
		if (!Wheels.bPitchFall) Wheels = {};
		return 0.;
	}
	S.Rpm = S.Omega * RpmPerRadSec;
	S.StallSteps = S.bRunning && S.Rpm < P.StallRpm ? S.StallSteps + 1 : 0;
	if (S.StallSteps >= StallDuration || (!S.bRunning && !bStarting))
	{
		if (S.StallSteps >= StallDuration) S.bStalled = true;
		S.bRunning = S.bLocked = false;
		S.Omega = S.Rpm = 0.;
		S.SlipRadSec = bUseWheels ? -S.Ratio * Wheels.Rear.Omega : -K * Next;
	}
	S.StoredJ = .5 * J * S.Omega*S.Omega + (bUseWheels ?
		.5 * (Mass*Next*Next + WheelSetup.FrontInertia*FMath::Square(Wheels.Front.Omega)
			+ WheelSetup.RearInertia*FMath::Square(Wheels.Rear.Omega)) : .5 * M*Next*Next);
	return Next;
}

double FManualDrive::SolveIdeal(double V, double FreeOmega, double Limit)
{
	constexpr double Dt = FEngineModel::StepSeconds;
	auto& S = State;
	const double M = MT07::CurbKg + Settings.RiderKg + MT07::WheelsKg;
	const double J = Engine.InertiaKgM2;
	const double K = S.Gear ? MT07::RadPerMetre(S.Gear) : 0.;
	const double Brakes = (S.FrontNm + S.RearNm) / MT07::RadiusM;
	const double FreeV = V - Dt * (Brakes + S.RoadForceN) / M;
	// Solve the impulse that would synchronize both shafts in this step.
	// Use crank-side torque and reflect the reaction through the signed power path.
	const double Before = FreeOmega - K * FMath::Clamp(FreeV, 0., Limit);
	const double Reaction = K * (Before >= 0. ? MT07::Efficiency : 1./MT07::Efficiency);
	const double CoupledImpulse = (FreeOmega - K * FreeV) / (1./J + K * Reaction / M);
	const double LockedV = FMath::Clamp(FreeV + Reaction * CoupledImpulse / M, 0., Limit);
	const double Need = (FreeOmega - K * LockedV) * J;
	const double Impulse = FMath::Clamp(Need, -Dt * S.CapacityNm, Dt * S.CapacityNm);
	S.ClutchNm = Impulse / Dt;
	const double RawV = FreeV + Impulse * Reaction / M;
	const double Next = FMath::Clamp(RawV, 0., Limit);
	S.Omega = FMath::Max(0., FreeOmega - Impulse / J);
	S.SlipRadSec = K ? S.Omega - K * Next : 0.;
	S.bLocked = S.CapacityNm > 0. && FMath::Abs(S.SlipRadSec) < 1.e-6;
	S.SlipJ = Impulse * (Before + S.SlipRadSec) * .5;
	S.LimitJ = RawV > Limit ? .5 * M * (RawV*RawV - Limit*Limit) : 0.;
	// Scale work for the last partial stop step. A brake holding at rest does no work.
	const double Fraction = RawV < 0. ? V / (V - RawV) : 1.;
	S.BrakeJ = Brakes * .5 * (V + Next) * Dt * Fraction;
	return Next;
}

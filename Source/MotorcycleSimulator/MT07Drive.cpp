#include "MT07Drive.h"

#include "MT07Reference.h"

void FMT07Drive::Reset()
{
	Rpm = Engine.IdleRpm;
	FreeIdle.Reset(Engine);
	CutSerial = 0;
	Gear = 1;
	ShiftSteps = 0;
	bCut = false;
}

float FMT07Drive::Step(float SpeedMps, float Throttle, float BrakeMps2, float ExtraCoastMps2,
	float AccelerationLimit, float SpeedLimitMps, bool bInhibit)
{
	using namespace MT07;
	constexpr double Dt = FEngineModel::StepSeconds;
	const double Speed = SpeedMps;
	const double LockedRpm = Speed * RadPerMetre(Gear) * 30. / UE_DOUBLE_PI;
	if (!ShiftSteps)
	{
		// Shift assistance emulates a rider using the stock manual gearbox.
		if (LockedRpm >= 9000. && Gear < UE_ARRAY_COUNT(GearRatios))
		{
			++Gear;
			ShiftSteps = ShiftDuration;
		}
		else if (LockedRpm < 3500. && Gear > 1)
		{
			--Gear;
			ShiftSteps = ShiftDuration;
		}
	}

	const double Reduction = RadPerMetre(Gear);
	const double WheelDrivenRpm = Speed * Reduction * 30. / UE_DOUBLE_PI;
	const bool bWasCut = bCut;
	bCut = bCut ? WheelDrivenRpm > Engine.ResumeRpm : WheelDrivenRpm >= Engine.CutRpm;
	if (!bWasCut && bCut) ++CutSerial;
	const double Request = bInhibit || BrakeMps2 > 0.f || bCut || ShiftSteps ? 0. : Throttle;
	const double LaunchRpm = Engine.IdleRpm + Request * 1450.;
	const double CrankRpm = FMath::Max(LaunchRpm, WheelDrivenRpm);
	// Fade out overrun braking near idle as the launch assist opens the clutch.
	const double Coupling = bInhibit ? 0. : FMath::Clamp((WheelDrivenRpm - Engine.IdleRpm) / 1000., 0., 1.);
	const double NetNm = Request * DriveScale * Engine.FullThrottleNm(CrankRpm)
		- (1. - Request) * Coupling * Engine.DragNm(CrankRpm);
	const double ForceN = ShiftSteps ? 0. : NetNm * Reduction * (NetNm >= 0. ? Efficiency : 1. / Efficiency);
	const double Mass = CurbKg + RiderKg;
	const double InertiaKg = ShiftSteps ? 0. : Coupling * Engine.InertiaKgM2 * Reduction * Reduction;
	const double Resistance = Mass * 9.81 * Rolling + .5 * 1.225 * CdAreaM2 * Speed * Speed;
	const double Acceleration = (ForceN - Resistance) / (Mass + WheelsKg + InertiaKg)
		- BrakeMps2 - (1. - Request) * ExtraCoastMps2;
	double Next = FMath::Max(0., Speed + Dt * FMath::Min(Acceleration, double(AccelerationLimit)));
	// Lowering a training ceiling while paused must never teleport speed.
	const double Ceiling = FMath::Max(double(SpeedLimitMps), Speed - Dt * AccelerationLimit);
	Next = FMath::Min(Next, Ceiling);

	// The launch assist opens the clutch near rest. Use the same unloaded idle
	// as the manual engine for the dash and audio without adding wheel torque.
	if (Request == 0. && WheelDrivenRpm < Engine.IdleRpm + 100.) FreeIdle.Step(0., 0.);
	else if (FreeIdle.Read().Rpm != Engine.IdleRpm) FreeIdle.Reset(Engine);
	const double TargetRpm = FMath::Max(Request > 0. ? LaunchRpm : FreeIdle.Read().Rpm,
		Next * Reduction * 30. / UE_DOUBLE_PI);
	if (ShiftSteps)
	{
		Rpm += (TargetRpm - Rpm) / ShiftSteps;
		--ShiftSteps;
	}
	else Rpm = TargetRpm;
	return float(Next);
}

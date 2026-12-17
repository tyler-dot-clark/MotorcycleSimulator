#include "AssistedSteering.h"

#include "EngineModel.h"
#include "Math/UnrealMathUtility.h"

void FAssistedSteering::Reset()
{
	Position = Velocity = Travel = 0.;
}

double FAssistedSteering::Step(double Intent, double SpeedMps, double RadiusM, double MaxYawRadSec)
{
	constexpr double Dt = FEngineModel::StepSeconds;
	constexpr double ParkingMps = 3.6;
	const double Excess = FMath::Max(0., SpeedMps - ParkingMps) / FadeSpeedMps;
	const double Authority = 1. / FMath::Sqrt(1. + Excess * Excess);
	const double Rate = Intent == 0. ? Centering : Response * (.5 + .75 * Authority);

	// Exact critically damped step for a constant target. 95% of a step in 1/Rate seconds.
	// On release or reversal, discard velocity away from the new target and prevent overshoot.
	const double Omega = 4.743864518 * Rate;
	const double Error = Position - Intent;
	const double Approach = FMath::Clamp(Velocity, FMath::Min(0., -Omega * Error), FMath::Max(0., -Omega * Error));
	const double C = Approach + Omega * Error;
	const double Decay = FMath::Exp(-Omega * Dt);
	Position = Intent + (Error + C * Dt) * Decay;
	Velocity = (Approach - Omega * C * Dt) * Decay;
	if (FMath::Abs(Position - Intent) < .00001)
	{
		Position = Intent;
		Velocity = 0.;
	}

	Travel = Position * Authority;
	const double Curvature = (1. + ParkingBoost * Authority) / RadiusM;
	return Travel * FMath::Min(SpeedMps * Curvature, MaxYawRadSec);
}

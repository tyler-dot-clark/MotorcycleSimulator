#include "EngineModel.h"

#include "Math/UnrealMathUtility.h"

namespace EngineShaft
{
	constexpr double RadSecPerRpm = UE_DOUBLE_PI / 30.;
	constexpr double MaxOmega = 20000. * RadSecPerRpm; // Numeric guard, separate from the fuel cut.
}

double FEngineParameters::DragNm(double Rpm)
{
	return 5. + 0.002 * Rpm;
}

double FEngineParameters::IdleTorqueNm(double Rpm, double Throttle, uint32 StepIndex) const
{
	const double Error = IdleRpm - Rpm;
	double Request = DragNm(IdleRpm) + .02 * Error;
	// Synthetic uneven combustion. Apply the disturbance as torque, never as RPM noise.
	// Its four rates close after 100 s. Fade out under load or away from idle.
	const double Envelope = FMath::Clamp((100. - FMath::Abs(Error)) / 50., 0., 1.);
	if (Envelope > 0. && Throttle < .1)
	{
		const double Phase = 2. * UE_DOUBLE_PI * (StepIndex % 12000u) * FEngineModel::StepSeconds;
		const double RippleNm = .32 * FMath::Sin(.53 * Phase) + 1.58 * FMath::Sin(1.67 * Phase)
			+ 1.34 * FMath::Sin(3.79 * Phase) + .95 * FMath::Sin(6.23 * Phase);
		Request += Envelope * (1. - 10. * Throttle) * RippleNm;
	}
	return (1. - Throttle) * FMath::Clamp(Request, 0., 20.);
}

bool FEngineParameters::IsValid() const
{
	return FMath::IsFinite(InertiaKgM2) && FMath::IsFinite(IdleRpm) && FMath::IsFinite(CutRpm)
		&& FMath::IsFinite(ResumeRpm) && FMath::IsFinite(PeakNetTorqueNm)
		&& InertiaKgM2 >= 0.02 && InertiaKgM2 <= 2.
		&& IdleRpm >= 500. && IdleRpm <= 3000.
		&& CutRpm >= 4000. && CutRpm <= 16000.
		&& ResumeRpm > IdleRpm && ResumeRpm < CutRpm
		&& PeakNetTorqueNm >= 1. && PeakNetTorqueNm <= 100.;
}

double FEngineParameters::FullThrottleNm(double Rpm) const
{
	// Full-power 2019 MT-07. Only the peak torque and peak power points are published.
	// Other knots, including the overrun tail, are estimates. See Docs/MT07_REFERENCE.md.
	struct FKnot { double Rpm, Nm; };
	static constexpr double RatedTorqueNm = 68.;
	static constexpr FKnot Curve[] = {
		{0., 0.}, {1350., 38.}, {2500., 52.}, {3500., 60.}, {4500., 62.}, {5500., 63.},
		{6500., RatedTorqueNm}, {7500., 65.}, {8500., 61.},
		{9000., 55000. / (9000. * EngineShaft::RadSecPerRpm)}, {10000., 44.}, {11000., 0.}
	};

	if (Rpm <= 0.) return 0.;
	for (int32 Index = 1; Index < UE_ARRAY_COUNT(Curve); ++Index)
	{
		const FKnot& A = Curve[Index - 1];
		const FKnot& B = Curve[Index];
		if (Rpm <= B.Rpm)
		{
			const double Alpha = (Rpm - A.Rpm) / (B.Rpm - A.Rpm);
			return FMath::Lerp(A.Nm, B.Nm, Alpha) * (PeakNetTorqueNm / RatedTorqueNm);
		}
	}
	return 0.;
}

bool FEngineModel::Reset(const FEngineParameters& Params)
{
	if (!Params.IsValid()) return false;
	Settings = Params;
	Sample = {};
	IdleStep = 0;
	Sample.Rpm = Settings.IdleRpm;
	Sample.OmegaRadSec = Sample.Rpm * EngineShaft::RadSecPerRpm;
	return true;
}

bool FEngineModel::Step(double Throttle, double LoadNm)
{
	if (!FMath::IsFinite(Throttle) || !FMath::IsFinite(LoadNm)) return false;

	FEngineSample Next;
	Next.CutSerial = Sample.CutSerial;
	Next.Throttle = FMath::Clamp(Throttle, 0., 1.);
	Next.LoadNm = FMath::Clamp(LoadNm, -100., 100.);
	Next.bClamped = Next.Throttle != Throttle || Next.LoadNm != LoadNm;

	if (Settings.bControlsEnabled)
	{
		const double Rpm = Sample.Rpm;
		Next.DragNm = FEngineParameters::DragNm(Rpm);
		Next.bLimiter = Sample.bLimiter ? Rpm > Settings.ResumeRpm : Rpm >= Settings.CutRpm;
		if (Next.bLimiter && !Sample.bLimiter) ++Next.CutSerial;
		if (!Next.bLimiter)
		{
			// Blend from closed-throttle drag to net crank torque. The map already includes losses.
			Next.DriveNm = Next.Throttle * (Settings.FullThrottleNm(Rpm) + Next.DragNm);

			Next.IdleNm = Settings.IdleTorqueNm(Rpm, Next.Throttle, IdleStep);
		}
		++IdleStep;
	}

	Next.NetNm = Next.DriveNm + Next.IdleNm - Next.DragNm - Next.LoadNm;
	const double Omega = Sample.OmegaRadSec + Next.NetNm * StepSeconds / Settings.InertiaKgM2;
	Next.OmegaRadSec = FMath::Clamp(Omega, 0., EngineShaft::MaxOmega);
	Next.bClamped |= Next.OmegaRadSec != Omega;
	Next.Rpm = Next.OmegaRadSec / EngineShaft::RadSecPerRpm;
	Sample = Next;
	return true;
}

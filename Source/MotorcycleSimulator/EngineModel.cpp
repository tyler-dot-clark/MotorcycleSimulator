#include "EngineModel.h"

#include "Math/UnrealMathUtility.h"

namespace EngineShaft
{
	constexpr double RadSecPerRpm = UE_DOUBLE_PI / 30.;
	constexpr double MaxOmega = 20000. * RadSecPerRpm; // Numeric guard, separate from the fuel cut.

	double DragNm(double Rpm)
	{
		return 5. + 0.002 * Rpm;
	}
}

bool FEngineParameters::IsValid() const
{
	return FMath::IsFinite(InertiaKgM2) && FMath::IsFinite(IdleRpm) && FMath::IsFinite(CutRpm)
		&& FMath::IsFinite(ResumeRpm) && FMath::IsFinite(PeakDriveNm)
		&& InertiaKgM2 >= 0.02 && InertiaKgM2 <= 2.
		&& IdleRpm >= 500. && IdleRpm <= 3000.
		&& CutRpm >= 4000. && CutRpm <= 16000.
		&& ResumeRpm > IdleRpm && ResumeRpm < CutRpm
		&& PeakDriveNm >= 1. && PeakDriveNm <= 100.;
}

bool FEngineModel::Reset(const FEngineParameters& Params)
{
	if (!Params.IsValid()) return false;
	Settings = Params;
	Sample = {};
	Sample.Rpm = Settings.IdleRpm;
	Sample.OmegaRadSec = Sample.Rpm * EngineShaft::RadSecPerRpm;
	return true;
}

bool FEngineModel::Step(double Throttle, double LoadNm)
{
	if (!FMath::IsFinite(Throttle) || !FMath::IsFinite(LoadNm)) return false;

	FEngineSample Next;
	Next.Throttle = FMath::Clamp(Throttle, 0., 1.);
	Next.LoadNm = FMath::Clamp(LoadNm, -100., 100.);
	Next.bClamped = Next.Throttle != Throttle || Next.LoadNm != LoadNm;

	if (Settings.bControlsEnabled)
	{
		const double Rpm = Sample.Rpm;
		Next.DragNm = EngineShaft::DragNm(Rpm);
		Next.bLimiter = Sample.bLimiter ? Rpm > Settings.ResumeRpm : Rpm >= Settings.CutRpm;
		if (!Next.bLimiter)
		{
			// Synthetic broad torque peak at 6000 rpm. Replace when a measured map exists.
			const double Offset = (Rpm - 6000.) / 6000.;
			Next.DriveNm = Next.Throttle * Settings.PeakDriveNm * FMath::Max(0., 1. - 0.35 * Offset * Offset);

			// Balance losses at idle, correct speed error and fade the helper as the throttle opens.
			const double IdleRequest = EngineShaft::DragNm(Settings.IdleRpm) + 0.02 * (Settings.IdleRpm - Rpm);
			Next.IdleNm = (1. - Next.Throttle) * FMath::Clamp(IdleRequest, 0., 20.);
		}
	}

	Next.NetNm = Next.DriveNm + Next.IdleNm - Next.DragNm - Next.LoadNm;
	const double Omega = Sample.OmegaRadSec + Next.NetNm * StepSeconds / Settings.InertiaKgM2;
	Next.OmegaRadSec = FMath::Clamp(Omega, 0., EngineShaft::MaxOmega);
	Next.bClamped |= Next.OmegaRadSec != Omega;
	Next.Rpm = Next.OmegaRadSec / EngineShaft::RadSecPerRpm;
	Sample = Next;
	return true;
}

#pragma once

#include "CoreTypes.h"

/** 2019 MT-07 reference defaults. See Docs/MT07_REFERENCE.md for provenance. No dependency on the pawn or its assist settings. */
struct FEngineParameters
{
	double InertiaKgM2 = 0.055; // 0.02 to 2
	double IdleRpm = 1350.;   // 500 to 3000, also the reset speed
	double CutRpm = 10000.;    // 4000 to 16000
	double ResumeRpm = 9800.; // strictly between idle and cut
	double PeakNetTorqueNm = 68.; // 1 to 100, full throttle after internal losses
	bool bControlsEnabled = true; // False isolates the shaft under external torque.

	bool IsValid() const;
	static double DragNm(double Rpm);
	double IdleTorqueNm(double Rpm, double Throttle, uint32 StepIndex) const;
	double FullThrottleNm(double Rpm) const; // Net at the crank, before external load or limiter
};

/** End-of-step shaft speed and the torques used for that interval. */
struct FEngineSample
{
	double OmegaRadSec = 0.;
	double Rpm = 0.;
	double Throttle = 0.;
	double DriveNm = 0.;
	double IdleNm = 0.;
	double DragNm = 0.;
	double LoadNm = 0.;
	double NetNm = 0.;
	double WheelTorqueNm = 0.; // No mechanical connection on this bench.
	uint32 CutSerial = 0; // Entries since reset, including cuts between rendered frames.
	bool bLimiter = false;
	bool bClamped = false; // Input saturation or numerical shaft limit

	bool operator==(const FEngineSample&) const = default;
};

class FEngineModel
{
public:
	static constexpr double StepSeconds = 1. / 120.;

	FEngineModel() { Reset(); }

	// A rejected configuration or nonfinite input leaves the last good sample intact.
	bool Reset(const FEngineParameters& Params = FEngineParameters{});
	// Normalized throttle [0, 1]. Load [-100, 100] N·m is positive when resisting rotation.
	bool Step(double Throttle, double LoadNm);
	const FEngineSample& Read() const { return Sample; }

private:
	FEngineParameters Settings;
	FEngineSample Sample;
	uint32 IdleStep = 0;
};

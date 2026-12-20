#pragma once

#include "CoreMinimal.h"

// Crash-only observer on the existing drivetrain clock. Mounted on the
// chassis at the orientation of the solved root, independent of the rider.
struct FCrashEngine
{
	enum class EStop : uint8 { None, Manual, Turnover, Water };
	EStop Stop=EStop::None;
	bool bCommitted=false, bOverturned=false;
	double OverturnSeconds=0., WaterSeconds=0.;
	double Distress=0.; // fraction of combustion lost to water
	double Engaged=0.; // fraction of clutch capacity at commitment

	// Once latched, the first stop reason persists until explicit recovery.
	void Sample(const FQuat& Orientation,double IntakeDepthM);

private:
	bool bPrimed=false;
	double FilteredUp=1.;
};

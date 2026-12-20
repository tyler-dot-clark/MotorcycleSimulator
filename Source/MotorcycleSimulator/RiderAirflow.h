#pragma once
#include "CoreMinimal.h"

// Presentation coefficients, relative to an upright rider at the same
// speed. Never feed these back into drag, weight shift or tire loads.
struct FRiderAirflow
{
	static constexpr double ReferenceMps=46.;
	static constexpr double PressureRelief=.35;
	static constexpr double BuffetingRelief=.74;
	double Airspeed, Exposure, Turbulence;

	static FRiderAirflow Sample(double SpeedMps,double Tuck)
	{
		const double V=FMath::IsFinite(SpeedMps) ? FMath::Abs(SpeedMps) : 0.;
		const double T=FMath::IsFinite(Tuck) ? FMath::Clamp(Tuck,0.,1.) : 0.;
		// Broad pressure persists until the rider gets low. Unsteady flow
		// starts to clear sooner. Keep some irregular motion at full tuck.
		return {FMath::Min(V/ReferenceMps,1.),1.-PressureRelief*T*T,
			1.-BuffetingRelief*T*(.8+.2*T)};
	}
};

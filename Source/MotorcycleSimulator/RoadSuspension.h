#pragma once

#include "WheelDynamics.h"

namespace RoadSuspension
{
	// One 120 Hz vertical update before solving the two tire impulses.
	void Step(FWheelState& W, const FWheelSettings& P, const FWheelContact& Road, double Mass, double Speed);

	// Combined mass in kg, signed speed in m/s. Positive shift moves the rider forward.
	void StepCoupled(FWheelState& W, const FWheelSettings& P, const FWheelContact& Road,
		double Mass, double Speed, double RiderKg, double Shift);
}

#pragma once

// SI units. These are provisional setup estimates, not measured MT-07 properties.
struct FWheelSettings
{
	float Grip = 1.05f;
	float FrontFraction = .48f;
	float HeightM = .60f;
	float FrontInertia = .55f, RearInertia = .75f; // kg m^2
	float FrontSpring = 25000.f, RearSpring = 35000.f; // N/m at wheel
	float DampingRatio = .75f;
};

struct FWheelContact
{
	bool Front = true, Rear = true;
	double YawDemand = 0.; // signed rad/s from steering assistance
	double SlopeSin = 0.; // signed along heading, uphill positive
};

struct FWheelEnd
{
	double Omega = 0., Angle = 0.; // forward positive, rad/s and rad
	double LoadN = 0., CompressionM = 0., TravelRate = 0.;
	double Slip = 0., LongN = 0., LateralN = 0., Usage = 0., BudgetN = 0.;
	bool bContact = false, bLocked = false, bSpinning = false;
};

struct FWheelState
{
	FWheelEnd Front, Rear;
	double AccelMps2 = 0., YawRate = 0., TireLossJ = 0.;
};

namespace WheelDynamics
{
	constexpr double WheelbaseM = 1.40;
	constexpr double FrontRadiusM = .295;
}

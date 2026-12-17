#pragma once

// MT-07 assisted rider intent only. Physical steering measurements need a separate adapter.
struct FAssistedSteering
{
	float Response = 5.f;      // Base turn-in response, 0.5..30 /s
	float Centering = 4.f;     // Return response, 0.5..30 /s
	float FadeSpeedMps = 5.f;  // Speed interval above parking pace, 1..20 m/s
	float ParkingBoost = .25f; // Extra low-speed curvature, 0..0.6

	void Reset();
	float GetTravel() const { return float(Travel); }

	// Returns yaw rate in rad/s. One call per 120 Hz motion step.
	double Step(double Intent, double SpeedMps, double RadiusM, double MaxYawRadSec);

private:
	double Position = 0.;
	double Velocity = 0.;
	double Travel = 0.;
};

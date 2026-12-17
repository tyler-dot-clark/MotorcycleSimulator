#pragma once

// Game-thread snapshot. Positive signed intent means right or up.
struct FRiderCommands
{
	float Throttle = 0.f;
	float FrontBrake = 0.f;
	float RearBrake = 0.f;
	float Steer = 0.f;
	bool bSteeringValid = false; // Distinguish a normal release from a lost or gated input.
	float LookYaw = 0.f;
	float LookPitch = 0.f;
	bool bReset = false;
	double SampleTimeSeconds = 0.0;
};

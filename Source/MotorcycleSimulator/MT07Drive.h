#pragma once

#include "CoreMinimal.h"
#include "EngineModel.h"

// Assisted straight-line preview. The caller owns road speed and applies contact corrections.
// No device or pawn dependencies. See Docs/MT07_REFERENCE.md for model limits.
struct FMT07Drive
{
	float RiderKg = 82.f;      // Including gear, 40..160
	float DriveScale = 1.f;    // 0.5..1.2 times reference output

	void Reset();
	float Step(float SpeedMps, float Throttle, float BrakeMps2, float ExtraCoastMps2,
		float AccelerationLimit, float SpeedLimitMps, bool bInhibit = false);
	int32 GetGear() const { return Gear; }
	float GetRpm() const { return float(Rpm); }
	bool IsShifting() const { return ShiftSteps > 0; }
	bool IsCutting() const { return bCut; }
	uint32 CutSerial = 0;

private:
	FEngineParameters Engine;
	FEngineModel FreeIdle;
	double Rpm = Engine.IdleRpm;
	int32 Gear = 1;
	int32 ShiftSteps = 0;
	bool bCut = false;
};

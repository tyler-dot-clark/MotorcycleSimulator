#pragma once

#include "CoreMinimal.h"

class UAssistedRide;
struct FWheelEnd;
struct FWheelState;
struct FManualState;

// Controller-only presentation. No callbacks into the wheel or engine solvers.
struct FRiderHaptics
{
	struct FMotors { float Large=0.f, Small=0.f; };
	FMotors Sample(const UAssistedRide& Ride, float Dt, float Gain);
	void Reset() { *this={}; }

#if WITH_DEV_AUTOMATION_TESTS
	static void Verify();
#endif

private:
	struct FFrame
	{
		float SpeedMps=0.f;
		float FrontSlipRad=0.f, RearSlipRad=0.f;
		uint32 ImpactSerial=0;
		float ImpactMps=0.f;
		bool bCrash=false, bAirborne=false, bBlocked=false, bGrass=false;
	};
	struct FContact
	{
		float AirSeconds=0.f, GapM=0.f;
		float Touchdown(const FWheelEnd& End, float Dt);
	};
	FMotors Mix(const FFrame& Frame, const FManualState& Shaft, const FWheelState& Wheels, float Dt, float Gain);
	FContact Front, Rear;
	FMotors Continuous;
	float Shift=0.f, Impact=0.f, Landing=0.f, Compression=0.f;
	float EngineCycles=0.f, SlipCycles=0.f, RoadCycles=0.f;
	int32 Gear=0;
	uint32 Serial=0;
	bool bReady=false, bBlocked=false;
};

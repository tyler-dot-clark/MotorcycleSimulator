#pragma once

#include "EngineModel.h"
#include "CrashEngine.h"
#include "RiderCommands.h"
#include "WheelDynamics.h"
#include "RiderBalance.h"

struct FManualSettings
{
	float BitePull = .75f;    // normalized pull where torque starts on release
	float FullPull = .25f;    // full spring force at or below this pull
	float CapacityNm = 100.f; // crank equivalent
	float StallRpm = 700.f;
	float RiderKg = 82.f;
	float DriveScale = 1.f;
	float FrontDecel = 6.2f;
	float RearDecel = 3.2f;
	float CoastDecel = 0.f;
	float AccelerationLimit = 9.f;
	float SpeedLimit = 63.f;
};

struct FManualState
{
	double Rpm = 1350., Omega = 1350.*UE_DOUBLE_PI/30.;
	double Ratio = 0., CapacityNm = 0., ClutchNm = 0., SlipRadSec = 0., SlipJ = 0.;
	double FrontNm = 0., RearNm = 0., DriveNm = 0., DragNm = 0., IdleNm = 0., StarterNm = 0.;
	double RoadForceN = 0., BrakeJ = 0., StoredJ = 0., LimitJ = 0.;
	int32 Gear = 0, ShiftSteps = 0, CrankSteps = 0, StallSteps = 0, Rejected = 0;
	uint32 CutSerial = 0, IdleStep = 0;
	float IntakeDistress = 0.f; // [0,1] partial misses in water
	bool bRunning = true, bLocked = false, bCut = false, bNeedClutch = false, bKilled = false;
	bool bStalled = false;
};

struct FManualDrive
{
	FManualSettings Settings;
	FManualState State;
	FCrashEngine CrashEngine;
	bool bUseWheels = false;
	bool bUseBalance = false;
	bool bRoadModel = false;
	bool bCoupled = false;
	bool bParked = true;
	FRiderBalance Balance;
	FWheelSettings WheelSetup;
	FWheelState Wheels;
	FWheelContact Contact;

	void Reset() { State = {}; CrashEngine = {}; Wheels = {}; Contact = {}; Balance.Reset(); bParked = true; }
	void ResetOff(bool bKilled = false);
	void Recover();
	void Kill();
	void CommitCrash();
	// One existing ride step when the rigid body owns a committed crash.
	void StepCrash(const FQuat& Orientation,double IntakeDepthM);
	// Road speed remains with the common movement owner. One fixed step, never a device poll.
	double Step(double SpeedMps, const FRiderCommands& Input, TConstArrayView<ERiderEvent> Events = {});
private:
	double SolveWheels(double SpeedMps, double FreeOmega, double Limit, const FRiderCommands& Input);
	double SolveIdeal(double SpeedMps, double FreeOmega, double Limit);
	FEngineParameters Engine;
};

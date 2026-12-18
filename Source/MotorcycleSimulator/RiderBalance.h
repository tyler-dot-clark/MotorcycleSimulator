#pragma once

#include "RiderCommands.h"
#include "WheelDynamics.h"

struct FBalanceSettings
{
	float LeanDeg = 34.f;
	float ParkingDeg = 18.f;
	float Response = 5.f;       // 1/s
	float Centering = 5.f;      // 1/s
	float BalanceAssist = 1.f;  // 0 = direct torque, no rider correction
	float TorqueNm = 8.f;
	float Cornering = 11.f;     // lateral force per normal force per radian
	float RollDamping = 1.8f;   // 1/s
};

// Positive means right for steering, lean, yaw and transverse velocity.
struct FBalanceState
{
	double Intent = 0., TargetRollRad = 0.;
	double BarRad = 0., BarRate = 0., RollRad = 0., RollRate = 0.;
	double SideMps = 0., YawRate = 0., FrontSlipRad = 0., RearSlipRad = 0.;
	double RiderNm = 0., AssistNm = 0., SupportNm = 0.;
	int32 AirSteps = 0;
	bool bMeasured = false, bFallen = false;
};

struct FRiderBalance
{
	FBalanceSettings Setup;
	FBalanceState State;
	void Reset() { State = {}; }
	void ClearInput();
	// One 120 Hz call after the longitudinal impulses. Consumes remaining grip at each patch.
	void Step(double SpeedMps, double MassKg, const FWheelSettings& Tires, FWheelState& Wheels, const FRiderCommands& Input);
};

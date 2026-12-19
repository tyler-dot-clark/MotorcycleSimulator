#pragma once
#include "RiderCommands.h"
#include "EngineModel.h"

// The controller publishes validated levels once per input frame. The owning
// simulation advances these virtual controls only for intervals it completes.
struct FRiderActuators
{
	float ThrottleRate=9.f, SteerRate=10.f;
	float PullSeconds=.075f, ReleaseSeconds=1.2f;
	float ApplySeconds=.45f, EaseSeconds=.4f;
	float KeyThrottle=0.f, KeyFront=0.f, Trigger=0.f, KeyRear=0.f;
	bool bManual=false, bBalance=false, bLegacy=false;
	bool bUsbThrottle=false, bUsbClutch=false, bUsbFront=false, bUsbRear=false;
	bool bHold=false, bRapid=false;

	float Gas=0.f, Pull=0.f, Front=0.f, Rear=0.f, Steer=0.f;
	void Reset() { Gas=Pull=Front=Rear=Steer=0.f; }

	FRiderCommands Step(FRiderCommands Input)
	{
		if (!Input.bValid)
		{
			Reset();
			return Input; // Accept supplied only fresh braking or all zeros.
		}
		constexpr float Dt=float(FEngineModel::StepSeconds);
		auto Move=[](float& Value,float Target,float Amount)
		{
			Value=FMath::Abs(Target-Value)<=Amount+1.e-6f ? Target :
				Value+FMath::Sign(Target-Value)*Amount;
			return Value;
		};
		if (!bUsbThrottle)
		{
			Move(Gas,KeyThrottle,Dt*ThrottleRate);
			Input.Throttle=FMath::Max(Gas,Input.Throttle);
		}
		if (bLegacy && !Input.bMeasuredBars) Input.Steer=Move(Steer,Input.Steer,Dt*SteerRate);
		if (bManual && !bUsbClutch)
		{
			if (Input.Clutch>0.f) Move(Pull,1.f,Dt/PullSeconds);
			else if (!bHold) Move(Pull,0.f,Dt/(bRapid ? .08f : ReleaseSeconds));
			Input.Clutch=Pull;
		}
		if (bBalance)
		{
			if (!bUsbFront)
			{
				Move(Front,KeyFront,Dt/(KeyFront>Front ? ApplySeconds : EaseSeconds));
				Input.FrontBrake=FMath::Max(Front,Trigger);
			}
			if (!bUsbRear)
				Input.RearBrake=Move(Rear,KeyRear,Dt/(KeyRear>Rear ? ApplySeconds : EaseSeconds));
		}
		return Input;
	}
};

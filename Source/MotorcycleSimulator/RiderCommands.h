#pragma once
#include "CoreMinimal.h"

// Positive signed intent means right or up. Clutch = 1 means pulled.
struct FRiderCommands
{
	float Clutch = 0.f;
	float BarDegrees = 0.f;
	bool bMeasuredBars = false;
	bool bValid = false;
	uint64 Sequence = 0;
	float Throttle = 0.f;
	float FrontBrake = 0.f;
	float RearBrake = 0.f;
	float Steer = 0.f;
	bool bSteeringValid = false; // Distinguish a normal release from a lost or gated input.
	float LookYaw = 0.f;
	float LookPitch = 0.f;
	float RiderShift = 0.f; // Fore/aft intent, -1 rearward, +1 forward. Independent of helmet look.
	bool bReset = false;
	double SampleTimeSeconds = 0.0;
};

enum class ERiderEvent : uint8 { Up, Down, Start, Kill };

// Bounded ordered events survive frames with zero fixed steps. One consumer at the model boundary.
struct FRiderBuffer
{
	static constexpr double Timeout = .1;
	static constexpr int32 Capacity = 16;
	void Clear(bool bLoss);
	void Buttons(uint8 NewMask, double Now, bool bLocalStop=false);
	// A desktop focus switch discards pending actions without changing any
	// existing disconnect, emergency stop or invalid-sample interlock.
	void DiscardFocusEdges() { Mask=0; Count=LastCount=0; bArmRequested=false; }
	FRiderCommands Accept(FRiderCommands Sample, double Now, bool bNeutral);
	void Consume(double Now);
	bool Awaiting() const { return bNeedNeutral || bNeedArm; }
	bool KillPending() const { return bKillPending; }
	bool NeedsArm() const { return bNeedArm; }
	uint8 Held() const { return Mask; }
	int32 Pending() const { return Count + int32(bKillPending); }
	uint32 Delivered[4] = {};
	uint32 Conflicts = 0;
	uint32 Rejected = 0;
	ERiderEvent Last[Capacity] = {};
	int32 LastCount = 0;

private:
	bool bKillPending = false; // Only consumption acknowledges a stop.
	uint8 Mask = 0;
	bool bNeedNeutral = true;
	bool bNeedArm = false;
	bool bArmRequested = false;
	uint64 LastSequence = 0;
	double LastTime = 0.;
	double FirstTime = 0.;
	ERiderEvent Queue[Capacity] = {};
	int32 Count = 0;
};

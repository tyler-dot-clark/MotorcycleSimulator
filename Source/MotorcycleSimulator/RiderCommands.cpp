#include "RiderCommands.h"

void FRiderBuffer::Clear(bool bLoss)
{
	bNeedNeutral = true;
	bNeedArm |= bLoss;
	bArmRequested = false;
	Mask = 0;
	Count = LastCount = 0;
}

void FRiderBuffer::Buttons(uint8 NewMask, double Now, bool bLocalStop)
{
	const uint8 Rising = NewMask & ~Mask;
	Mask = NewMask;
	if (!Rising) return;
	const bool bKill = (Rising & 8) != 0;
	if (bKill)
	{
		// Stop wins over all pending requests, even between fixed steps.
		// A deliberate local stop still requires neutral, but the next starter
		// press can crank directly. Hardware faults still require arming.
		Clear(!bLocalStop);
		Mask = NewMask;
		bKillPending = true;
		return;
	}
	if (bKillPending) return;
	if (Awaiting())
	{
		if (!bNeedNeutral && NewMask == 4) bArmRequested = true;
		return;
	}

	const bool bConflict = (NewMask & 3) == 3;
	if (bConflict && (Rising & 3)) ++Conflicts;
	for (int32 I = 0; I < 4; ++I)
	{
		if (!(Rising & (1 << I)) || (bConflict && I < 2)) continue;
		if (Count == Capacity)
		{
			++Rejected;
			Clear(true);
			return;
		}
		if (!Count) FirstTime = Now;
		Queue[Count++] = ERiderEvent(I);
	}
}

FRiderCommands FRiderBuffer::Accept(FRiderCommands Sample, double Now, bool bNeutral)
{
	const double Age = Now - Sample.SampleTimeSeconds;
	bool bOk = Sample.bValid && Sample.Sequence > LastSequence && Sample.SampleTimeSeconds >= LastTime &&
		FMath::IsFinite(Age) && Age >= 0. && Age <= Timeout && FMath::IsFinite(Sample.BarDegrees);
	for (float V : { Sample.Throttle, Sample.FrontBrake, Sample.RearBrake, Sample.Clutch })
		bOk &= V >= 0.f && V <= 1.f;
	for (float V : { Sample.Steer, Sample.LookPitch, Sample.LookYaw, Sample.RiderShift }) bOk &= V >= -1.f && V <= 1.f;
	if (!bOk)
	{
		++Rejected;
		Clear(true);
		return {};
	}
	if (Count && !(Now>=FirstTime && Now-FirstTime<=Timeout))
	{
		// An expired shift cannot disqualify fresh brake axes.
		++Rejected;
		Clear(true);
	}
	LastTime = Sample.SampleTimeSeconds;
	LastSequence = Sample.Sequence;
	if (Awaiting())
	{
		if (!bKillPending && bNeedArm && bArmRequested && bNeutral && (Mask & ~4) == 0)
		{
			bNeedArm = false;
			bNeedNeutral = true; // require release of the arming button itself
		}
		bArmRequested = false;
		bNeedNeutral = !bNeutral || Mask != 0;
		// A rider can still stop while the drive is inhibited with fresh input.
		FRiderCommands Coast;
		Coast.FrontBrake = Sample.FrontBrake;
		Coast.RearBrake = Sample.RearBrake;
		Coast.Sequence = Sample.Sequence;
		Coast.SampleTimeSeconds = Sample.SampleTimeSeconds;
		return Coast;
	}
	return Sample;
}

void FRiderBuffer::Consume(double Now)
{
	LastCount = 0;
	if (bKillPending)
	{
		bKillPending = false;
		Last[LastCount++] = ERiderEvent::Kill;
		++Delivered[uint8(ERiderEvent::Kill)];
		return;
	}
	if (Count && (!FMath::IsFinite(Now) || !FMath::IsFinite(FirstTime) || Now < FirstTime || Now - FirstTime > Timeout))
	{
		++Rejected;
		Clear(true);
		return;
	}
	for (int32 I = 0; I < Count; ++I)
	{
		Last[LastCount++] = Queue[I];
		++Delivered[uint8(Queue[I])];
	}
	Count = 0;
}

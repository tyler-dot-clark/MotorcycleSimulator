#pragma once

struct FBalanceState;
struct FWheelState;

// Offsets from the configured helmet, before applying the bike's pitch.
struct FRiderMotionPose
{
	double ForwardCm=0., RightCm=0., UpCm=0.;
	double PitchDeg=0., RollDeg=0., FovDeg=0.;
};

// Presentation only. The simulation owns the torso, suspension and all impulses.
// Sample every completed 120 Hz step, even when a render frame contains several.
struct FRiderMotion
{
	void Reset();
	void Pause();
	void Step(double Dt, double SpeedMps, const FWheelState& W, const FBalanceState& B);
	FRiderMotionPose Pose() const { return Result; }

private:
	struct FSpring
	{
		double Position=0., Velocity=0.;
		double Update(double Dt, double Hz, double Target, double Limit);
	};

	FSpring Surge, Sway, Bounce, Nod, Bank, Field;
	FRiderMotionPose Result;
	double PreviousVertical=0., PreviousSide=0., PreviousAccel=0., DistanceM=0.;
	bool bHasSample=false;
};

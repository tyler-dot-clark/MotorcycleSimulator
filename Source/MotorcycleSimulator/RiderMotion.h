#pragma once

struct FBalanceState;
struct FWheelState;

// Offsets from the configured helmet, before applying the bike's pitch.
struct FRiderMotionPose
{
	double ForwardCm=0., RightCm=0., UpCm=0.;
	double PitchDeg=0., RollDeg=0., FovDeg=0.;
	double Tuck=0.; // 0 upright to 1 tucked, shared with the airflow model
	// Last qualified touchdown, independent of gamepad availability.
	// Age is seconds since contact. Positive LandingCm is downward.
	double Touchdown=0., TouchdownAge=-1., ClosingMps=0., LandingCm=0.;
};

// Presentation only. The simulation owns the torso, suspension and all impulses.
// Sample every completed 120 Hz step, even when a render frame contains several.
struct FRiderMotion
{
	void Reset();
	void Pause();
	void Step(double Dt, double SpeedMps, const FWheelState& W, const FBalanceState& B, bool bRevised=true);
	FRiderMotionPose Pose() const { return Result; }

private:
	struct FSpring
	{
		double Position=0., Velocity=0.;
		double Update(double Dt, double Hz, double Target, double Limit);
	};

	void UpdateLanding(double Dt, const FWheelState& W);

	FSpring Surge, Sway, Bounce, Nod, Bank, Field, Posture;
	FRiderMotionPose Result;
	double PreviousVertical=0., PreviousSide=0., PreviousAccel=0., DistanceM=0.;
	double SupportedSeconds=0., LiftSeconds=0., PeakGapM=0.;
	double PreviousFrontZ=0., PreviousClosing=0., LandingRate=0.;
	bool bHasSample=false;
};

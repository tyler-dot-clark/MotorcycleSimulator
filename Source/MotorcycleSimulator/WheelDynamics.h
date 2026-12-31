#pragma once

// SI units. These are provisional setup estimates, not measured MT-07 properties.
struct FWheelSettings
{
	float Grip = 1.05f;
	float FrontFraction = .48f;
	float HeightM = .60f;
	float FrontInertia = .55f, RearInertia = .75f; // kg m^2
	float FrontSpring = 25000.f, RearSpring = 35000.f; // N/m at wheel
	float DampingRatio = .75f;
	float Roughness = 1.f, LooseGrip = 1.f;
	float Rebound = 1.10f, Breakaway = .78f;
};

enum class EWheelSurface : uint8 { Asphalt, Gravel, Grass };

struct FWheelContact
{
	bool Front = true, Rear = true;
	double YawDemand = 0.; // signed rad/s from steering assistance
	double SlopeSin = 0.; // signed along heading, uphill positive
	double CenterZ = 0., FrontZ = 0., RearZ = 0.; // deck elevation, then relative heights in m
	double FrontGrip = 1., RearGrip = 1., Roughness = 1.;
	EWheelSurface FrontSurface = EWheelSurface::Asphalt, RearSurface = EWheelSurface::Asphalt;
};

struct FWheelEnd
{
	// Signed tread travel for rendering meshes with a different unloaded radius.
	// A cumulative coordinate preserves whole revolutions between rendered frames.
	double TreadTravelM = 0.;
	double Omega = 0., Angle = 0.; // forward positive, rad/s and rad
	double LoadN = 0., CompressionM = 0., TravelRate = 0.;
	double Slip = 0., LongN = 0., LateralN = 0., Usage = 0., BudgetN = 0.;
	bool bContact = false, bLocked = false, bSpinning = false;
	EWheelSurface Surface = EWheelSurface::Asphalt;
	double SurfaceGrip = 1., GapM = 0., RoadOffsetM = 0.;
	double RoadZ = 0., VerticalMps = 0., BodyZ = 0.;
	double PatchSlip = 0.; // relaxed longitudinal slip for friction recovery
	double DriveScale = 1.; // longitudinal axis of the combined grip ellipse
	double LongUsedN() const { return LongN>0. ? LongN/DriveScale : LongN; }
};

struct FWheelState
{
	// Only the live County pawn has another motion owner to accept a fall.
	bool bLiveMotion = false;
	double RigidForkM=0., RigidSwingRad=0.; // frozen at the last suspension solution
	double SideGravity = 0.; // m/s^2 downhill along local right
	FWheelEnd Front, Rear;
	double AccelMps2 = 0., YawRate = 0., TireLossJ = 0.;
	bool bRoadModel = false, bInitialized = false;
	bool bCoupled = false, bPitchFall = false;
	double PitchRad = 0., PitchRate = 0., HeaveM = 0., HeaveRate = 0.;
	double RiderShift = 0., FrontShare = 0., SpinTorqueNm = 0.;
	double BracedAccel = 0., TorsoM = 0., LimitForceN = 0.;
};

namespace WheelDynamics
{
	// Kit-Air r09 is authored from a rear axle at -700 mm to a front at +675 mm.
	// Dynamics and contact sampling use the midpoint as their origin.
	constexpr double WheelbaseM = 1.375;
	constexpr double HalfSpanM = WheelbaseM*.5;
	constexpr double RigShiftM = .700-HalfSpanM;
	constexpr double SteeringXM = HalfSpanM-.280;
	constexpr double SwingPivotXM = -.230+RigShiftM;
	constexpr double FrontRadiusM = .295;
}

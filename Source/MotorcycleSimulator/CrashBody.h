#pragma once

#include "CoreMinimal.h"
#include "CrashCues.h"
#include "WheelDynamics.h"

class AActor;
struct FBalanceState;
struct FWheelSettings;
struct FWheelState;
struct FHitResult;

// Fixed-step game-thread body. The caller owns the single actor transform write.
// All quantities are SI, except for Unreal transforms and sweep hit coordinates.
struct FCrashBody
{
	enum class EStop : uint8 { None, DeepWater, Outside, Invalid };
	enum class EPart : uint8 { FrontWheel, RearWheel, Frame, Bar, Mirror, Fork };
	struct FEvent
	{
		FVector PointM=FVector::ZeroVector;
		double NormalMps=0., SlipMps=0.;
		bool bObstacle=false, bGrass=false;
		EPart Part=EPart::Frame;
		bool bWater=false, bGravel=false, bStrike=false, bBed=false;
		FVector ArmM=FVector::ZeroVector, Normal=FVector::UpVector;
		FlintContact::ESurface Material=FlintContact::ESurface::Barrier;
		uint32 ObjectId=0;
		bool bTrunk=false, bYielded=false;
		FVector BeforeVelocity=FVector::ZeroVector;
#if WITH_DEV_AUTOMATION_TESTS
		FVector AfterVelocity=FVector::ZeroVector, BeforeSpin=FVector::ZeroVector, AfterSpin=FVector::ZeroVector;
		FVector InstancePoint=FVector::ZeroVector, InstanceNormal=FVector::ZeroVector;
#endif
		double Time=0., NormalNs=0., TangentNs=0., RepairM=0., WorkJ=0.;
	};

	// VisualRoot is 96 cm along local +Z from the nominal contact plane.
	// Hubs are measured from that plane. Velocity and omega are world vectors
	// at the CG. UE pitch and roll use -Y and -X around the motorcycle.
	struct FSnapshot
	{
		FTransform VisualRoot=FTransform::Identity;
		FVector Velocity=FVector::ZeroVector, Omega=FVector::ZeroVector;
		FVector FrontHub={WheelDynamics::HalfSpanM,0.,.30}, RearHub={-WheelDynamics::HalfSpanM,0.,.315};
		double ForkM=0., SwingRad=0., SteeringRad=0.;
		uint8 YieldedTrim=0;
	};
	static FSnapshot Capture(const FTransform& Deck,const FWheelState& W,const FBalanceState& S,double SpeedMps);
	static bool Sweep(AActor& Bike,const FSnapshot& Start,const FSnapshot& End,FHitResult& Hit,int32& ProbeIndex);
	static FVector InertiaPerKg() { return {.19,.25,.50}; }
	void Begin(FTransform VisualRoot,FVector VelocityMps,FVector OmegaRad,bool bCommitted);
	void Begin(const FSnapshot& Snapshot,const FWheelState& W,const FWheelSettings& Settings,double Mass,bool bCommitted);
	void Strike(FVector PointM,FVector Normal,int32 ProbeIndex=INDEX_NONE,const FHitResult* Obstacle=nullptr);
	void Step(AActor& Bike,double Dt,bool bGravity=true);
	FTransform Root() const;
	double WheelJ() const;
#if WITH_DEV_AUTOMATION_TESTS
	static bool Verify(AActor& Bike);
#endif

	FVector Velocity=FVector::ZeroVector, Omega=FVector::ZeroVector;
	FVector LastNormal=FVector::UpVector;
	FVector FrontHub={WheelDynamics::HalfSpanM,0.,.30}, RearHub={-WheelDynamics::HalfSpanM,0.,.315};
	uint8 YieldedTrim=0;
	double MassKg=265., FrontSpin=0., RearSpin=0.;
	double FrontInertia=.55, RearInertia=.75, SteeringRad=0.;
	double Distance=0., Impact=0., Elapsed=0., RemainingSeconds=0.;
	bool bCrashed=false, bSleeping=false, bLanded=false, bStranded=false, bSupported=false;
	EStop Stop=EStop::None;

	// Wet contact is reversible. Only a supported, submerged rest strands.
	bool bWet=false, bSubmerged=false;
	double Immersion=0., MaxDepthM=0., IntakeDepthM=0., WetSeconds=0., FirstWetSeconds=-1.;
	FVector SplashPointM=FVector::ZeroVector;
	double SplashMps=0.;
	int32 SplashCount=0;

	// Signed work on the body. Contact work includes wheel energy exchange.
	double GravityJ=0., BuoyancyJ=0., DragJ=0., DampingJ=0., ContactJ=0., RepairJ=0.;
	int32 Exhausted=0;
	float GrassShare=0.f, GravelShare=0.f, MetalShare=0.f, SlipMps=0.f;
	uint32 BrushSerial=0;
	FVector BrushPointM=FVector::ZeroVector;
	double BrushSpeedMps=0., LastBrush=-1.;
	static constexpr int32 EventCapacity=96;
	FEvent Events[EventCapacity];
	uint32 EventCount=0;

private:
	FVector Center=FVector::ZeroVector;
	FQuat Orientation=FQuat::Identity;
	double QuietSeconds=0., SupportNs=0., DrySeconds=1.;
	bool bSplashed=false;

	void Strand(EStop Why);
	void Record(FEvent Event);
	void Move(AActor& Bike,double Dt);
	double Touchdown(double Dt,bool bGravity) const;
	void Ground(double Dt);
	void Water(double Dt);
	void Damp(double Dt);
	double KineticJ() const;
	FSnapshot Current() const;
};

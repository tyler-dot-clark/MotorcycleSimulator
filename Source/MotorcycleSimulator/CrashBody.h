#pragma once

#include "CoreMinimal.h"

class AActor;

// This solver only runs after leaving the tire model. The caller advances it
// on the ride clock and owns the single write to the actor. Nothing is ticked
// or left simulating in Chaos while the menu, pause or recovery owns the bike.
struct FCrashBody
{
	enum class EStop : uint8 { None, DeepWater, Outside, Invalid };
	struct FEvent
	{
		FVector PointM=FVector::ZeroVector;
		double NormalMps=0., SlipMps=0.;
		bool bObstacle=false, bGrass=false;
	};

	// VisualRoot is the actor with its complete visual rotation, in Unreal cm.
	// Its origin is 96 cm along local +Z from the nominal contact plane.
	// Velocity is at the centre of mass. Omega uses quaternion axes in world
	// radians/s (positive UE pitch and roll correspond to -Y and -X).
	void Begin(FTransform VisualRoot,FVector VelocityMps,FVector OmegaRad,bool bCommitted);
	void Strike(FVector PointM,FVector Normal);
	void Step(AActor& Bike,double Dt);
	FTransform Root() const;

	FVector Velocity=FVector::ZeroVector, Omega=FVector::ZeroVector;
	FVector LastNormal=FVector::UpVector;
	double Distance=0., Impact=0.; // grounded travel in metres, peak closing speed m/s
	bool bCrashed=false, bSleeping=false, bLanded=false, bStranded=false, bSupported=false;
	EStop Stop=EStop::None;
	// Audio telemetry only. The rigid body can straddle a verge after tire contact ends.
	float GrassShare=0.f;
	// The next serial overwrites the oldest event, even without an audio consumer.
	static constexpr int32 EventCapacity=4;
	FEvent Events[EventCapacity];
	uint32 EventCount=0;

private:
	FVector Center=FVector::ZeroVector;
	FQuat Orientation=FQuat::Identity;
	double QuietSeconds=0., EventDelay=0.;

	void Strand(EStop Why);
	void Record(FVector PointM,FVector Normal,bool bObstacle,bool bGrass=false);
	void Move(AActor& Bike,double Dt);
	void Ground(double Dt);
};

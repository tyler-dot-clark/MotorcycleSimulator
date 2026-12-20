#include "MotorcyclePawn.h"

#include "BikeVisuals.h"
#include "AssistedRide.h"
#include "Camera/CameraComponent.h"
#include "CountySurface.h"
#include "Engine/World.h"

namespace
{
	// Both the sprung ride and the rigid body have the same local reference
	// on the visible chassis. The upright actor origin can shift at handoff.
	FVector CrashViewTarget(const UBikeVisuals& Chassis)
	{
		return Chassis.GetComponentTransform().TransformPosition(FVector(0., 0., 57.));
	}
}

void AMotorcyclePawn::RememberRideView()
{
	if (!IsCounty()) return;
	// Cache the last actual view before physics can roll the camera's parent.
	EntryYaw = GetActorRotation().Yaw;
	ViewArm = Helmet->GetComponentLocation() - CrashViewTarget(*Bike);
	ViewGaze = Helmet->GetComponentQuat();
	ViewLens = Helmet->FieldOfView;
}

void AMotorcyclePawn::FollowCrash(float DeltaSeconds)
{
	// Orbit in world space about the chassis, independent of body spin. A
	// polar blend lets the rider cycle through opposite views without ever
	// interpolating the eye through the bike. Values are degrees and cm.
	struct FOrbit { double Yaw, Radius, Height; };
	static constexpr FOrbit Orbits[] = {
		{160., 395., 125.}, {65., 320., 108.}, {-32., 335., 123.}, {-123., 463., 229.}
	};
	const FOrbit Orbit = Orbits[ViewIndex];
	FVector Focus = CrashViewTarget(*Bike);
	const auto& Body=Ride->BodyState();
	if (Body.bWet)
	{
		// Keep the camera on the visible entry, not the submerged CG.
		if (Body.SplashCount)
		{
			const FVector Back=(Body.SplashPointM*100.-Focus).GetClampedToMaxSize2D(270.);
			Focus+=FVector(Back.X,Back.Y,0.)*(.65*FMath::SmoothStep(.2,.98,Body.Immersion));
		}
		Focus.Z=FMath::Max(Focus.Z,100.*County::WaterZ+16.);
	}
	const double Alpha = 1. - FMath::Exp(-6.5 * DeltaSeconds);
	const double From = ViewArm.Rotation().Yaw;
	const double To = EntryYaw + Orbit.Yaw * (1. - RearBlend) + HeadYaw;
	const double TurnLimit = 155. * DeltaSeconds;
	const double Azimuth = From + FMath::Clamp(Alpha * FMath::FindDeltaAngleDegrees(From, To), -TurnLimit, TurnLimit);
	const FVector Radial = FRotator(0., Azimuth, 0.).Vector();

	// Probe the requested view, not last frame's retracted arm. Otherwise
	// the camera can pump up and down when pinned close to a wall.
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(CrashView), false, this);
	const auto Reach = [&](FVector Arm)
	{
		FHitResult Hit;
		if (GetWorld()->SweepSingleByChannel(Hit, Focus, Focus + Arm, FQuat::Identity,
			ECC_Pawn, FCollisionShape::MakeSphere(13.f), Params))
			Arm *= FMath::Max(0.f, Hit.Time - .01f);
		return Arm;
	};
	const FVector Above = Radial * 28. + FVector::UpVector * 245.;
	const FVector Target = Radial * Orbit.Radius + FVector::UpVector * (Orbit.Height - 3. * HeadPitch);
	const bool bPinned = Reach(Target).SizeSquared() < FMath::Square(119.);
	const double Radius = FMath::Lerp(ViewArm.Size2D(), bPinned ? Above.Size2D() : Orbit.Radius, Alpha);
	const double Height = FMath::Lerp(ViewArm.Z, bPinned ? Above.Z : Target.Z, Alpha);
	ViewArm = Radial * Radius + FVector::UpVector * Height;

	// The terrain is procedural, outside the collision scene. Raise the arm
	// over banks and water, checking the whole sightline at <= 50 cm intervals.
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(Radius / 50.), 1, 12);
	const auto& Last = CountyPosition();
	for (int32 I = 1; I <= Steps; ++I)
	{
		const double T = double(I) / Steps;
		const auto Ground = CountySurface::Query((Focus + ViewArm * T) * .01, Radial, Last);
		if (Ground.bValid || Ground.Kind == CountySurface::EKind::Water)
		{
			const double Rise = (Ground.Z * 100. + 20. - Focus.Z) / T;
			ViewArm.Z = FMath::Max(ViewArm.Z, FMath::Min(Rise, 550.));
		}
	}

	// Use the same blocking geometry as the bike. Prefer a higher view when
	// pinned to a rail. Retraction is immediate, extension is damped above.
	const FVector Clear = Reach(ViewArm);
	if (Clear.SizeSquared() < FMath::Square(110.) && Clear.SizeSquared() < ViewArm.SizeSquared())
	{
		const FVector Escape = Reach(Above);
		ViewArm = Escape.SizeSquared() > Clear.SizeSquared() ? Escape : Clear;
	}
	else ViewArm = Clear;

	ViewLens = FMath::Lerp(ViewLens, 62.f, float(Alpha));
	ViewGaze = FQuat::Slerp(ViewGaze, (-ViewArm).Rotation().Quaternion(), 1. - FMath::Exp(-11. * DeltaSeconds));
	Helmet->SetFieldOfView(ViewLens);
	Helmet->SetWorldLocationAndRotation(Focus + ViewArm, ViewGaze);
}

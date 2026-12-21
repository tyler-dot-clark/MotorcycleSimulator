#include "MotorcyclePawn.h"

#include "BikeVisuals.h"
#include "AssistedRide.h"
#include "Camera/CameraComponent.h"
#include "CrashBrush.h"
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

	// Bushes are not physical obstacles. Score the sightline, prioritizing
	// leaves at the eye, and keep the orbit azimuth under rider control.
	int32 BrushCost(UWorld& World, FVector Focus, FVector Arm)
	{
		FVector Center;
		int32 Cost=0;
		for (int32 I=2;I<=5;++I)
		{
			const FVector P=(Focus+Arm*(.2*I))*.01;
			if (CrashBrush::Overlap(World,P,.20,Center)) Cost+=I;
		}
		return Cost;
	}
}

void AMotorcyclePawn::RememberRideView()
{
	if (!IsCounty()) return;
	// Cache the last actual view before physics can roll the camera's parent.
	EntryYaw = GetActorRotation().Yaw;
	PreviousFocus = CrashViewTarget(*Bike);
	ViewArm = Helmet->GetComponentLocation() - PreviousFocus;
	ViewGaze = Helmet->GetComponentQuat();
	ViewLens = Helmet->FieldOfView;
	ViewWidth=BrushHold=0.;
	ViewClearance=1.;
	ViewTrail=FVector::ZeroVector;
	if (Marks) ClearCrashMarks();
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
	FOrbit Orbit = Orbits[ViewIndex];
	FVector Focus = CrashViewTarget(*Bike);
	const auto& Body=Ride->BodyState();
	UpdateCrashMarks(DeltaSeconds);
	// Brief world-space lag retains the struck point and part of the trail in
	// shot as a moving bike changes direction. Wet scenes retain the spray frame.
	const double Dt=DeltaSeconds;
	ViewTrail=Body.bWet ? FVector::ZeroVector :
		((ViewTrail+PreviousFocus-Focus)*FMath::Exp(-10.*Dt)).GetClampedToMaxSize(125.);
	PreviousFocus=Focus;
	ViewWidth=Body.bWet ? 0. :
		FMath::Max(FMath::SmoothStep(3.,26.,Body.Velocity.Size()),ViewWidth*FMath::Exp(-1.8*Dt));
	Orbit.Radius+=126.*ViewWidth;
	Orbit.Height+=48.*ViewWidth;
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
	FVector Target = Radial * Orbit.Radius + FVector::UpVector * (Orbit.Height - 3. * HeadPitch);
	if (!Body.bWet && Body.Stop!=FCrashBody::EStop::Invalid)
	{
		const int32 Cost=BrushCost(*GetWorld(),Focus,Target);
		BrushHold=Cost ? .22 : FMath::Max(0.,BrushHold-Dt);
		if (BrushHold>0.)
		{
			// First look over the undergrowth. If the raised orbit is in a
			// crown, try a shorter arm below it. Hold through small gaps.
			const FVector High=Target*.64+FVector::UpVector*226.;
			const FVector Low=Target*.56+FVector::UpVector*34.;
			const int32 HighCost=BrushCost(*GetWorld(),Focus,High);
			const int32 LowCost=HighCost ? BrushCost(*GetWorld(),Focus,Low) : 0;
			if (FMath::Min(HighCost,LowCost)<=Cost)
				Target=HighCost<=LowCost ? High : Low;
		}
	}
	const bool bPinned = Reach(Target).SizeSquared() < FMath::Square(119.);
	const double Radius = FMath::Lerp(ViewArm.Size2D(), bPinned ? Above.Size2D() : Target.Size2D(), Alpha);
	const double Height = FMath::Lerp(ViewArm.Z, bPinned ? Above.Z : Target.Z, Alpha);
	ViewArm = Radial * Radius + FVector::UpVector * Height;
	const FVector Trail=ViewTrail.GetClampedToMaxSize(.26*Radius);
	FVector Eye=ViewArm+Trail;

	// The terrain is procedural, outside the collision scene. Raise the arm
	// over banks and water, checking the whole sightline at <= 50 cm intervals.
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(Eye.Size2D() / 50.), 1, 16);
	const auto& Last = CountyPosition();
	for (int32 I = 1; I <= Steps; ++I)
	{
		const double T = double(I) / Steps;
		const auto Ground = CountySurface::Query((Focus + Eye * T) * .01, Radial, Last);
		if (Ground.bValid || Ground.Kind == CountySurface::EKind::Water)
		{
			const double Rise = (Ground.Z * 100. + 20. - Focus.Z) / T;
			Eye.Z = FMath::Max(Eye.Z, FMath::Min(Rise, 550.));
		}
	}

	// Keep the bank clearance in next frame's height so the view descends
	// smoothly as the terrain drops away.
	ViewArm.Z=Eye.Z-Trail.Z;
	// Use the same blocking geometry as the bike. Prefer a higher view when
	// pinned to a rail. Retraction is immediate, extension is damped below.
	const FVector Clear = Reach(Eye);
	const double Minimum=Body.bWet ? 110. : 185.;
	if (Clear.SizeSquared() < FMath::Square(Minimum) && Clear.SizeSquared() < Eye.SizeSquared())
	{
		FVector Escape = Reach(Above);
		// A trunk parallel to the escape vector can occlude both sweeps.
		// Try the side facing away from the blocker, still sweep-tested.
		if (!Body.bWet && Escape.SizeSquared()<FMath::Square(Minimum))
		{
			const FVector Lift=Reach(FVector::UpVector*295.-Radial*85.);
			if (Lift.SizeSquared()>Escape.SizeSquared()) Escape=Lift;
		}
		Eye = Escape.SizeSquared() > Clear.SizeSquared() ? Escape : Clear;
		ViewClearance=1.;
	}
	else
	{
		// Keep the free orbit separate from the swept displacement so the
		// latter never feeds lag back into itself. Extend only into clear space.
		const double Limit=Clear.Size()/FMath::Max(1.,Eye.Size());
		ViewClearance=FMath::Min(Limit,FMath::Lerp(ViewClearance,1.,Alpha));
		Eye*=ViewClearance;
	}

	const FVector Gaze=(.62*Trail).GetClampedToMaxSize(.18*Eye.Size())-Eye;
	ViewLens = FMath::Lerp(ViewLens, float(62.+10.*ViewWidth), float(Alpha));
	// Translating the eye out of a trunk can change the bearing faster
	// than the ordinary gaze spring. Bound the angular error after entry.
	// Carry the orbit's right vector through overhead moves so vertical
	// pitch never causes a sudden 180-degree yaw reversal.
	FQuat Aim=Gaze.Rotation().Quaternion();
	if (!Body.bWet && Eye.Z>0. && Eye.SizeSquared2D()<.25*Eye.Z*Eye.Z)
		Aim=FRotationMatrix::MakeFromXY(-Eye,Radial.Cross(FVector::UpVector)).ToQuat();
	double Turn=1.-FMath::Exp(-11.*Dt);
	if (Dt>0. && !Body.bWet && Body.Elapsed>.24 && !Eye.IsNearlyZero())
	{
		const double Angle=ViewGaze.AngularDistance(Aim);
		if (Angle>.10) Turn=FMath::Max(Turn,1.-.10/Angle);
	}
	ViewGaze=FQuat::Slerp(ViewGaze,Aim,Turn);
	Helmet->SetFieldOfView(ViewLens);
	Helmet->SetWorldLocationAndRotation(Focus + Eye, ViewGaze);
}

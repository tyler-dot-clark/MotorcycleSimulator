#include "CrashBody.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CrashGeometry.h"
#include "Components/BoxComponent.h"
#include "CountySurface.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "RiderBalance.h"
#include "WheelDynamics.h"

bool FCrashBody::Verify(AActor& Bike)
{
	using namespace CrashModel;
	constexpr double Dt=1./120.;
	bool Passed=CheckFriction();

	// A stalk can carry a light touch but cannot stop a whole bike.
	// The next contact on the same side must still have the full load path.
	{
		FCrashBody Test;
		const FTransform Stand(FQuat::Identity,FVector(0.,0.,96.));
		Test.Begin(Stand,{30.,0.,0.},FVector::ZeroVector,true);
		Test.Strike({.46,-.39,1.34},-FVector::ForwardVector,Count-1);
		Passed &= Test.YieldedTrim==2 && Test.Events[0].bYielded &&
			FMath::IsNearlyEqual(Test.Events[0].NormalNs,30.,1.e-6) && Test.Velocity.X>29.;
		Test.Strike({.28,-.37,1.11},-FVector::ForwardVector,Count-5);
		Passed &= Test.YieldedTrim==10 && Test.Events[1].bYielded &&
			FMath::IsNearlyEqual(Test.Events[1].NormalNs,260.,1.e-6);
		Test.Strike({.38,0.,Height},-FVector::ForwardVector);
		Passed &= Test.Events[2].NormalNs>4000. && Test.Events[2].WorkJ<0.;
		Test.Begin(Stand,FVector::ZeroVector,FVector::ZeroVector,true);
		Passed &= Test.YieldedTrim==0;
	}

	// Identical loaded, moving snapshot for old and new transfers. Choose a
	// horizontal datum at the contact midpoint so orbital momentum is relevant
	// without the very large world-space coordinates masking a spin error.
	constexpr double Mass=265., Speed=14., Sag=.030;
	FWheelSettings Setup;
	FWheelState W;
	W.bCoupled=true;
	W.Front.CompressionM=W.Rear.CompressionM=Sag;
	W.Front.Omega=47.;
	W.Rear.Omega=49.;
	W.HeaveRate=-1.1;
	W.PitchRate=-.74;
	FBalanceState S;
	S.YawRate=.19;
	S.SideMps=.82;
	S.RollRate=.62;
	const FTransform Deck(FQuat::Identity,FVector(100.,200.,96.));
	const auto Pose=Capture(Deck,W,S,Speed);
	FCrashBody Body;
	Body.Begin(Pose,W,Setup,Mass,true);
	const FVector Origin(1.,2.,0.);
	const FVector Position(0.,0.,Height-Sag);
	const FVector Spin(-S.RollRate,-W.PitchRate,S.YawRate);
	const FVector P=Mass*FVector(Speed,S.SideMps+S.RollRate*Height,W.HeaveRate);
	const FVector L=Position.Cross(P)+Mass*Spin*FVector(.19,.25,.50)+
		FVector::RightVector*(W.Front.Omega*Setup.FrontInertia+W.Rear.Omega*Setup.RearInertia);
	const FVector Received=Body.MassKg*Body.Velocity;
	const FVector NewL=(Body.Center-Origin).Cross(Received)+Momentum(Body,Body.Orientation);
	const FVector OldL=Position.Cross(P)+Mass*Spin*FVector(.14,.36,.31);
	const double DeltaP=(P-Received).Size(), DeltaL=(L-NewL).Size();
	const double SpringJ=.5*(Setup.FrontSpring+Setup.RearSpring)*Sag*Sag;
	// Compare in world space relative to the ground datum, lowering both
	// articulated reference hubs by the same loaded chassis sag.
	const FVector FrontAt=Body.Center+Body.FrontHub-FVector(0.,0.,Height)-Origin;
	const FVector RearAt=Body.Center+Body.RearHub-FVector(0.,0.,Height)-Origin;
	const double Radius2=(Rear-Pivot).SizeSquared();
	const FVector ExpectedF=Front+Axis*(Sag/Axis.Z);
	const FVector ExpectedR(Pivot.X-FMath::Sqrt(Radius2-FMath::Square(Rear.Z+Sag-Pivot.Z)),0.,Rear.Z+Sag);
	const FVector Heave(0.,0.,-Sag);
	const double HubM=FMath::Max((FrontAt-(ExpectedF+Heave)).Size(),(RearAt-(ExpectedR+Heave)).Size());
	const double OldHubM=FMath::Max((ExpectedF-Front).Size(),(ExpectedR-Rear).Size());
	UE_LOG(LogTemp,Display,TEXT("CrashTransfer old linear 0 angular %.6f hub %.6f m new linear %.9f angular %.9f hub %.9f m spin %.2f J fixed springs %.2f J"),
		(L-OldL).Size()/L.Size(),OldHubM,DeltaP/P.Size(),DeltaL/L.Size(),HubM,Body.WheelJ(),SpringJ);
	Passed&=DeltaP<=FMath::Max(1.e-6,.005*P.Size()) && DeltaL<=FMath::Max(1.e-6,.005*L.Size()) &&
		HubM<.01 && Body.Root().Equals(Pose.VisualRoot,1.e-6) && Body.FrontSpin==W.Front.Omega && Body.RearSpin==W.Rear.Omega;

	// A centered hit can stop motion, while the same obstacle off the center
	// line applies opposite yaw. No random torque or impact-rate cooldown.
	auto HitAt=[&](double Offset)
	{
		FCrashBody B;
		B.Begin(Deck,FVector(10.,0.,0.),FVector::ZeroVector,false);
		const double Energy=B.KineticJ();
		B.Strike(B.Center+FVector(.40,Offset,0.),-FVector::ForwardVector);
		Passed&=B.bCrashed && B.EventCount==1 && B.Events[0].bStrike && B.ContactJ<0. &&
			FMath::Abs(B.KineticJ()-Energy-B.ContactJ)<1.e-6;
		return B.Omega.Z;
	};
	const double Middle=HitAt(0.), Left=HitAt(-.29), Right=HitAt(.29);
	UE_LOG(LogTemp,Display,TEXT("CrashOffset centered %.6f left %.6f right %.6f rad/s"),Middle,Left,Right);
	Passed&=FMath::Abs(Middle)<1.e-7 && Left<-.5 && Right>.5 && FMath::Abs(Left+Right)<1.e-6;

	// Isolated high-speed Chaos queries against the same box primitives used
	// for posts and outcrops. Exercise the leaning bar beyond an upright box.
	AActor* Blocker=Bike.GetWorld()->SpawnActor<AActor>();
	if (!Blocker) return false;
	auto* Box=NewObject<UBoxComponent>(Blocker);
	Blocker->SetRootComponent(Box);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
	Box->RegisterComponent();
	auto Cross=[&](FRotator Attitude,FVector Point,FVector Extent,EPart Expected)
	{
		const FVector High(0.,0.,10000.);
		FSnapshot From;
		From.VisualRoot=FTransform(Attitude,High+Attitude.RotateVector(FVector(0.,0.,96.)));
		FSnapshot To=From;
		To.VisualRoot.AddToTranslation(FVector(60.,0.,0.)); // 72 m/s at 120 Hz
		Box->SetBoxExtent(100.*Extent);
		Blocker->SetActorLocation(High+100.*Point);
		FHitResult Hit;
		int32 Index=INDEX_NONE;
		const bool Blocked=Sweep(Bike,From,To,Hit,Index);
		const int32 Piece=Blocked ? int32(FShape(From).Probes[Index].Kind) : -1;
		UE_LOG(LogTemp,Display,TEXT("CrashSweep expected=%d part=%d fraction=%.5f"),int32(Expected),Piece,Hit.Time);
		return Blocked && Piece==int32(Expected) && Hit.Time>0.f && Hit.Time<1.f;
	};
	Passed&=Cross(FRotator::ZeroRotator,{1.30,0.,1.35},{.064,.064,1.35},EPart::FrontWheel);
	Passed&=Cross(FRotator(10.,0.,0.),{1.47,0.,.35},{.18,.24,.35},EPart::FrontWheel);
	for (double Side : {-1.,1.})
	{
		const FRotator Lean(0.,0.,Side*24.);
		const FVector At=Lean.RotateVector(FVector(.24,Side*.37,1.11));
		Passed&=Cross(Lean,At+FVector(.35,0.,0.),{.075,.055,.04},EPart::Bar);
	}
	Blocker->Destroy();

	FCrashBody River;
	auto WetPose=[](double Depth)
	{
		return FTransform(FQuat::Identity,FVector(0.,0.,(County::WaterZ+.96-Depth)*100.));
	};
	River.Begin(WetPose(.04),FVector(3.,0.,2.),FVector::ZeroVector,false);
	River.Step(Bike,Dt);
	const bool Glance=River.bWet && River.Immersion>0. && !River.bCrashed && River.DragJ<0.;
	for (int32 I=0;I<6;++I) River.Step(Bike,Dt);
	const bool Clear=Glance && !River.bWet && !River.bSleeping && !River.bStranded &&
		!River.bCrashed && River.SplashCount==0 && River.Velocity.X>2.9;
	River.Begin(WetPose(1.5),FVector(6.,0.,-2.),FVector(.7,.25,1.),true);
	River.Step(Bike,Dt);
	const bool Sink=River.bSubmerged && !River.bSupported && River.DragJ<0. && River.Velocity.Z<0. &&
		River.Velocity.X>0. && River.Velocity.X<6. && River.IntakeDepthM>.5;
	River.Begin(FTransform(FQuat::Identity,FVector(0.,0.,96.)),FVector::ZeroVector,FVector::ZeroVector,true);
	for (int32 I=0;I<120;++I) River.Step(Bike,Dt);
	const bool Bridge=River.bSleeping && River.bSupported && !River.bWet && !River.bStranded;

	// Place the front tire on actual bank geometry with the rear touching
	// the river. Neither a hidden bottom nor a single probe can end the run.
	bool Shore=false;
	for (double X=4.;X<92. && !Shore;X+=.10)
	{
		const FVector P0(X,60.,County::WaterZ);
		const auto Dry=CountySurface::Query(P0+FVector(WheelDynamics::HalfSpanM,0.,0.),FVector::ForwardVector,{});
		const auto Wet=CountySurface::Query(P0-FVector(WheelDynamics::HalfSpanM,0.,0.),FVector::ForwardVector,{});
		if (!Dry.bValid || Wet.Kind!=CountySurface::EKind::Water) continue;
		River.Begin(FTransform(FQuat::Identity,100.*(P0+FVector(0.,0.,.92))),FVector::ZeroVector,FVector::ZeroVector,true);
		River.Ground(Dt);
		Shore=River.bWet && River.bSupported && River.Immersion>0. && River.Immersion<.5 && !River.bStranded;
	}
	UE_LOG(LogTemp,Display,TEXT("CrashWater glance=%d clear=%d under=%d bridge/rest=%d partial_shore=%d"),
		int32(Glance),int32(Clear),int32(Sink),int32(Bridge),int32(Shore));
	return Passed && Clear && Sink && Bridge && Shore;
}
#endif

#include "PracticeGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CrashEngineChecks.h"
#include "BikeVisuals.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MotorcyclePawn.h"
#include "MotorWorks.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "RiderSoundtrack.h"
#include "CrashBrush.h"
#include "RiderController.h"
#include "PlayerExperience.h"
#include "UnrealClient.h"

// -CountyTest -CrashReview only. Prescribe initial conditions, then advance the
// live model on the actual County collision scene. No production step hooks.
struct FCrashReview
{
	int32 Frame = 0;
	bool bComplete = false;
	bool bValid = true;
	FString Trace;
	// Separate the instantaneous change of owner from an external impulse.
	// Measure the actual component transforms before and after the switch.
	void Handoff(AMotorcyclePawn& Bike)
	{
		auto& R=Bike.TestRide();
		FRiderCommands U;
		U.bValid=U.bSteeringValid=true;
		U.Throttle=1.f;
		double PeakCm=0.;
		for (double Lean : {-49.,0.,35.})
		{
			R.Reset(FTransform(FRotator(5.,27.,0.),100.*Works::P(110.,560.,1.96)));
			R.Manual.Reset();
			auto& W=R.Manual.Wheels;
			auto& S=R.Manual.Balance.State;
			W.bCoupled=W.bRoadModel=true;
			S.RollRad=FMath::DegreesToRadians(Lean);
			R.LeanDegrees=float(Lean);
			S.BarRad=.17;
			W.PitchRad=.044;
			W.Front.CompressionM=.037;
			W.Rear.CompressionM=.018;
			W.Front.Omega=51.;
			W.Rear.Omega=46.;
			R.Speed=14.f;
			Bike.UpdateView(0.f,0.f);
			const FVector Front=Bike.Bike->FrontWheel->GetComponentLocation();
			const FVector Rear=Bike.Bike->RearWheel->GetComponentLocation();
			const FQuat Before=Bike.Bike->GetComponentQuat();
			R.Transfer(Bike.GetActorTransform(),true,TEXT("handoff test"));
			R.RunBody(0.,false);
			Bike.UpdateView(0.f,0.f);
			PeakCm=FMath::Max3(PeakCm,(Front-Bike.Bike->FrontWheel->GetComponentLocation()).Size(),
				(Rear-Bike.Bike->RearWheel->GetComponentLocation()).Size());
			bValid &= Before.Equals(Bike.Bike->GetComponentQuat(),1.e-5) && PeakCm<1. &&
				W.Front.Omega==51. && W.Rear.Omega==46. && !R.Crash.EventCount;
		}
		// Deliberately put the solver to sleep first. A regression that skips
		// the engine on an early-out cannot pass this test.
		R.Reset(FTransform(FQuat::Identity,100.*Works::P(110.,560.,.96)));
		R.Manual.Reset();
		R.Manual.Balance.State.RollRad=UE_DOUBLE_PI*.5;
		R.Manual.State.Rpm=3600.;
		R.Manual.State.Omega=3600.*UE_DOUBLE_PI/30.;
		R.Transfer(Bike.GetActorTransform(),true,TEXT("settled before tilt delay"));
		R.Crash.bSleeping=true;
		const FTransform Fixed=R.Crash.Root();
		int32 Off=0;
		for (int32 I=1; I<=120; ++I)
		{
			R.Advance(1.f/120.f,U,nullptr);
			if (!Off && !R.Shaft().bRunning) Off=I;
			bValid &= !R.Commands.Throttle && !R.Shaft().DriveNm && Fixed.Equals(Bike.GetActorTransform(),.001);
			if (I==30) bValid &= R.Shaft().bRunning && R.Shaft().Rpm<3600.;
		}
		bValid &= Off==60 && R.Manual.CrashEngine.Stop==FCrashEngine::EStop::Turnover;
		UE_LOG(LogTemp,Display,TEXT("CrashHandoff visual peak=%.6fmm sleepingCut=%d valid=%d"),PeakCm*10.,Off,int32(bValid));
	}
	FString Contacts=TEXT("case,step,event,time,part,material,x,y,z,armX,armY,armZ,normalX,normalY,normalZ,approach,slip,normalNs,tangentNs,workJ,repairM,strike\n");
	uint32 LastSerial=0;
#include "CrashFrames.inl"

	static const TCHAR* Material(CountySurface::EKind Kind)
	{
		switch (Kind)
		{
		case CountySurface::EKind::Asphalt: return TEXT("asphalt");
		case CountySurface::EKind::Gravel: return TEXT("gravel");
		case CountySurface::EKind::Grass: return TEXT("grass");
		case CountySurface::EKind::Water: return TEXT("water");
		case CountySurface::EKind::Outside: return TEXT("outside");
		default: return TEXT("none");
		}
	}

	// The ground friction column samples the projection below the body centre.
	// It estimates the coefficient on homogeneous ground. No solved impulse is inferred.
	void Observe(AMotorcyclePawn& Bike, const TCHAR* Case, int32 Step)
	{
		const auto& R = Bike.TestRide();
		const auto& W = R.Wheels();
		const auto& S = R.Balance();
		const auto& B = R.Crash;
		const FVector Actor = Bike.GetActorLocation() * .01;
		const FTransform Pose = R.bDynamic ? B.Root() : Bike.GetActorTransform();
		const FQuat FrameQ = Pose.GetRotation();
		const FVector Center = Pose.GetLocation() * .01 - .39 * FrameQ.GetAxisZ();
		const auto Ground = CountySurface::Query(Center, FrameQ.GetAxisX(), {});
		const double Mu = Ground.bValid ? FMath::Clamp(.21 + .32 * Ground.Grip, .28, .56) : 0.;
		// Upright samples use chassis velocity without the bank arm term. Marked
		// dynamic samples use exact rigid-body values, including post-strand zeros.
		FVector V = B.Velocity;
		FVector Omega = B.Omega;
		if (!R.bDynamic)
		{
			V = FrameQ.RotateVector(FVector(R.Speed, S.SideMps, 0.));
			V.Z = W.HeaveRate;
			Omega = FVector::UpVector * S.YawRate - FrameQ.GetAxisX() * S.RollRate - FrameQ.GetAxisY() * W.PitchRate;
		}
		const FVector Local = FrameQ.UnrotateVector(Omega);
		const double Translation = .5 * V.SizeSquared();
		const double Rotation = .5 * Local.Dot(Local * FCrashBody::InertiaPerKg());
		const auto& Last = B.Events[(B.EventCount + FCrashBody::EventCapacity - 1) % FCrashBody::EventCapacity];
		const auto& Delivered = R.LastImpact();
		bValid &= !Center.ContainsNaN() && !V.ContainsNaN() && !Omega.ContainsNaN() &&
			B.Stop != FCrashBody::EStop::Invalid;
		Trace.Appendf(TEXT("%s,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"),
			Case, Step, int32(R.bDynamic), int32(B.bCrashed), int32(B.bSleeping), int32(B.Stop), int32(B.bSupported),
			Actor.X, Actor.Y, Actor.Z, Center.X, Center.Y, Center.Z);
		Trace.Appendf(TEXT("%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"),
			V.X, V.Y, V.Z, Omega.X, Omega.Y, Omega.Z, FrameQ.X, FrameQ.Y, FrameQ.Z, FrameQ.W);
		Trace.Appendf(TEXT("%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"),
			Material(Ground.Kind), Ground.Z, Ground.Normal.Size2D()/FMath::Max(.01,Ground.Normal.Z), Mu,
			Translation, Rotation, Translation + Rotation + 9.81 * Center.Z, W.Front.Omega, W.Rear.Omega, B.Distance);
		Trace.Appendf(TEXT("%u,%.6f,%.6f,%d,%d,%.6f,%.6f,%.6f,%.6f,%u,%.6f,%d,"),
			B.EventCount, Last.NormalMps, Last.SlipMps, int32(Last.bObstacle), int32(Last.bGrass),
			Last.PointM.X, Last.PointM.Y, Last.PointM.Z, B.Impact, Delivered.Serial, Delivered.NormalMps, int32(Delivered.bScrape));
		Trace.Appendf(TEXT("%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%.6f,%.6f,%.6f,%d,%.4f,%d,%d,%.4f,%.4f,%u,%.4f\n"),
			B.GravityJ,B.BuoyancyJ,B.DragJ,B.DampingJ,B.ContactJ,B.RepairJ,B.WheelJ(),B.Exhausted,B.Immersion,B.MaxDepthM,
			B.IntakeDepthM,B.SplashCount,R.Shaft().Rpm,int32(R.Shaft().bRunning),int32(R.Manual.CrashEngine.Stop),
			R.Manual.CrashEngine.OverturnSeconds,R.Shaft().IntakeDistress,R.CrashSound.Evidence,R.CrashSound.PeakMps);
		if (R.bDynamic)
		{
			bValid &= Bike.GetActorTransform().Equals(Pose,1.e-5) && B.DragJ<=1.e-6 &&
				FMath::IsWithinInclusive(B.Immersion,0.,1.) && !R.Shaft().DriveNm;
			Bike.UpdateView(0.f,0.f);
			const FVector Foot=Pose.GetLocation()-FrameQ.GetAxisZ()*96.;
			bValid &= Bike.Bike->FrontWheel->GetComponentLocation().Equals(Foot+100.*FrameQ.RotateVector(B.FrontHub),.1)
				&& Bike.Bike->RearWheel->GetComponentLocation().Equals(Foot+100.*FrameQ.RotateVector(B.RearHub),.1);
		}
		if (LastSerial>B.EventCount) LastSerial=0;
		bValid &= B.EventCount-LastSerial<=B.EventCapacity;
		for (; LastSerial<B.EventCount; ++LastSerial)
		{
			const auto& E=B.Events[LastSerial%B.EventCapacity];
			const auto& P=E.PointM;
			const auto& A=E.ArmM;
			const auto& N=E.Normal;
			Contacts.Appendf(TEXT("%s,%d,%u,%.7f,%d,%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d\n"),
				Case,Step,LastSerial+1,E.Time,int32(E.Part),E.bWater ? TEXT("water") : E.bBed ? TEXT("sediment") :
				E.bObstacle ? TEXT("obstacle") : E.bGrass ? TEXT("grass") : E.bGravel ? TEXT("gravel") : TEXT("pavement"),
				P.X,P.Y,P.Z,A.X,A.Y,A.Z,N.X,N.Y,N.Z,E.NormalMps,E.SlipMps,E.NormalNs,E.TangentNs,E.WorkJ,E.RepairM,int32(E.bStrike));
		}
	}

	void Replay(AMotorcyclePawn& Bike, const TCHAR* Case, FVector Origin, double Yaw, double Speed,
		double Roll = 0., double RollRate = 0., double Vertical = 0.)
	{
		auto& R = Bike.TestRide();
		R.Reset(FTransform(FRotator(0., Yaw, 0.), 100. * Origin));
		R.Manual.Reset();
		R.Manual.bParked = false;
		R.Speed = float(Speed);
		R.Manual.Wheels.Front.Omega = Speed / .295;
		R.Manual.Wheels.Rear.Omega = Speed / .31;
		R.Manual.Wheels.HeaveRate = Vertical;
		R.Manual.Balance.State.RollRad = Roll;
		R.Manual.Balance.State.RollRate = RollRate;
		FRiderCommands Input;
		Input.bValid = Input.bSteeringValid = true;
		Observe(Bike, Case, 0);
		int32 Terminal = 0;
		const bool River=FString(Case).StartsWith(TEXT("water")) || FString(Case)==TEXT("shore");
		bool WetMotion=false,Submerged=false;
		const int32 Deadline=FString(Case)==TEXT("drop") ? 3600 : 1440;
		const bool WasValid=bValid;
		for (int32 I = 1; I <= Deadline; ++I)
		{
			R.Advance(1.f / 120.f, Input, nullptr);
			Observe(Bike, Case, I);
			WetMotion|=R.Crash.bWet && !R.IsStranded() && R.Crash.Velocity.Size()>.1;
			Submerged|=R.Crash.bSubmerged && !R.IsStranded();
			if ((R.Crash.bSleeping || R.IsStranded()) && ++Terminal >= 61) break;
		}
		if (River) bValid &= WetMotion && Submerged && Terminal>=61 && R.Crash.Stop==FCrashBody::EStop::DeepWater &&
			R.CrashSound.Splashes==1 && R.Crash.SplashCount==1 && R.Crash.DragJ<0. && !R.Shaft().bRunning;
		bValid &= !R.Crash.Exhausted;
		if (WasValid && !bValid) UE_LOG(LogTemp,Error,TEXT("CrashReview first failed fixture %s"),Case);
		UE_LOG(LogTemp,Display,TEXT("CrashReview %s hits=%u peak=%.3f grounded=%.2f sleeping=%d stop=%d"),
			Case, R.Crash.EventCount, R.Crash.Impact, R.Crash.Distance, int32(R.Crash.bSleeping), int32(R.Crash.Stop));
	}

	void Bank(AMotorcyclePawn& Bike)
	{
		const auto& Map = FCounty::Get();
		const auto& Ridge = Map.Edges[Map.FindEdge(TEXT("NJ"))];
		// Same deterministic site selection as LiveVerification phase 18.
		for (double Radius : {35.,55.,80.,110.,145.,180.,270.})
		for (double D = 175.; D < Ridge.Length - 100.; D += 10.)
		for (double Side : {-1.,1.})
		{
			const auto Pt = Ridge.At(D);
			FVector P = Pt.P + Pt.R * Side * Radius;
			const auto Ground = CountySurface::Query(P, Pt.T, {});
			if (!Ground.bValid || Ground.Normal.Z > .948 || Ground.Normal.Z < .65 || Ground.Road.bValid) continue;
			const FVector Down = Ground.Normal.GetSafeNormal2D();
			const auto Below = CountySurface::Query(P + Down * 12., Down, {});
			if (!Below.bValid || Below.Z > Ground.Z - 3.85 || Below.Road.bValid) continue;
			P.Z = Ground.Z + 2.96;
			Replay(Bike, TEXT("bank"), P, Down.Rotation().Yaw, 5., .6, 2.);
			P.Z += 6.;
			Replay(Bike, TEXT("bank_drop"), P, Down.Rotation().Yaw, 13., .1, .5);
			return;
		}
		UE_LOG(LogTemp,Error,TEXT("CrashReview bank fixture unavailable"));
		bValid = false;
	}

	void Shore(AMotorcyclePawn& Bike)
	{
		// Enter from solid turf. Require a clear path to the river but leave both
		// the bank geometry and the decision to transfer to the live ride.
		const FVector West(-1.,0.,0.);
		FCollisionQueryParams Query(SCENE_QUERY_STAT(ReviewShore), false, &Bike);
		for (double Y = 60.; Y < 620.; Y += 5.)
		{
			for (double X = 15.; X <= 85.; X += 1.)
			{
				const FVector P(X,Y,0.);
				const auto Ground = CountySurface::Query(P, West, {});
				if (Ground.Kind != CountySurface::EKind::Grass || Ground.Normal.Z < .93 ||
					CountySurface::Query(P+West*15., West, {}).Kind != CountySurface::EKind::Water) continue;
				const FVector Start(X,Y,Ground.Z+.96);
				if (Bike.GetWorld()->SweepTestByChannel(Start*100., FVector(X-17.,Y,County::WaterZ)*100.,
					FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(125.f), Query)) continue;
				Replay(Bike, TEXT("shore"), Start, 180., 14.);
				return;
			}
		}
		UE_LOG(LogTemp,Error,TEXT("CrashReview shore fixture unavailable"));
		bValid = false;
	}

	void Tick(UWorld& World)
	{
		if (bComplete || ++Frame < 8) return;
		bComplete = true;
		auto* PC = World.GetFirstPlayerController();
		auto* Bike = PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		bValid = Bike && Bike->IsCounty() && Bike->TestRide().UsesCoupled();
		if (bValid)
		{
			bValid &= CrashEngineChecks::Verify();
			bValid &= FCrashSound::Verify();
			bValid &= FCrashBody::Verify(*Bike);
			Handoff(*Bike);
			Trace = TEXT("case,step,dynamic,crash,sleep,stop,support,ax,ay,az,cx,cy,cz,vx,vy,vz,wx,wy,wz,qx,qy,qz,qw,")
				TEXT("surface,z,grade,mu,linear,angular,total,front,rear,slide,events,closing,slip,wall,grass,ex,ey,ez,peak,serial,normal,scrape,")
				TEXT("gravityJ,buoyancyJ,dragJ,dampingJ,contactJ,repairJ,wheelJ,exhausted,immersion,depth,intake,splashes,rpm,running,shutdown,overturn,distress,evidence,soundPeak\n");
			Replay(*Bike, TEXT("low_side"), Works::P(110., 560., .96), -90., 16., 1.04, 1.2);
			Replay(*Bike, TEXT("hard_wall"), Works::P(230., 616., .96), 90., 9.);
			Replay(*Bike, TEXT("hard_rail"), FVector(-32., 3.35, .96), 37., 14.);
			Replay(*Bike, TEXT("scrape_rail"), FVector(-32., 3.35, .96), 5., 14.);
			Replay(*Bike, TEXT("gravel"), Works::P(185., 625., .96), 180., 10., 1.04, 1.2);
			Replay(*Bike, TEXT("pad"), Works::P(245., 565., .96), 180., 10., 1.04, 1.2);
			Replay(*Bike, TEXT("turf"), Works::P(120., 560., .96), -90., 10., 1.04, 1.2);
			Replay(*Bike, TEXT("shallow"), Works::P(110., 560., 1.6), -90., 10.);
			Replay(*Bike, TEXT("drop"), Works::P(110., 560., 8.96), -90., 10.);
			Replay(*Bike, TEXT("water"), FVector(0., 0., -2.), 0., 2.);
			bValid &= Bike->TestRide().Crash.Stop == FCrashBody::EStop::DeepWater;
			Replay(*Bike, TEXT("water_fast"), FVector(0., 0., -2.), 90., 16., .4, .4, -12.);
			Replay(*Bike, TEXT("water_clearance"), FVector(0., 0., -2.), 0., 2., 0., 0., -25.);
			Shore(*Bike);
			Bank(*Bike);
			const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("RiderExperienceReview"));
			const FString Path = FPaths::Combine(Folder, TEXT("Crash-") + FGuid::NewGuid().ToString() + TEXT(".csv"));
			IFileManager::Get().MakeDirectory(*Folder, true);
			bValid &= FFileHelper::SaveStringToFile(Trace, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			bValid &= FFileHelper::SaveStringToFile(Contacts, *(Path+TEXT(".contacts.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			UE_LOG(LogTemp,Display,TEXT("CrashReview trace=%s"), *Path);
		}
		UE_LOG(LogTemp,Display,TEXT("CrashReview %s"), bValid ? TEXT("PASSED") : TEXT("FAILED"));
		FPlatformMisc::RequestExit(false);
	}
};

void StartCrashReview(APracticeGameMode* Mode)
{
	auto Review = MakeShared<FCrashReview>();
	if (FParse::Param(FCommandLine::Get(),TEXT("CrashFrames")))
	{
		FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(Mode,[Mode,Review](UWorld* World,ELevelTick,float)
		{
			if (World==Mode->GetWorld()) Review->FrameTick(*World);
		});
		return;
	}
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode, [Mode, Review](UWorld* World, ELevelTick, float)
	{
		if (World == Mode->GetWorld()) Review->Tick(*World);
	});
}
#endif

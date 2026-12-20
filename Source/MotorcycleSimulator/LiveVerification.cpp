#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyMap.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/UObjectIterator.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "UnrealClient.h"

// Initial conditions only. Thereafter the live pawn owns every simulation step.
// Feedback updates at 30 Hz regardless of render rate.
struct FLiveVerification
{
	int32 Phase=0,Checks=0,Off=0,Failures=0,Last=-1,Resets=0;
	uint64 Base=0;
	double Time=0.,MaxSlip=0.,MaxUsage=0.;
	bool Done=false,Touched=false;
	int32 Bridge=0,Crossed=0,Air=0;
	double Wait=0.,Peak=0.,AirSpeed=0.;
	uint64 Frozen=0;
	int32 DeepAt=0;
	bool SawWet=false,SawSink=false;
	FVector At=FVector::ZeroVector;
	FTransform Safe,Rest;
	const bool Cockpit=FParse::Param(FCommandLine::Get(),TEXT("LiveCockpit"));
	// Only the discarded constant wind loop used a plain procedural wave.
	// Engine, environment, score and cues use dedicated generator classes.
	static int32 BackgroundSources()
	{
		int32 Count=0;
		for (TObjectIterator<UAudioComponent> It; It; ++It)
		{
			if (It->IsPlaying() && It->GetSound() && It->GetSound()->GetClass()==USoundWaveProcedural::StaticClass()) ++Count;
		}
		return Count;
	}
	int32 TitleSources=-1;
	const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("LiveShots"));
	void Check(bool OK,const TCHAR* What)
	{
		++Checks;
		if (!OK)
		{
			++Failures;
			UE_LOG(LogTemp,Error,TEXT("LiveTest phase=%d failed %s"),Phase,What);
		}
	}
	void Finish()
	{
		Done=true;
		UE_LOG(LogTemp,Display,TEXT("LiveTest %s checks=%d failures=%d"),Failures ? TEXT("FAILED") : TEXT("PASSED"),Checks,Failures);
		FPlatformMisc::RequestExit(false);
	}
	void Shot(int32 Step)
	{
		if (Shots) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Live23_%02d_%04d"),Phase,Step),true,true);
	}
	void Seed(AMotorcyclePawn& Bike,FTransform Pose,double Velocity)
	{
		auto& R=Bike.TestRide();
		R.Reset(Pose);
		R.Manual.Reset();
		R.Manual.bParked=false;
		R.Speed=float(Velocity);
		R.Manual.Wheels.Front.Omega=Velocity/.295;
		R.Manual.Wheels.Rear.Omega=Velocity/.31;
		Bike.RoadTestInput=FVector2D::ZeroVector;
		Base=R.Clock.Total.Executed;
		Last=-1;
		MaxSlip=MaxUsage=0.;
		Off=0;
	}
	void Tick(UWorld& World,float Dt)
	{
		if (Done) return;
		auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
		auto* Pawn=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		if (!Pawn || !PC->Experience || !PC->GetCountyMap()) return;
		auto& Bike=*Pawn;
		auto& R=Bike.TestRide();
		auto& E=*PC->Experience;
		const auto& Map=FCounty::Get();
		const auto& AB=Map.Edges[Map.FindEdge(TEXT("AB"))];
		const auto& W=R.Wheels();
		const auto& S=R.Balance();
		const auto& Body=R.Crash;
		const FVector P=Bike.GetActorLocation()*.01;
		auto Send=[&](FKey K,EInputEvent Type,float Value){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,Value,Type==IE_Axis ? 1 : 0,FInputDeviceId::CreateFromInternalId(423)));};
		auto Tap=[&](FKey K){ Send(K,IE_Pressed,1.f); Send(K,IE_Released,0.f); };
		const FKey A=EKeys::Gamepad_FaceButton_Bottom;
		Time+=Dt;
		if (Time>170.) { Check(false,TEXT("timeout")); return Finish(); }
		if (Phase==0)
		{
			PC->bReplayPadAxes=true;
			if (E.IsTitle() && !E.Ready()) return;
			if (E.IsTitle())
			{
				if (Cockpit) TitleSources=BackgroundSources();
				Tap(A);
			}
			if (Time<2. || !R.Commands.bValid) return;
			Check(R.UsesCoupled() && Bike.IsCounty(),TEXT("live county"));
			Phase=1;
		}
		// Freeze only the test pawn at speed for a same-pose, converged AA reference.
		if (Cockpit)
		{
			if (Phase==1)
			{
				Seed(Bike,Map.Spawn(Map.FindEdge(TEXT("BC")),68.),32.);
				Phase=40;
				return;
			}
			if (Phase==40)
			{
				const int32 Steps=int32(R.Clock.Total.Executed-Base);
				if (Steps<240) return;
				UE_LOG(LogTemp,Display,TEXT("CockpitQA mph=%d steps=%d titleAir=%d rideAir=%d xyz=%s"),
					R.GetDisplaySpeedMph(),Steps,TitleSources,BackgroundSources(),*P.ToString());
				Check(TitleSources==0 && BackgroundSources()==0,TEXT("no legacy wind loop"));
				Check(R.CanCredit() && R.GetDisplaySpeedMph()>=60,TEXT("moving on Hurricane Creek"));
				Shot(Steps);
				Rest=Bike.GetActorTransform();
				Bike.SetActorTickEnabled(false);
				Phase=41;
				Wait=1.;
				return;
			}
			if ((Wait-=Dt)>0. || FScreenshotRequest::IsScreenshotRequested()) return;
			if (Phase==41)
			{
				Check(Rest.Equals(Bike.GetActorTransform()),TEXT("same camera reference pose"));
				Shot(0);
				Phase=42;
				Wait=.2;
				return;
			}
			return Finish();
		}
		const FFlintPoint Start=AB.At(270.);
		auto Excursion=[&]()
		{
			Seed(Bike,FTransform(Start.T.Rotation()+FRotator(0.,-9.,0.),100.*(Start.P-3.45*Start.R+FVector(0,0,.96))),8.7);
		};
		if (Phase==1)
		{
			Excursion();
			Phase=FParse::Param(FCommandLine::Get(),TEXT("LiveBank")) ? 18 : 2;
			return;
		}
		const int32 N=int32(R.Clock.Total.Executed-Base);
		const double Y=(P-Start.P).Dot(Start.R);
		const double V=R.Speed;
		auto Trace=[&]()
		{
			UE_LOG(LogTemp,Display,TEXT("LiveTest %d t=%d p=%.4f,%.4f,%.4f y=%.2f v=%.3f side=%.2f roll=%.1f load=%.0f/%.0f grip=%.2f/%.2f slip=%.3f/%.3f use=%.2f/%.2f valid=%d down=%d sleep=%d slide=%.4f impact=%.4f"),
				Phase,N,P.X,P.Y,P.Z,Y,V,S.SideMps,R.LeanDegrees,W.Front.LoadN,W.Rear.LoadN,W.Front.SurfaceGrip,W.Rear.SurfaceGrip,
				S.FrontSlipRad,S.RearSlipRad,W.Front.Usage,W.Rear.Usage,int32(R.CountyPose.bValid),int32(R.IsCrashed()),int32(Body.bSleeping),Body.Distance,Body.Impact);
		};
		if (Phase==2 || Phase==3)
		{
			if (N%4 || Last==N) return;
			Last=N;
			MaxSlip=FMath::Max3(MaxSlip,FMath::Abs(S.FrontSlipRad),FMath::Abs(S.RearSlipRad));
			MaxUsage=FMath::Max3(MaxUsage,W.Front.Usage,W.Rear.Usage);
			if (N%60==0) Trace();
			if (N==60 || N==360 || N==456 || N==516 || N==588 || N==744 || N==1140 || N==900 || N==1360) Shot(N);
			if (N==360) Safe=Bike.GetSafePose();
			if (N==60) Check(W.Front.SurfaceGrip<W.Rear.SurfaceGrip,TEXT("independent tires"));
			if (N==720) Check(Bike.GetSafePose().Equals(Safe),TEXT("no off-road safe pose"));
			if (N>=360 && N<=720 && !R.CountyPose.bValid && Y< -6.1 && W.Front.bContact && W.Rear.bContact &&
				W.Front.SurfaceGrip<=.41 && W.Rear.SurfaceGrip<=.41 && !R.bDynamic && !R.CanCredit()) Off+=4;
			const double Aim=N<744 ? -8.5 : -1.7;
			const double Vy=Bike.GetActorForwardVector().Dot(Start.R)*V+Bike.GetActorRightVector().Dot(Start.R)*S.SideMps;
			const double Steer=FMath::Clamp((.65*(Aim-Y)-1.6*Vy)/FMath::Max(2.,7.),-.38,.38);
			Bike.RoadTestInput=FVector2D(0.,Phase==3 && N>=360 ? -1. : Steer);
			if (Phase==2 && N>=1440)
			{
				Check(Off>=360,TEXT("three seconds off graph, both tires"));
				Check(R.CanCredit() && V>.5 && !R.IsFallen() && !R.Shaft().bKilled,TEXT("steer back under power available"));
				Excursion(); Phase=3;
			}
			else if (Phase==3 && N>=1440)
			{
				Check(R.IsCrashed() && S.bFallen && MaxUsage>.85 && MaxSlip>.03 && Body.Distance>.6,TEXT("breakaway and translation"));
				Check(Body.bSleeping && R.Shaft().bKilled,TEXT("settled with propulsion cut"));
				Rest=Bike.GetActorTransform();
				Phase=4;
			}
			return;
		}
		if (Phase==4)
		{
			if (N<2644) return;
			Check(Body.bSleeping && Rest.Equals(Bike.GetActorTransform(),.00001),TEXT("ten seconds at rest"));
			Trace();
			Shot(N);
			if (FParse::Param(FCommandLine::Get(),TEXT("LiveShort"))) return Finish();
			Phase=5;
		}
		const FKey StartKey=EKeys::Gamepad_Special_Right,Back=EKeys::Gamepad_Special_Left;
		const FKey RT=EKeys::Gamepad_RightTriggerAxis,Recover=EKeys::Gamepad_FaceButton_Top;
		auto Tip=[&](double Speed)
		{
			Seed(Bike,Map.Spawn(Map.FindEdge(TEXT("AB")),380.),Speed);
			Bike.RoadTestInput.Reset();
			R.Manual.Balance.State.RollRad=1.04;
			R.Manual.Balance.State.RollRate=1.2;
			Safe=Bike.GetSafePose();
			Resets=Bike.GetResetCount();
			At=Bike.GetActorLocation()*.01;
		};
		auto Recovered=[&]()
		{
			Check(Bike.GetResetCount()==Resets+1 && !R.bDynamic && !R.GetGear() && !R.Speed && !R.Shaft().bRunning &&
				!Body.EventCount && !Body.Distance && Bike.GetActorTransform().Equals(Safe,.05),TEXT("exactly one safe recovery"));
		};
		auto Rail=[&](double Degrees)
		{
			Seed(Bike,FTransform(FRotator(0.,Degrees,0.),FVector(-3200.,335.,96.)),14.);
			Touched=false;
		};
		switch (Phase)
		{
		case 5:
			Safe=Bike.GetSafePose();
			Resets=Bike.GetResetCount();
			Tap(Recover);
			Phase=6;
			return;
		case 6:
			if (N<2684) return;
			Recovered();
			Tip(0.);
			Phase=7;
			return;
		case 7:
			if (N<720) return;
			Trace();
			Check(Body.bSleeping && (At-P).Size()<2. && Body.Distance<1.7,TEXT("standing tip nearby"));
			Tip(15.);
			Phase=8;
			return;
		case 8:
			if (N<48) return;
			Trace();
			Check(R.IsCrashed() && (At-P).Size()>3. && V>7. && Body.Omega.Size()>.1 && !R.CanCredit(),TEXT("moving tip keeps translation and rotation"));
			Rest=Bike.GetActorTransform();
			Frozen=R.Clock.Total.Executed;
			Tap(StartKey);
			Wait=.4;
			Phase=9;
			return;
		case 9:
			if ((Wait-=Dt)>0.) return;
			Check(E.IsOpen() && Rest.Equals(Bike.GetActorTransform()) && Frozen==R.Clock.Total.Executed,TEXT("paused mid-slide"));
			Tap(StartKey);
			Phase=10;
			return;
		case 10:
			if (N<96) return;
			Check(!E.IsOpen() && V>3. && !Rest.Equals(Bike.GetActorTransform()),TEXT("resume motion"));
			Send(RT,IE_Axis,1.f);
			Tap(Recover);
			Phase=11;
			return;
		case 11:
			Send(RT,IE_Axis,1.f);
			if (N<144) return;
			Recovered();
			Check(!R.Commands.Throttle && PC->IsAwaitingNeutral(),TEXT("held gas inhibited"));
			Send(RT,IE_Axis,0.f);
			Phase=12;
			return;
		case 12:
			if (N<180) return;
			Check(!PC->IsAwaitingNeutral(),TEXT("release gate clears"));
			Rail(5.);
			Phase=13;
			return;
		case 13:
			Touched|=R.LastImpact().bScrape;
			if (N<144) return;
			Trace();
			Check(Touched && !R.IsCrashed() && V>10. && P.Y<4.6 && P.X> -19.,TEXT("glancing rail retains tangent"));
			Rail(37.);
			Phase=14;
			return;
		case 14:
			if (N==60 || N==144 || N==480) { Trace(); Shot(N); }
			Check(P.Y<4.85,TEXT("no rail tunneling"));
			if (N<960) return;
			Trace();
			Check(R.IsCrashed() && Body.Impact>5. && Body.Distance>1. && V<.5,TEXT("hard rail impact"));
			Seed(Bike,Map.Spawn(0,260.),12.);
			Bike.CycleView();
			Phase=15;
			return;
		case 15:
			// An upward crest impulse after preload, no suspension contact override.
			if (N==12)
			{
				R.Manual.Wheels.HeaveRate=3.6;
				At=P;
				Peak=P.Z;
				Air=0;
			}
			if (R.IsAirborne())
			{
				if (Air) Check(FMath::Abs(Body.Velocity.Z-AirSpeed+9.81*Dt)<.015,TEXT("one gravity"));
				AirSpeed=Body.Velocity.Z;
				Peak=FMath::Max(Peak,P.Z);
				++Air;
			}
			if (N==60 || N==144) { Trace(); Shot(N); }
			if (N<216) return;
			Check(Air>=8 && Peak-At.Z>.3 && R.CanCredit() && V>9. && !R.bDynamic,TEXT("crest, unload, land upright"));
			Bridge=0;
			Phase=16;
			return;
		case 16:
			while (Bridge<Map.Edges.Num() && !Map.Edges[Bridge].bBridge) ++Bridge;
			if (Bridge>=Map.Edges.Num())
			{
				Check(Crossed==4,TEXT("all four bridge crossings"));
				Phase=18;
				return;
			}
			{
				const auto& Edge=Map.Edges[Bridge];
				for (const auto& Pt:Edge.Samples) if (FMath::Abs(Pt.P.X)<2.1)
				{
					Seed(Bike,Map.Spawn(Bridge,Pt.D-72.),20.);
					At=Bike.GetActorLocation()*.01;
					Phase=17;
					return;
				}
				Check(false,TEXT("bridge approach"));
				return Finish();
			}
		case 17:
			if (!R.CanCredit() || R.CountyPose.Edge!=Bridge || R.bDynamic)
			{
				Trace();
				Check(false,TEXT("bridge continuity"));
			}
			else if ((P-At).Size2D()<140. && N<1200) return;
			else if ((P-At).Size2D()>=140.) ++Crossed;
			Trace();
			++Bridge;
			Phase=16;
			return;
		case 18:
		{
			// Search the actual mountain mesh for a steep, continuous bank.
			const auto& Ridge=Map.Edges[Map.FindEdge(TEXT("NJ"))];
			for (double Radius:{35.,55.,80.,110.,145.,180.,270.})
			for (double D=175.; D<Ridge.Length-100.; D+=10.)
			for (double Side:{-1.,1.})
			{
				const auto Pt=Ridge.At(D);
				FVector Bank=Pt.P+Pt.R*Side*Radius;
				const auto Ground=CountySurface::Query(Bank,Pt.T,{});
				if (!Ground.bValid || Ground.Normal.Z>.948 || Ground.Normal.Z<.65 || Ground.Road.bValid) continue;
				const FVector Down=Ground.Normal.GetSafeNormal2D();
				const auto Below=CountySurface::Query(Bank+Down*12.,Down,{});
				if (!Below.bValid || Below.Z>Ground.Z-3.85 || Below.Road.bValid) continue;
				Bank.Z=Ground.Z+2.96;
				UE_LOG(LogTemp,Display,TEXT("LiveTest bank D=%.2f side=%.0f radius=%.0f slope=%.3f"),D,Side,Radius,Ground.Normal.Size2D()/Ground.Normal.Z);
				Seed(Bike,FTransform(Down.Rotation(),100.*Bank),5.);
				R.Manual.Balance.State.RollRad=.6;
				R.Manual.Balance.State.RollRate=2.;
				At=Bank;
				Phase=19;
				return;
			}
			Check(false,TEXT("bank fixture"));
			return Finish();
		}
		case 19:
			if (N==36 || N==180 || N==456) { Trace(); Shot(N); }
			if (N<480) return;
			Check(R.IsCrashed() && !R.CountyPose.bValid && At.Z-P.Z>3. && Body.Distance>1.,TEXT("down steep bank"));
			{
				const auto Beneath=CountySurface::Query(FVector(0.,0.,-2.),FVector::ForwardVector,{});
				Check(!Beneath.Road.bValid && Beneath.Z< -2.,TEXT("no deck from below"));
				Seed(Bike,FTransform(FRotator::ZeroRotator,FVector(0.,0.,-200.)),2.);
			}
			Phase=20;
			return;
		case 20:
			SawWet|=Body.bWet && !R.IsStranded() && Body.Velocity.Size()>.1;
			SawSink|=Body.bSubmerged && !R.IsStranded() && Body.DragJ<0.;
			if (R.IsStranded())
			{
				if (!DeepAt) DeepAt=N;
				Check(Body.Root().Equals(Bike.GetActorTransform(),.001),TEXT("deep pose published"));
			}
			if (!DeepAt && N<960) return;
			if (N<DeepAt+60) return;
			Check(SawWet && SawSink && DeepAt>0 && DeepAt<=960 && Body.SplashCount==1 && !R.Shaft().bRunning,TEXT("continuous river entry"));
			Check(R.IsStranded() && Body.Stop==FCrashBody::EStop::DeepWater && !E.IsOpen(),TEXT("submerged, nonmodal"));
			Safe=Bike.GetSafePose();
			Resets=Bike.GetResetCount();
			Send(EKeys::R,IE_Pressed,1.f);
			Phase=21;
			return;
		case 21:
			if (N<DeepAt+88) return;
			Send(EKeys::R,IE_Released,0.f);
			Recovered();
			Phase=22;
			return;
		case 22:
			if (N<DeepAt+140) return;
			Tip(16.);
			Phase=23;
			return;
		case 23:
			if (N<48) return;
			Rest=Bike.GetActorTransform();
			Frozen=R.Clock.Total.Executed;
			Tap(Back);
			Tap(EKeys::K);
			Wait=.3;
			Phase=24;
			return;
		case 24:
			if ((Wait-=Dt)>0.) return;
			Check(PC->IsMapOpen() && Frozen==R.Clock.Total.Executed && Rest.Equals(Bike.GetActorTransform()) &&
				R.Shaft().bKilled && PC->Events.Delivered[3]>0,TEXT("map freeze and kill"));
			Tap(EKeys::Gamepad_RightShoulder); Tap(EKeys::Gamepad_RightShoulder);
			Tap(A); Tap(EKeys::Gamepad_DPad_Right); Tap(A);
			Wait=2.4;
			Phase=25;
			return;
		case 25:
			if ((Wait-=Dt)>0.) return;
			Check(!E.IsOpen() && Bike.GetResetCount()==Resets+1 && R.CountyPose.bLot && !R.bDynamic &&
				!R.Speed && !Body.EventCount && !Body.Distance && !R.Shaft().bRunning,TEXT("confirmed travel clears moving body"));
			Tip(15.);
			Phase=26;
			return;
		case 26:
			if (N<48) return;
			Rest=Bike.GetActorTransform();
			Frozen=R.Clock.Total.Executed;
			PC->HandlePadLoss();
			Wait=.4;
			Phase=27;
			return;
		case 27:
			if ((Wait-=Dt)>0.) return;
			Check(E.Lost() && E.IsOpen() && Frozen==R.Clock.Total.Executed && Rest.Equals(Bike.GetActorTransform()),TEXT("disconnect freezes body"));
			PC->HandlePadConnection(FInputDeviceId::CreateFromInternalId(423));
			Tap(EKeys::Escape);
			Wait=.5;
			Phase=28;
			return;
		case 28:
			if ((Wait-=Dt)>0.) return;
			Check(!E.IsOpen() && !Rest.Equals(Bike.GetActorTransform()) && R.IsCrashed() && !R.Shaft().bRunning,TEXT("reconnect resumes without ignition"));
			Send(EKeys::Gamepad_RightX,IE_Axis,.85f);
			Tap(EKeys::V);
			Wait=1.5;
			Phase=29;
			return;
		case 29:
			if (Wait>.25 && Wait-Dt<=.25) Shot(N);
			if ((Wait-=Dt)>0.) return;
			Send(EKeys::Gamepad_RightX,IE_Axis,0.f);
			Check(R.IsCrashed() && !R.Commands.Throttle && FMath::Abs(R.Commands.LookYaw)>.1f,TEXT("orbit while down"));
			Seed(Bike,FTransform(FRotator::ZeroRotator,FVector(1500000.,0.,0.)),2.);
			Phase=30;
			return;
		case 30:
			if (N<12) return;
			Check(R.IsStranded() && Body.Stop==FCrashBody::EStop::Outside && !E.IsOpen(),TEXT("unclamped boundary"));
			// Enter a different road without a connecting node. Old identity
			// must not override both physical tire samples on the new strip.
			{
				const auto Site=Map.Edges[Map.FindEdge(TEXT("FG"))].At(165.);
				FVector Edge=Site.P+Site.R*7.8;
				Edge.Z=CountySurface::Query(Edge,-Site.R,{}).Z+.96;
				Seed(Bike,FTransform((-Site.R).Rotation(),100.*Edge),4.5);
				R.CountyPose=Map.Locate(Start.P,Start.T,{});
			}
			Phase=31;
			return;
		case 31:
			if (N<204) return;
			Trace();
			Check(R.CanCredit() && R.CountyPose.Edge==Map.FindEdge(TEXT("FG")),TEXT("new road from field"));
			break;
		}

		Finish();
	}
};

void StartLiveVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<FLiveVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif

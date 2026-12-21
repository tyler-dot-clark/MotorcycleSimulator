#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "MotorWorks.h"
#include "BikeVisuals.h"
#include "CountyGraphics.h"
#include "CountyClock.h"
#include "MotorcyclePawn.h"
#include "PracticeLot.h"
#include "RiderController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

namespace BeamVerification
{
	struct FSite
	{
		const TCHAR* Label;
		const TCHAR* Edge;
		double Metres;
		float Lock=0.f;
		bool Golden=false, Dark=false;
		double Hour=-1.;
		double X=0., Y=0., Yaw=0.;
	};
	constexpr FSite Sites[]={
		{TEXT("Day"),TEXT("AB"),134.},
		{TEXT("Shade"),TEXT("DE"),355.},
		{TEXT("Golden"),TEXT("AB"),94.,0,true},
		{TEXT("Dark"),TEXT("AB"),94.,0,false,true},
		{TEXT("Left"),TEXT("AB"),94.,-35,false,true},
		{TEXT("Right"),TEXT("AB"),94.,35,false,true}
	};

	constexpr FSite CycleSites[]={
		{TEXT("Evening"),TEXT("CJ"),0.,0,false,false,18.},
		{TEXT("Midnight"),TEXT("CJ"),0.,0,false,false,0.},
		{TEXT("Dawn"),TEXT("CJ"),0.,0,false,false,6.},
		{TEXT("Blue"),TEXT("CJ"),0.,0,false,false,21.},
		{TEXT("Porch"),TEXT("KL"),49.,0,false,false,22.,269.,703.,-81.},
		{TEXT("RiverDusk"),TEXT("EF"),642.,0,false,false,19.35,2.,1446.7,-75.},
		{TEXT("RiverDawn"),TEXT("EF"),642.,0,false,false,5.9,2.,1446.7,-75.},
		{TEXT("Sunset"),TEXT("KL"),320.,0,false,false,19.15,2.,722.4,-8.},
		{TEXT("Sunrise"),TEXT("KL"),320.,0,false,false,6.,2.,722.4,102.},
		{TEXT("Ridge"),TEXT("NJ"),1350.,0,false,false,12.},
		{TEXT("Yard"),TEXT("KL"),64.,0,false,false,22.,230.,620.,-90.},
		{TEXT("Milltown"),TEXT("WH"),64.,0,false,false,22.},
		{TEXT("Store"),TEXT("AB"),64.,0,false,false,22.},
		// Both standards are outside the head-on store view. Look along the bays.
		{TEXT("StoreWest"),TEXT("AB"),64.,0,false,false,22.,-1120.,19.,157.},
		{TEXT("StoreEast"),TEXT("AB"),64.,0,false,false,22.,-1112.,19.,23.},
		{TEXT("StoreEastDay"),TEXT("AB"),64.,0,false,false,12.,-1112.,19.,23.}
	};

	// Reproduce measured 60 Hz EveningRoutes checkpoints with matched lamps
	// off/on. These fixed capture poses never change a rider's sky or clock.
	constexpr FSite RouteSites[]={
		{TEXT("AB300"),TEXT("AB"),300.12,0,false,false,18.+25.800/CountyClock::HourSeconds},
		{TEXT("AB600"),TEXT("AB"),600.14,0,false,false,18.+49.483/CountyClock::HourSeconds},
		{TEXT("AB900"),TEXT("AB"),900.02,0,false,false,18.+73.050/CountyClock::HourSeconds},
		{TEXT("AB1191"),TEXT("AB"),1190.60,0,false,false,18.+96.000/CountyClock::HourSeconds},
		{TEXT("AB1200"),TEXT("AB"),1200.11,0,false,false,18.+96.750/CountyClock::HourSeconds},
		{TEXT("AB1500"),TEXT("AB"),1500.13,0,false,false,18.+120.450/CountyClock::HourSeconds},
		{TEXT("BC300"),TEXT("BC"),300.19,0,false,false,18.+163.517/CountyClock::HourSeconds},
		{TEXT("BC600"),TEXT("BC"),600.09,0,false,false,18.+187.650/CountyClock::HourSeconds},
		{TEXT("BC900"),TEXT("BC"),900.13,0,false,false,18.+211.700/CountyClock::HourSeconds},
		{TEXT("CJ300"),TEXT("CJ"),300.08,0,false,false,18.+259.267/CountyClock::HourSeconds},
		{TEXT("CJ556"),TEXT("CJ"),556.18,0,false,false,18.+279.800/CountyClock::HourSeconds},
		{TEXT("CJ600"),TEXT("CJ"),600.09,0,false,false,18.+283.283/CountyClock::HourSeconds},
		{TEXT("CJ900"),TEXT("CJ"),900.04,0,false,false,18.+307.033/CountyClock::HourSeconds},
		{TEXT("CJ1200"),TEXT("CJ"),1200.11,0,false,false,18.+330.867/CountyClock::HourSeconds},
		{TEXT("CJ1500"),TEXT("CJ"),1500.06,0,false,false,18.+354.383/CountyClock::HourSeconds},
		{TEXT("CJ1800"),TEXT("CJ"),1800.16,0,false,false,18.+378.367/CountyClock::HourSeconds},
		{TEXT("ABCJD"),TEXT("JD"),73.48,0,false,false,18.+553.300/CountyClock::HourSeconds},
		{TEXT("BN300"),TEXT("BN"),300.15,0,false,false,18.+163.450/CountyClock::HourSeconds},
		{TEXT("BN600"),TEXT("BN"),600.03,0,false,false,18.+187.100/CountyClock::HourSeconds},
		{TEXT("BN900"),TEXT("BN"),900.04,0,false,false,18.+210.950/CountyClock::HourSeconds},
		{TEXT("BN1200"),TEXT("BN"),1200.10,0,false,false,18.+235.000/CountyClock::HourSeconds},
		{TEXT("BN1500"),TEXT("BN"),1500.09,0,false,false,18.+259.150/CountyClock::HourSeconds},
		{TEXT("BN1800"),TEXT("BN"),1800.01,0,false,false,18.+282.883/CountyClock::HourSeconds},
		{TEXT("BN2100"),TEXT("BN"),2100.02,0,false,false,18.+306.617/CountyClock::HourSeconds},
		{TEXT("BN2400"),TEXT("BN"),2400.01,0,false,false,18.+330.467/CountyClock::HourSeconds},
		{TEXT("BN2700"),TEXT("BN"),2700.04,0,false,false,18.+354.317/CountyClock::HourSeconds},
		{TEXT("BN3000"),TEXT("BN"),3000.09,0,false,false,18.+381.600/CountyClock::HourSeconds},
		{TEXT("NJ300"),TEXT("NJ"),300.20,0,false,false,18.+412.350/CountyClock::HourSeconds},
		{TEXT("ABNJD"),TEXT("JD"),73.59,0,false,false,18.+813.333/CountyClock::HourSeconds},
		{TEXT("Overlook"),TEXT("JD"),73.,0,false,false,19.45}
	};

	static bool CheckClock()
	{
		CountyClock::FPhase Phase;
		Phase.Start(1);
		// Independent wall-time contract, 216,000 advances at 60 Hz.
		if (CountyClock::DaySeconds!=3600. || CountyClock::MinuteSeconds!=2.5) return false;
		for (int32 Hour=1;Hour<=24;++Hour)
		{
			for (int32 Step=0;Step<9000;++Step) Phase.Advance(1./60.);
			double Error=FMath::Abs(Phase.Hour()-double((18+Hour)%24));
			if (FMath::Min(Error,24.-Error)>1.e-7) return false;
		}
		return CountyClock::Display(0.)==1200 && CountyClock::Display(12.)==1200 &&
			CountyClock::Display(23.99)==1159 && CountyClock::Display(13.5)==130;
	}

	struct FRun
	{
		bool bRoute=FParse::Param(FCommandLine::Get(),TEXT("EveningBeams"));
		bool bCycle=bRoute || FParse::Param(FCommandLine::Get(),TEXT("AfterDarkBeams"));
		bool bFinish=FParse::Param(FCommandLine::Get(),TEXT("NightBike"));
		TWeakObjectPtr<ACameraActor> Inspection;
		bool bSoak=FParse::Param(FCommandLine::Get(),TEXT("AfterDarkSoak"));
		bool bSmoke=FParse::Param(FCommandLine::Get(),TEXT("ClockSmoke"));
		bool bCapturePending=false;
		double SoakStart=0.,Elapsed=0.;
		TArray<double> Times;
		double Last=0.;
		double Bend=0.;
		int32 Index=0, Stage=0, Frames=0;
		double Age=0.;
		FTransform Eye, Body, PoseForCapture;
		float Bias=0.f;
		bool bDone=false;
		double PeakLean=0., PeakPitch=0., PeakBar=0., PeakBrake=0.;
		void Finish(const TCHAR* Failure=nullptr)
		{
			bDone=true;
			if (Failure) { UE_LOG(LogTemp,Error,TEXT("BeamTest FAILED site=%d stage=%d %s"),Index,Stage,Failure); }
			else { UE_LOG(LogTemp,Display,TEXT("BeamTest PASSED")); }
			FPlatformMisc::RequestExitWithStatus(false,Failure ? 1 : 0);
		}

		void Tick(UWorld& World,float Dt)
		{
			if (bDone) return;
			auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (!Bike || !PC->PlayerCameraManager) return;
			auto* Art=Bike->FindComponentByClass<UBikeVisuals>();
			auto& Ride=Bike->TestRide();
			auto& Camera=*PC->PlayerCameraManager;
			if (!Art || !Ride.UsesCoupled()) return Finish(TEXT("expected manual county bike"));
			auto Key=[&](FKey K,bool Down)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
			};
			auto Tap=[&](FKey K){ Key(K,true); Key(K,false); };
			Age+=FMath::Min(.05f,Dt);
			++Frames;
			auto Next=[&](){ ++Stage; Frames=0; Age=0.; };
			const auto& Map=FCounty::Get();
			if (bFinish)
			{
				// Static presentation rig only. The motorcycle simulation never
				// receives a crash or steering command from this comparison.
				if (FScreenshotRequest::IsScreenshotRequested()) return;
				constexpr const TCHAR* Titles[]={TEXT("Wood"),TEXT("Down"),TEXT("Lamp"),TEXT("Noon"),TEXT("Evening")};
				if (Index>=UE_ARRAY_COUNT(Titles)) return Finish();
				if (!Stage)
				{
					if (!Index && Age<4.) return;
					if (!PC->HidePanels()) Tap(EKeys::H);
					CountyGraphics::PreviewLight(Index==3 ? 0 : Index==4 ? 1 : 3);
					Bike->SetActorTickEnabled(true);
					auto Pose=Map.Spawn(Map.FindEdge(TEXT("CJ")),556.);
					if (Index==2) Pose=FTransform(FRotator(0,90,0),Works::P(230.,620.,.96)*100.);
					Ride.Park(Pose);
					Next();
					return;
				}
				if (Stage==1)
				{
					if (Frames<12) return;
					Bike->SetActorTickEnabled(false);
					if (!Inspection.IsValid())
					{
						Inspection=World.SpawnActor<ACameraActor>();
						Inspection->GetCameraComponent()->SetFieldOfView(55.f);
						Inspection->GetCameraComponent()->bConstrainAspectRatio=false;
						PC->SetViewTarget(Inspection.Get());
					}
					Body=Art->GetComponentTransform();
					const auto Look=Body.TransformPosition(FVector(0,0,55));
					const auto From=Body.TransformPosition(FVector(170,-246,128));
					Inspection->SetActorLocationAndRotation(From,(Look-From).Rotation());
					if (Index==1)
						Art->SetWorldLocationAndRotation(Body.TransformPosition(FVector(0,-47,24)),
							Body.GetRotation()*FRotator(0,0,78).Quaternion());
					Art->SetLighting(false,0,false,0.f);
					if (FParse::Param(FCommandLine::Get(),TEXT("OriginalFinish"))) Art->TestOriginalFinish();
					Next();
					return;
				}
				if (Frames<44) return;
				const FString File=FString(TEXT("Finish"))+Titles[Index];
				FScreenshotRequest::RequestScreenshot(File,false,true);
				UE_LOG(LogTemp,Display,TEXT("BeamTest %s eye=%s hour=%.4f"),*File,*Camera.GetCameraLocation().ToString(),CountyClock::Hour(&World));
				Stage=0;
				++Index;
				return;
			}
			if (bSoak || bSmoke)
			{
				if (!SoakStart)
				{
					if (Age<4.) return;
					if (!CountyGraphics::Current().Cycle) return Finish(TEXT("expected live cycle"));
					if (!PC->HidePanels()) Tap(EKeys::H);
					Ride.Park(FTransform(FRotator(0.,-75.,0.),FVector(200.,144670.,96.)));
					if (!CheckClock()) return Finish(TEXT("synthetic clock"));
					UE_LOG(LogTemp,Display,TEXT("BeamTest synthetic steps=216000 passed"));
					CountyClock::Seek(&World,bSmoke ? 23.99 : 18.);
					SoakStart=FPlatformTime::Seconds();
					return;
				}
				Elapsed+=Dt;
				const double Live=CountyClock::Hour(&World);
				const double Error=FMath::Abs(Live-FMath::Fmod((bSmoke ? 23.99 : 18.)+Elapsed/150.,24.));
				if (FMath::Min(Error,24.-Error)>.00001 || Ride.Shaft().bRunning || Ride.GetSpeedKmh()>.01)
					return Finish(TEXT("parked time drift"));
				if (Art->TestClock()!=CountyClock::Display(Live)) return Finish(TEXT("live dash minute differs"));
				if (bSmoke)
				{
					if (Elapsed>12.) Finish();
					return;
				}
				if (!bCapturePending && Index<25 && Elapsed>=150.*Index)
				{
					UE_LOG(LogTemp,Display,TEXT("BeamTest parked %d game=%.3fs wall=%.3fs hour=%.5f"),
						Index,Elapsed,FPlatformTime::Seconds()-SoakStart,Live);
					bCapturePending=true;
				}
				// Check the actual display every frame above, capture after TAA settles.
				if (bCapturePending && Elapsed>=150.*Index+.35)
				{
					bCapturePending=false;
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("AfterDark%02d-"),Index),false,true);
					++Index;
				}
				if (Index==25 && !FScreenshotRequest::IsScreenshotRequested()) Finish();
				return;
			}
			const int32 Count=bRoute ? UE_ARRAY_COUNT(RouteSites) : bCycle ? UE_ARRAY_COUNT(CycleSites) : UE_ARRAY_COUNT(Sites);
			if (Index<Count)
			{
				const auto& Site=bRoute ? RouteSites[Index] : bCycle ? CycleSites[Index] : Sites[Index];
				if (!Stage)
				{
					// Allow the asynchronous sky capture and initial shader setup to settle.
					if (!Index && Age<5.) return;
					if (!PC->HidePanels()) Tap(EKeys::H);
					if (!bCycle) CountyGraphics::PreviewLight(Site.Golden ? 1 : 0);
					Bike->SetActorTickEnabled(true);
					const int32 Edge=Map.FindEdge(Site.Edge);
					if (Edge==INDEX_NONE) return Finish(TEXT("missing road"));
					if (bCycle)
					{
						if (!CountyGraphics::Current().Cycle || !CheckClock()) return Finish(TEXT("clock"));
						CountyClock::Seek(&World,Site.Hour);
						if (!Index && !bRoute)
						{
							const auto& E=Map.Edges[Edge];
							// Match the chevron placement rule in CountyRoads, on a rising wooded road.
							double Previous=-80.;
							for (double D=60.;D<E.Length-60.;D+=4.)
							{
								const auto P=E.At(D);
								double Curve=FMath::Abs(E.At(D-27.).R.Dot(E.At(D+27.).T));
								if (Curve<=.289 || (P.P.Z<=15. && Curve<=.335) || D-Previous<24.) continue;
								if (!Bend && D>160.) Bend=D-44.;
								if (Bend && D<Bend+130.)
									UE_LOG(LogTemp,Display,TEXT("BeamTest chevron station=%.1f ahead=%.1f"),D,D-Bend);
								Previous=D;
							}
							if (!Bend) return Finish(TEXT("no chevrons"));
						}
					}
					auto Pose=Map.Spawn(Edge,Site.Metres ? Site.Metres : Bend);
					if (bCycle && (FCString::Strcmp(Site.Label,TEXT("Milltown"))==0 || FCString::Strcmp(Site.Label,TEXT("Store"))==0))
					{
						const auto Spot=Map.Edges[Edge].At(64.);
						Pose=FTransform(Spot.R.Rotation(),(Spot.P+Spot.R*6.)*100.+FVector(0,0,96));
					}
					if (Site.X) Pose=FTransform(FRotator(0.,Site.Yaw,0.),FVector(100.*Site.X,100.*Site.Y,96.));
					if (bRoute && FCString::Strcmp(Site.Edge,TEXT("JD"))==0)
						Pose.SetRotation(FRotator(0.,1.3,0.).Quaternion());
					PoseForCapture=Pose;
					Ride.Reset(Pose);
					Times.Reset();
					Last=FPlatformTime::Seconds();
					Next();
					return;
				}
				TActorIterator<APracticeLot> It(&World);
				if (!It) return Finish(TEXT("missing environment"));
				auto* Sun=It->FindComponentByClass<UDirectionalLightComponent>();
				auto* Sky=It->FindComponentByClass<USkyLightComponent>();
				auto* Post=It->FindComponentByClass<UPostProcessComponent>();
				if (!Sun || !Sky || !Post) return Finish(TEXT("missing lighting"));
				if (Stage==1)
				{
					if (bCycle)
					{
						const double Now=FPlatformTime::Seconds();
						// Hold this diagnostic mount on grades after the view settles.
						// Paired images must use the same station, even with gravity.
						if (bRoute && Bike->IsActorTickEnabled() && Age>.4)
						{
							Bike->SetActorTickEnabled(false);
							Ride.Park(PoseForCapture);
						}
						if (Age>.75) Times.Add(1000.*(Now-Last));
						Last=Now;
						if (Age<(bRoute ? 1.25 : 3.75)) return;
						Times.Sort();
						double Total=0.;
						for (double T : Times) Total+=T;
						UE_LOG(LogTemp,Display,TEXT("BeamTest profile %s n=%d mean=%.3f p95=%.3f max=%.3f"),
							Site.Label,Times.Num(),Total/Times.Num(),Times[FMath::FloorToInt(.95*Times.Num())],Times.Last());
						CountyClock::Seek(&World,Site.Hour);
					}
					else if (Age<1.25) return;
					if (Ride.GetSpeedKmh()>.01) return Finish(TEXT("bike moved"));
					if (Site.Dark) { Sun->SetIntensity(.20f); Sky->SetIntensity(.025f); }
					Bike->SetActorTickEnabled(false);
					if (bCycle && !bRoute && Index!=1) ++Stage; // low only except for the matched midnight triplet
					// Exercise the physical steering limits on the displayed assembly only.
					Art->UpdatePose(0.f,Site.Lock,0.f,0,0,0,&Ride.Wheels());
					// Hold sun pattern, breeze and the settled bike across this triplet.
					World.GetWorldSettings()->SetTimeDilation(.0001f);
					Body=Bike->GetActorTransform();
					Eye=FTransform(Camera.GetCameraRotation(),Camera.GetCameraLocation());
					Bias=Post->Settings.AutoExposureBias;
					Next();
				}
				const int32 Mode=Stage-2;
				if (Frames==1)
				{
					Art->SetLighting(Mode==2,0,false,0.f,Mode!=0);
					return;
				}
				if (Frames<26 || FScreenshotRequest::IsScreenshotRequested()) return;
				if (!Body.Equals(Bike->GetActorTransform()) || !Eye.Equals(FTransform(Camera.GetCameraRotation(),Camera.GetCameraLocation())) ||
					Bias!=Post->Settings.AutoExposureBias || (Mode && !Art->CheckLighting(Mode==2,0,false))) return Finish(TEXT("capture mismatch"));
				static const TCHAR* Labels[]={TEXT("Off"),TEXT("Low"),TEXT("High")};
				const FString Name=FString(TEXT("Beam"))+Site.Label+Labels[Mode];
				UE_LOG(LogTemp,Display,TEXT("BeamTest %s at %s %.1f lock=%.1f eye=%s bias=%.2f sun=%.3f sky=%.3f"),
					*Name,Site.Edge,Site.Metres ? Site.Metres : Bend,Site.Lock,*Eye.GetLocation().ToString(),Bias,Sun->Intensity,Sky->Intensity);
				FScreenshotRequest::RequestScreenshot(Name,false,true);
				Next();
				if (Mode==2 || (bRoute ? Mode==1 : (bCycle && Index!=1)))
				{
					World.GetWorldSettings()->SetTimeDilation(1.f);
					++Index;
					Stage=0;
				}
				return;
			}

			if (bRoute) return Finish();
			// Live keyboard ride in the reduced light. Inspect movement using actual
			// displayed fork and lamp frames, including pitch under throttle and braking.
			const auto& Cmd=Ride.GetCommands();
			const double Bar=FMath::RadiansToDegrees(Ride.Balance().BarRad);
			const double Pitch=FMath::RadiansToDegrees(Ride.Wheels().PitchRad);
			const double Lean=Ride.GetLeanDegrees();
			if (Stage>=3)
			{
				if (!Art->CheckLighting(PC->bHighBeam,0,Cmd.FrontBrake>.001f || Cmd.RearBrake>.001f)) return Finish(TEXT("moving mount"));
				PeakPitch=FMath::Max(PeakPitch,FMath::Abs(Pitch));
				PeakLean=FMath::Max(PeakLean,FMath::Abs(Lean));
				PeakBar=FMath::Max(PeakBar,FMath::Abs(Bar));
				PeakBrake=FMath::Max(PeakBrake,double(Cmd.FrontBrake));
			}
			switch (Stage)
			{
			case 0:
				Bike->SetActorTickEnabled(true);
				if (bCycle) CountyClock::Seek(&World,20.94);
				Ride.Reset(Map.Spawn(0,94.));
				Tap(EKeys::I); Key(EKeys::C,true); Next(); break;
			case 1:
				if (Age>.85) { Tap(EKeys::Q); Next(); }
				break;
			case 2:
				if (Age>.25) { Key(EKeys::C,false); Key(EKeys::T,true); Next(); }
				break;
			case 3:
				if (Age>1.6) { Key(EKeys::T,false); Key(EKeys::W,true); Next(); }
				break;
			case 4:
				if (Age>4.) return Finish(TEXT("launch"));
				if (Ride.GetSpeedKmh()>41.)
				{
					FScreenshotRequest::RequestScreenshot(TEXT("BeamDrive"),false,true);
					Key(EKeys::W,false); Key(EKeys::D,true); Tap(EKeys::L); Next();
				}
				break;
			case 5:
				if (Age>.32) { Key(EKeys::D,false); Key(EKeys::SpaceBar,true); Next(); }
				break;
			case 6:
				if (Age>.23)
				{
					UE_LOG(LogTemp,Display,TEXT("BeamTest braking speedKmh=%.2f lean=%.2f pitch=%.2f bar=%.2f brake=%.2f"),Ride.GetSpeedKmh(),Lean,Pitch,Bar,Cmd.FrontBrake);
					FScreenshotRequest::RequestScreenshot(TEXT("BeamBrake"),false,true);
					Next();
				}
				break;
			case 7:
				if (Age<.2) return;
				UE_LOG(LogTemp,Display,TEXT("BeamTest peaks lean=%.2f pitch=%.2f bar=%.2f brake=%.2f"),PeakLean,PeakPitch,PeakBar,PeakBrake);
				Finish(PeakLean>2 && PeakPitch>.3 && PeakBar>.1 && PeakBrake>.3 && PC->bHighBeam &&
					!Ride.IsFallen() ? nullptr : TEXT("motion coverage"));
				break;
			}
		}
	};
}

void StartBeamVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<BeamVerification::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif

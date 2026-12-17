#include "PracticeGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Engine/World.h"
#include "FlintScene.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "UnrealClient.h"

namespace FlintTest
{
	struct FTest
	{
		enum class EPhase { Start, Launch, Brake, Station, Home, Rail, Recover, Field, Return, Lap, Views, Done };
		EPhase Phase=EPhase::Start;
		double Time=0., StartBrake=0., MaxError=0., PeakSpeed=0.;
		int32 Station=0, Frames=0;
		bool bViews=FParse::Param(FCommandLine::Get(),TEXT("FlintViews"));

		void Next(EPhase P) { Phase=P; Time=0.; Frames=0; }
		void Finish(const TCHAR* Problem=nullptr)
		{
			if (Problem)
			{
				UE_LOG(LogTemp,Error,TEXT("FlintTest FAILED phase=%d t=%.2f %s"),int32(Phase),Time,Problem);
			}
			else
			{
				UE_LOG(LogTemp,Display,TEXT("FlintTest PASSED failures=0"));
			}
			Phase=EPhase::Done;
			FPlatformMisc::RequestExitWithStatus(false,Problem ? 1 : 0);
		}

		void Tick(UWorld* World,float Dt)
		{
			Time+=Dt;
			++Frames;
			if (Phase==EPhase::Done || (Phase==EPhase::Start && Time<2.)) return;
			auto* PC=Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (!Bike || !Bike->IsFlint()) return Finish(TEXT("Flint Bend map or possessed pawn missing"));
			const auto& Ride=Bike->GetRide();
			const auto& Route=FFlintRoute::Get();
			const double D=Bike->RouteMetres();
			const double V=Ride.GetSpeedKmh()/3.6;
			const FVector P=Bike->GetActorLocation()*.01;
			auto Key=[&](FKey K,bool Press)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Press ? IE_Pressed : IE_Released,Press ? 1.f:0.f));
			};
			auto Tap=[&](FKey K){Key(K,true);Key(K,false);};
			auto Place=[&](double Dist,double Yaw=0.)
			{
				FTransform Pose=Route.Spawn(Dist);
				Pose.SetRotation((Pose.Rotator()+FRotator(0,Yaw,0)).Quaternion());
				Bike->SetActorTransform(Pose,false,nullptr,ETeleportType::TeleportPhysics);
			};
			switch (Phase)
			{
			case EPhase::Start:
				UE_LOG(LogTemp,Display,TEXT("FlintTest map=%s length=%.2f stations=%d spawn=%s dt=%.5f"),
					*World->GetMapName(),Route.Length,Route.Stations.Num(),*P.ToString(),Dt);
				if (FVector::Dist2D(P,FVector(-260,1.95,0))>.01 || V>0 || Ride.IsBlocked() || !Ride.IsMT07() ||
					PC->IsAwaitingNeutral() || Route.Stations.Num()!=8 || Route.Length<4000.) return Finish(TEXT("start"));
				if (bViews) { Next(EPhase::Views); break; }
				Key(EKeys::W,true);
				Next(EPhase::Launch);
				break;
			case EPhase::Launch:
				if (Time>9. || Ride.IsBlocked()) return Finish(TEXT("acceleration"));
				if (V>=26.8224)
				{
					UE_LOG(LogTemp,Display,TEXT("FlintTest 60mph=%.3fs distance=%.3fm gear=%d"),Time,D,Ride.GetGear());
					StartBrake=D;
					Key(EKeys::W,false); Key(EKeys::S,true); Key(EKeys::SpaceBar,true);
					Next(EPhase::Brake);
				}
				break;
			case EPhase::Brake:
				if (Time>6. || Ride.IsBlocked()) return Finish(TEXT("stop"));
				if (V==0.)
				{
					UE_LOG(LogTemp,Display,TEXT("FlintTest stopFrom60=%.3fm elapsed=%.3fs"),D-StartBrake,Time);
					if (D-StartBrake<10 || D-StartBrake>80) return Finish(TEXT("stop distance"));
					Key(EKeys::S,false); Key(EKeys::SpaceBar,false);
					Tap(EKeys::N); Station=1; Next(EPhase::Station);
				}
				break;
			case EPhase::Station:
				if (Frames>=5)
				{
					if (FMath::Abs(Route.Stations[Station]-D)>.1 || Route.Sector(D)!=Station || Ride.IsBlocked() || V!=0. || Bike->Laps()!=0)
					{
						UE_LOG(LogTemp,Display,TEXT("FlintTest expected=%d D=%.6f got=%d D=%.6f"),Station,Route.Stations[Station],Route.Sector(D),D);
						return Finish(TEXT("station skip or false lap"));
					}
					if (++Station<Route.Stations.Num()) { Tap(EKeys::N); Frames=0; }
					else { Tap(EKeys::Home); Next(EPhase::Home); }
				}
				break;
			case EPhase::Home:
				if (Frames>=5)
				{
					if (D>.1 || Bike->Laps()) return Finish(TEXT("Home key"));
					Place(575,22.);
					Key(EKeys::W,true);
					Next(EPhase::Rail);
				}
				break;
			case EPhase::Rail:
				if (Time>4. || Bike->OffRoute()) return Finish(TEXT("missed rail collision"));
				if (Ride.IsBlocked())
				{
					UE_LOG(LogTemp,Display,TEXT("FlintTest bridge impact=%s speed=%.3f"),*P.ToString(),V);
					if (V!=0. || P.Y<3. || P.Y>4.65) return Finish(TEXT("rail position"));
					Key(EKeys::W,false); Key(EKeys::R,true); Next(EPhase::Recover);
				}
				break;
			case EPhase::Recover:
				if (Frames==1) Key(EKeys::R,false);
				if (Frames>=6)
				{
					if (Ride.IsBlocked() || FMath::Abs(P.Y-1.95)>.01 || FMath::Abs(D-580)>15.) return Finish(TEXT("local R recovery"));
					Bike->SetActorLocation(FVector(-12000,1350,96),false,nullptr,ETeleportType::TeleportPhysics);
					Next(EPhase::Field);
				}
				break;
			case EPhase::Field:
				if (!Bike->OffRoute() || !Ride.IsBlocked()) return Finish(TEXT("off-route inhibit"));
				Tap(EKeys::Home); Next(EPhase::Return);
				break;
			case EPhase::Return:
				if (Frames>=6)
				{
					if (D>.1 || Bike->OffRoute() || Ride.IsBlocked()) return Finish(TEXT("home from field"));
					Next(EPhase::Lap);
				}
				break;
			case EPhase::Lap:
			{
				// Automated pursuit supplies continuous intent only. All movement uses the real assisted sweep.
				const auto Here=Route.At(D);
				const auto Target=Route.At(D+11.);
				const FVector Aim=Target.P+1.95*Target.R-P;
				const double Heading=FMath::FindDeltaAngleDegrees(Bike->GetActorRotation().Yaw,Aim.Rotation().Yaw);
				Bike->RoadTestInput=FVector2D(FMath::Clamp(.13+(14.-V)*.25,0.,.72),FMath::Clamp(Heading*.105,-1.,1.));
				MaxError=FMath::Max(MaxError,FMath::Abs((P-Here.P).Dot(Here.R)-1.95));
				PeakSpeed=FMath::Max(PeakSpeed,V);
				if (Ride.IsBlocked() || Bike->OffRoute() || Time>480. || MaxError>1.75)
				{
					UE_LOG(LogTemp,Display,TEXT("FlintTest D=%.2f error=%.3f V=%.2f blocked=%d"),D,MaxError,V,Ride.IsBlocked());
					return Finish(TEXT("lap continuity"));
				}
				if (Bike->Laps()==1)
				{
					UE_LOG(LogTemp,Display,TEXT("FlintTest lap=%.2fs peakMps=%.3f maxLaneError=%.3fm dropped=%d"),
						Time,PeakSpeed,MaxError,Ride.GetDroppedFrames());
					Finish(Ride.GetDroppedFrames() ? TEXT("steps dropped") : nullptr);
				}
				break;
			}
			case EPhase::Views:
			{
				const double Scenes[]={0.,502.,575.,790.,Route.Stations[5]+24.,Route.Stations[6]+60.,Route.Stations[7]};
				const TCHAR* Names[]={TEXT("FlintFarm"),TEXT("FlintBridge"),TEXT("FlintLanding"),TEXT("FlintHomes"),
					TEXT("FlintTruss"),TEXT("FlintWoods"),TEXT("FlintWest")};
				if (Frames==1) Place(Scenes[Station],Station==2 ? 58. : 0.);
				if (Frames==30) FScreenshotRequest::RequestScreenshot(Names[Station],false,true);
				if (Frames>35)
				{
					if (++Station>=UE_ARRAY_COUNT(Scenes)) return Finish();
					Frames=0;
				}
				break;
			}
			default: break;
			}
		}
	};
}

void StartFlintVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<FlintTest::FTest>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(World,Dt);
	});
}
#endif

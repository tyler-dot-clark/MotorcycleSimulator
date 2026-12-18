#include "County.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyMap.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PracticeGameMode.h"
#include "RiderController.h"
#include "UnrealClient.h"

bool VerifyCountyGeometry(UWorld& World);

namespace CountyTest
{
	struct FRun
	{
		bool bViews=FParse::Param(FCommandLine::Get(),TEXT("CountyViews"));
		int32 Phase=0;
		double Time=0.;
		bool bDone=false;

		void Finish(const TCHAR* Error=nullptr)
		{
			bDone=true;
			if (Error)
			{
				UE_LOG(LogTemp,Error,TEXT("CountyTest FAILED phase=%d %s"),Phase,Error);
			}
			else
			{
				UE_LOG(LogTemp,Display,TEXT("CountyTest PASSED"));
			}
			FPlatformMisc::RequestExitWithStatus(false,Error ? 1 : 0);
		}

		void Tick(UWorld* World,float Dt)
		{
			if (bDone) return;
			Time+=Dt;
			auto* PC=Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (Time<(Phase==0 ? 2. : bViews ? 1.25 : .33)) return;
			if (!Bike || !Bike->IsCounty() || !Bike->GetRide().UsesBalance() || !PC->GetCountyMap())
				return Finish(TEXT("map or possession"));
			auto Key=[&](FKey K,bool bDown)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f));
			};
			auto Tap=[&](FKey K){Key(K,true); Key(K,false);};
			auto& Ride=Bike->TestRide();
			const auto& Map=FCounty::Get();
			const auto Pos=Bike->CountyPosition();
			if (Ride.IsBlocked() || Ride.IsFallen() || !Pos.bValid || !Ride.Wheels().Front.bContact ||
				!Ride.Wheels().Rear.bContact) return Finish(TEXT("spawn clearance or support"));
			if (bViews)
			{
				const TCHAR* Shots[]={TEXT("AB"),TEXT("BN"),TEXT("NC"),TEXT("NJ"),TEXT("CJ"),TEXT("JD"),
					TEXT("BK"),TEXT("KL"),TEXT("LA"),TEXT("WH"),TEXT("SJ"),TEXT("SF"),TEXT("CD"),TEXT("BC"),TEXT("ES")};
				if (!Phase) { Tap(EKeys::M); Tap(EKeys::G); }
				else if (Phase==1)
				{
					if (!PC->IsMapOpen() || !PC->GetCountyMap()->bHome) return Finish(TEXT("open map"));
					FScreenshotRequest::RequestScreenshot(TEXT("CountyAtlas"),false,true);
				}
				else if (Phase==2) { Tap(EKeys::M); Tap(EKeys::H); }
				else
				{
					const int32 Index=(Phase-3)/2;
					if (Index>=int32(UE_ARRAY_COUNT(Shots))) return Finish();
					const int32 Id=Map.FindEdge(Shots[Index]);
					const auto& Road=Map.Edges[Id];
					if (Phase%2)
					{
						double D=Road.bLot ? 25. : .45*Road.Length;
						if (Road.Id==TEXT("SF")) D=885.;
						if (Road.Id==TEXT("BC")) D=Road.Length-82.;
						if (Road.Id==TEXT("CD")) D=930.;
						Ride.Reset(Map.Spawn(Id,D));
					}
					else
					{
						const FString Name=TEXT("CountyRoad")+Road.Id;
						FScreenshotRequest::RequestScreenshot(Name,false,true);
						UE_LOG(LogTemp,Display,TEXT("CountyTest capture %s Z=%.2f"),*Name,Pos.Z);
					}
				}
			}
			else if (Phase==0)
			{
				if (Pos.Edge!=0 || Ride.Shaft().bRunning || !VerifyCountyGeometry(*World)) return Finish(TEXT("graph"));
				Tap(EKeys::M); Tap(EKeys::G);
			}
			else if (Phase==1)
			{
				if (!PC->IsMapOpen() || !PC->GetCountyMap()->bHome) return Finish(TEXT("map toggle"));
				Tap(EKeys::N); Tap(EKeys::I);
				Tap(EKeys::M);
			}
			else if (Phase<=25)
			{
				const int32 Id=Phase-2;
				if (PC->IsMapOpen() || Pos.Edge!=Id || Ride.GetSpeedKmh() || Ride.Shaft().bRunning ||
					PC->GetCountyMap()->Count()!=0) return Finish(TEXT("map pause or station"));
				Tap(Id==23 ? EKeys::Home : EKeys::N);
			}
			else if (Phase==26)
			{
				if (Pos.Edge!=0) return Finish(TEXT("home"));
				Ride.Reset(Map.Spawn(Map.FindEdge(TEXT("BN")),670.,-1));
			}
			else if (Phase==27) Tap(EKeys::R);
			else
			{
				if (Pos.Direction!=-1 || Pos.Edge!=Map.FindEdge(TEXT("BN")) || FMath::Abs(Pos.D-670.)>.1 ||
					Pos.Offset>0.) return Finish(TEXT("reverse grade reset"));
				UE_LOG(LogTemp,Display,TEXT("CountyTest 24 stops, atlas, Home, reverse R passed"));
				return Finish();
			}
			Time=0.; ++Phase;
		}
	};
}

void StartCountyVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<CountyTest::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(World,Dt);
	});
}
#endif

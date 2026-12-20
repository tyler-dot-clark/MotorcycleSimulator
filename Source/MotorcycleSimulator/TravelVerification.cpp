#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyDestinations.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"

namespace TravelVerification
{
	// First lap exits every lot under power. Second lap approaches each from
	// a different origin. Finish with a stall and an immediate same-lot trip.
	constexpr int32 Visits[]={1,2,0,3,4,5,6, 0,5,2,6,4,1,3, 3};
	enum class EStage : uint8 { Begin, Arrived, Held, Arm, Ready, Recover, Start, Clutch, Shift,
		Roll, Exit, Lane, LaneRun, Stall };

	struct FRun
	{
		int32 Visit=0, ExpectedResets=0, Exits=0, Arrivals=0;
		EStage Stage=EStage::Begin;
		double Time=0., EntryD=0.;
		bool bDone=false, bLane=false;

		void Finish(const TCHAR* Error=nullptr)
		{
			bDone=true;
			if (Error)
			{
				UE_LOG(LogTemp,Error,TEXT("TravelTest FAILED visit=%d stage=%d elapsed=%.3f %s"),Visit,int32(Stage),Time,Error);
			}
			else
			{
				UE_LOG(LogTemp,Display,TEXT("TravelTest PASSED visits=%d exits=%d resets=%d"),
					Arrivals,Exits,ExpectedResets);
			}
			FPlatformMisc::RequestExitWithStatus(false,Error ? 1 : 0);
		}

		void Tick(UWorld& World,float Dt)
		{
			if (bDone) return;
			Time+=Dt;
			if (Time>10.) return Finish(TEXT("timed out"));
			if (Stage==EStage::Begin && Time<1.5) return;
			auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			const auto& Sites=CountyDestinations();
			if (!Bike || !Bike->IsCounty() || !Bike->GetRide().UsesCoupled() || !PC->GetCountyMap() || Sites.Num()!=7)
				return Finish(TEXT("expected coupled County ride and seven destinations"));
			const auto& Ride=Bike->GetRide();
			const auto& Engine=Ride.Shaft();
			const auto& Pos=Bike->CountyPosition();
			const auto& Site=Sites[Visits[Visit]];
			if (Bike->OffRoute() || Ride.IsBlocked() || Ride.IsFallen()) return Finish(TEXT("invalid riding state"));
			auto Key=[&](FKey K,bool Down)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
			};
			auto Tap=[&](FKey K){ Key(K,true); Key(K,false); };
			auto Next=[&](EStage Step){ Stage=Step; Time=0.; };
			auto Queue=[&](int32 Index)
			{
				const auto Old=Bike->GetActorTransform();
				const int32 Before=Bike->GetResetCount();
				const FString& Id=Sites[Visits[Index]].Id;
				if (Bike->RequestTravel(TEXT("unregistered")) || Bike->HasPendingTravel() ||
					!Bike->RequestTravel(Id) || !Bike->HasPendingTravel() || Bike->RequestTravel(Sites[0].Id) ||
					!Bike->GetActorTransform().Equals(Old) || Bike->GetResetCount()!=Before)
					return Finish(TEXT("travel must validate once and defer motion"));
				Visit=Index;
				++ExpectedResets;
				Next(EStage::Arrived);
			};
			auto InBay=[&]()
			{
				return Pos.bValid && Pos.bLot && Pos.bWorks==Site.bWorkshop && Pos.Edge==Site.Edge && Pos.Node==INDEX_NONE &&
					Bike->GetActorLocation().Equals(Site.Point*100.+FVector(0,0,96),.1) &&
					Bike->GetActorForwardVector().Dot(Site.Forward)>.9999 &&
					!Ride.GetGear() && Ride.GetSpeedKmh()<.001 && !Bike->IsInspecting() &&
					Bike->GetResetCount()==ExpectedResets;
			};
			const bool bLast=Visit==UE_ARRAY_COUNT(Visits)-1;
			const bool bStallHere=Visit==UE_ARRAY_COUNT(Visits)-2;
			switch (Stage)
			{
			case EStage::Begin:
				UE_LOG(LogTemp,Display,TEXT("TravelTest profile=%s"),*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
				if (Engine.bRunning || Pos.bLot || PC->IsAwaitingNeutral()) return Finish(TEXT("fresh parked profile"));
				ExpectedResets=Bike->GetResetCount();
				// Supersede a stale debug jump, exit the external camera and
				// keep throttle and brake held across the first reset.
				Tap(EKeys::N); Tap(EKeys::V); Key(EKeys::W,true); Key(EKeys::SpaceBar,true);
				Queue(0);
				break;
			case EStage::Arrived:
				++Arrivals;
				if (!InBay() || Bike->HasPendingTravel() || !PC->IsAwaitingNeutral() ||
					Engine.bRunning!=(Visit>=2 && !bLast) || Engine.bKilled!=(Visit==1) ||
					Engine.CrankSteps || Ride.GetCommands().Throttle || Ride.GetCommands().bValid)
				{
					UE_LOG(LogTemp,Display,TEXT("TravelTest position=%s lot=%d edge=%d resets=%d pending=%d gate=%d rpm=%.1f killed=%d"),
						*Bike->GetActorLocation().ToString(),Pos.bLot,Pos.Edge,Bike->GetResetCount(),Bike->HasPendingTravel(),
						PC->IsAwaitingNeutral(),Engine.Rpm,Engine.bKilled);
					return Finish(TEXT("parked pose, release gate or engine state"));
				}
				UE_LOG(LogTemp,Display,TEXT("TravelTest arrival=%d id=%s running=%d killed=%d resets=%d rootM=%s yaw=%.2f"),
					Visit+1,*Site.Id,Engine.bRunning,Engine.bKilled,ExpectedResets,
					*(Bike->GetActorLocation()*.01).ToString(),Bike->GetActorRotation().Yaw);
				if (bLast)
					return Finish(Exits==Sites.Num() && Arrivals==UE_ARRAY_COUNT(Visits) ? nullptr : TEXT("travel coverage"));
				if (Visit>=Sites.Num() && !bStallHere) return Queue(Visit+1);
				Next(EStage::Held);
				break;
			case EStage::Held:
				if (!InBay()) return Finish(TEXT("parking drift"));
				if (Time<.18) break;
				if (!Visit)
				{
					if (!PC->IsAwaitingNeutral() || Ride.GetCommands().Throttle) return Finish(TEXT("held controls escaped"));
					Key(EKeys::W,false); Key(EKeys::SpaceBar,false);
				}
				if (Visit==1)
				{
					if (!PC->Events.NeedsArm() || Engine.bRunning) return Finish(TEXT("kill lost"));
					Tap(EKeys::I); // arm only
				}
				Next(EStage::Arm);
				break;
			case EStage::Arm:
				if (Time<.13 || PC->IsAwaitingNeutral()) break;
				if (Visit==1 && (Engine.bRunning || Engine.CrankSteps)) return Finish(TEXT("unexpected restart"));
				if (bStallHere) { Next(EStage::Start); break; }
				Key(EKeys::R,true);
				++ExpectedResets;
				Next(EStage::Recover);
				break;
			case EStage::Recover:
				if (Bike->GetResetCount()!=ExpectedResets) break;
				Key(EKeys::R,false);
				if (!InBay()) return Finish(TEXT("R missed the bay"));
				Next(EStage::Ready);
				break;
			case EStage::Ready:
				if (Time<.14 || PC->IsAwaitingNeutral()) break;
				if (!Engine.bRunning) Tap(EKeys::I);
				Next(EStage::Start);
				break;
			case EStage::Start:
				if (Time<.15 || !Engine.bRunning) break;
				Key(EKeys::C,true);
				if (bStallHere) { Key(EKeys::SpaceBar,true); Key(EKeys::S,true); }
				Next(EStage::Clutch);
				break;
			case EStage::Clutch:
				if (Time<.25) break;
				Tap(EKeys::Q);
				Next(EStage::Shift);
				break;
			case EStage::Shift:
				if (Time<.25) break;
				if (Ride.GetGear()!=1) return Finish(TEXT("first gear"));
				Key(EKeys::C,false);
				if (bStallHere) { Next(EStage::Stall); break; }
				Key(EKeys::T,true);
				Next(EStage::Roll);
				break;
			case EStage::Roll:
				if (Time<1.6) break;
				Key(EKeys::T,false); Key(EKeys::W,true);
				Next(bLane ? EStage::LaneRun : EStage::Exit);
				break;
			case EStage::Exit:
				if (Site.bWorkshop)
				{
					// The workshop faces into its own pad, never onto a road.
					const FVector Delta=Bike->GetActorLocation()*.01-Site.Point;
					if (!Pos.bWorks || Pos.Edge!=Site.Edge || FMath::Abs(Delta.X)>.25 || !Engine.bRunning)
						return Finish(TEXT("wrong workshop exit"));
					if (Delta.Dot(Site.Forward)<28.) break;
					if (Ride.GetSpeedKmh()<1.) return Finish(TEXT("workshop drive stopped"));
					++Exits;
					UE_LOG(LogTemp,Display,TEXT("TravelTest exit=%s padM=%.2f speedKmh=%.2f"),
						*Site.Id,Delta.Dot(Site.Forward),Ride.GetSpeedKmh());
					Key(EKeys::W,false);
					return Queue(Visit+1);
				}
				if (Pos.bLot || Pos.Offset>4.) break;
				if (Pos.Edge!=Site.Edge || Pos.Offset<0. || Ride.GetSpeedKmh()<1. || !Engine.bRunning)
					return Finish(TEXT("wrong apron exit"));
				++Exits;
				UE_LOG(LogTemp,Display,TEXT("TravelTest exit=%s road=%s speedKmh=%.2f rightM=%.2f"),*Site.Id,*Site.EdgeId,Ride.GetSpeedKmh(),Pos.Offset);
				Key(EKeys::W,false);
				if (Visit) return Queue(Visit+1);
				Key(EKeys::R,true);
				++ExpectedResets;
				Next(EStage::Lane);
				break;
			case EStage::Lane:
				if (Bike->GetResetCount()!=ExpectedResets) break;
				Key(EKeys::R,false);
				if (Pos.bLot || Pos.Edge!=Site.Edge || FMath::Abs(FMath::Abs(Pos.Offset)-1.95)>.01 || Ride.GetGear())
					return Finish(TEXT("lane recovery"));
				EntryD=Pos.D;
				bLane=true;
				Next(EStage::Ready);
				break;
			case EStage::LaneRun:
				if (!Pos.bValid || Pos.bLot || Pos.Edge!=Site.Edge || !Engine.bRunning)
					return Finish(TEXT("invalid lane after recovery"));
				if (FMath::Abs(Pos.D-EntryD)<28.) break;
				UE_LOG(LogTemp,Display,TEXT("TravelTest lane actualM=%.2f"),FMath::Abs(Pos.D-EntryD));
				Key(EKeys::W,false);
				bLane=false;
				Tap(EKeys::K); // kill queued before the jump, consumed during reset
				Queue(Visit+1);
				break;
			case EStage::Stall:
				if (!Engine.bStalled) break;
				Key(EKeys::SpaceBar,false); Key(EKeys::S,false);
				Queue(Visit+1);
				break;
			}
		}
	};
}

void StartTravelVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<TravelVerification::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif

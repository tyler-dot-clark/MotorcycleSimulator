#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Components/BoxComponent.h"
#include "CountyDestinations.h"
#include "CountyMap.h"
#include "Engine/World.h"
#include "HAL/PlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "UnrealClient.h"

// Exercise the complete input -> confirmation -> physical bay query -> retry path.
struct FAtlasRejectTest
{
	bool bPassed=true;
	int32 Checks=0,Phase=0,Resets=0,Visited=0;
	float Wait=0.f;
	uint64 Steps=0;
	FTransform Pose;
	FManualState Engine;
	TWeakObjectPtr<AActor> Blocker;
	TUniquePtr<FCountyMap> Probe;
	FVector2D Center=FVector2D::ZeroVector;
	double Scale=0.;

	void Check(bool bOK,const TCHAR* What)
	{
		++Checks;
		if (bOK) return;
		bPassed=false;
		UE_LOG(LogTemp,Error,TEXT("AtlasTest rejection phase=%d failed %s"),Phase,What);
	}

	void BlockSave(AMotorcyclePawn& Bike)
	{
		// Disposable path only. Feed synthetic positions to the production
		// discovery tracker without advancing or moving the live motorcycle.
		Probe=MakeUnique<FCountyMap>();
		Probe->File=FPaths::ProjectSavedDir()/TEXT("Automation/County")/FGuid::NewGuid().ToString()/TEXT("Visited-v1.txt");
		auto Earn=[&](const TCHAR* Road)
		{
			FCountyPosition Sample;
			Sample.Edge=FCounty::Get().FindEdge(Road);
			Sample.bValid=true;
			for (int32 I=0;I<=5;++I)
			{
				Sample.D=100.+I*5.;
				TGuardValue<FCountyPosition> Guard(Bike.TestRide().CountyPose,Sample);
				Probe->Track(Bike);
			}
		};
		Earn(TEXT("AB"));
		auto& Files=FPlatformFileManager::Get().GetPlatformFile();
		Check(Probe->Count()==1 && Files.SetReadOnly(*Probe->File,true),TEXT("protect disposable discovery file"));
		Earn(TEXT("JD"));
		Check(Files.SetReadOnly(*Probe->File,false),TEXT("restore writable discovery file"));
		TArray<FString> Lines;
		Check(Probe->Count()==2 && FFileHelper::LoadFileToStringArray(Lines,*Probe->File) &&
			Lines.Num()==1 && Lines.Contains(TEXT("AB")),TEXT("previous credit survives failed save"));
	}

	bool Tick(ARiderController& PC,AMotorcyclePawn& Bike,float Dt)
	{
		if ((Wait-=FMath::Clamp(Dt,0.f,.065f))>0.f || FScreenshotRequest::IsScreenshotRequested()) return false;
		auto& Atlas=*PC.GetCountyMap();
		const auto& Ride=Bike.GetRide();
		const auto& Site=CountyDestinations()[0];
		const FKey A=EKeys::Gamepad_FaceButton_Bottom;
		const FKey Right=EKeys::Gamepad_DPad_Right;
		auto Send=[&](FKey K,EInputEvent Type,float Value){PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,Value));};
		auto Tap=[&](FKey K){Send(K,IE_Pressed,1.f); Send(K,IE_Released,0.f);};
		auto Navigate=[&](bool bDown)
		{
			Send(EKeys::Up,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f);
			Send(EKeys::Equals,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f);
			Send(EKeys::Gamepad_LeftX,IE_Axis,bDown ? .85f : 0.f);
			Send(EKeys::Gamepad_LeftY,IE_Axis,bDown ? .65f : 0.f);
			Send(EKeys::Gamepad_RightTriggerAxis,IE_Axis,bDown ? .85f : 0.f);
			Send(EKeys::Gamepad_LeftTriggerAxis,IE_Axis,bDown ? .35f : 0.f);
		};
		auto Frozen=[&]()
		{
			const auto& State=Ride.Shaft();
			return PC.IsMapOpen() && !Bike.HasPendingTravel() && Bike.GetActorTransform().Equals(Pose,.01) &&
				Ride.Clock.Total.Executed==Steps && Bike.GetResetCount()==Resets && Atlas.Count()==Visited &&
				State.bRunning==Engine.bRunning && State.bKilled==Engine.bKilled && State.bStalled==Engine.bStalled &&
				State.Gear==Engine.Gear && State.Rpm==Engine.Rpm;
		};
		auto Clear=[&]()
		{
			return Atlas.Keys.IsEmpty() && Atlas.Stick.IsZero() && Atlas.Gas==0.f && Atlas.Brake==0.f;
		};
		Wait=.08f;
		switch (Phase)
		{
		case 0:
		{
			// Same physical obstruction as CountyChecks. Only the visible map can request the move.
			auto* Actor=PC.GetWorld()->SpawnActor<AActor>();
			Check(Actor!=nullptr,TEXT("spawn parking obstacle"));
			if (!Actor) return true;
			Blocker=Actor;
			auto* Box=NewObject<UBoxComponent>(Actor);
			Actor->SetRootComponent(Box);
			Box->InitBoxExtent(FVector(35,35,35));
			Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Box->SetCollisionResponseToAllChannels(ECR_Ignore);
			Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
			Box->RegisterComponent();
			Actor->SetActorLocation(Site.Point*100.+FVector(0,0,96));
			Steps=Ride.Clock.Total.Executed;
			Pose=Bike.GetActorTransform();
			Resets=Bike.GetResetCount();
			Visited=Atlas.Count();
			Engine=Ride.Shaft();
			BlockSave(Bike);
			Tap(EKeys::Gamepad_Special_Left);
			Tap(EKeys::Gamepad_RightShoulder);
			Check(Frozen() && Atlas.Selected==0,TEXT("focus occupied lot"));
			Wait=.6f;
			break;
		}
		case 1:
			PC.bReplayPadAxes=true;
			Navigate(true);
			Check(Atlas.Keys.Num()==2 && !Atlas.Stick.IsZero() && Atlas.Gas>Atlas.Brake && Atlas.Brake>0.f,
				TEXT("navigation loaded"));
			Tap(A);
			Check(Atlas.bConfirm && !Atlas.bAccept,TEXT("start on cancel"));
			Tap(Right);
			Tap(A);
			Check(Atlas.bDeparting,TEXT("departure started"));
			Wait=0.f;
			break;
		case 2:
			Check(Atlas.bDeparting && Atlas.Fade>0.f && Frozen(),TEXT("release during fade"));
			Navigate(false);
			PC.bReplayPadAxes=false;
			Wait=.55f;
			break;
		case 3:
			UE_LOG(LogTemp,Display,TEXT("AtlasTest rejected frozen=%d keys=%d stick=%.2f zoom=%.2f/%.2f error=%s"),
				Frozen(),Atlas.Keys.Num(),Atlas.Stick.Size(),Atlas.Gas,Atlas.Brake,*Atlas.Error);
			Check(Frozen() && !Atlas.bDeparting && !Atlas.bConfirm && Atlas.Fade==0.f && !Atlas.Error.IsEmpty(),
				TEXT("rejection preserves ride and gives feedback"));
			Check(Clear(),TEXT("no stuck navigation after rejection"));
			Center=Atlas.View.Center;
			Scale=Atlas.View.Scale;
			FScreenshotRequest::RequestScreenshot(TEXT("Atlas221Rejected"),true,true);
			Wait=.5f;
			break;
		case 4:
			Check(Frozen() && Clear() && Atlas.View.Center.Equals(Center,.1) && FMath::IsNearlyEqual(Atlas.View.Scale,Scale,.001),
				TEXT("no drift after rejection"));
			Check(Blocker.IsValid(),TEXT("obstacle remained during validation"));
			if (Blocker.IsValid()) Blocker->Destroy();
			Tap(EKeys::X);
			Check(Atlas.Selected==INDEX_NONE && Atlas.Error.IsEmpty(),TEXT("map responds after rejection"));
			Tap(EKeys::PageDown);
			Tap(EKeys::Enter);
			Tap(EKeys::Right);
			Tap(EKeys::Enter);
			Check(Atlas.bDeparting,TEXT("retry departure"));
			Wait=1.f;
			break;
		case 5:
		{
			Check(!PC.IsMapOpen() && !Bike.HasPendingTravel() && Bike.GetResetCount()==Resets+1 &&
				Bike.CountyPosition().bLot && Bike.CountyPosition().Edge==Site.Edge && Atlas.Count()==Visited &&
				!Ride.Shaft().bRunning && !Ride.Shaft().Gear && !Ride.GetSpeedKmh(),TEXT("retry reaches cleared lot"));
			Probe->Track(Bike); // Retry while already parked, with no new road.
			TArray<FString> Lines;
			const bool bLoaded=FFileHelper::LoadFileToStringArray(Lines,*Probe->File);
			UE_LOG(LogTemp,Display,TEXT("AtlasTest discovery retry memory=%d disk=%d"),Probe->Count(),Lines.Num());
			Check(bLoaded && Lines.Num()==2 && Lines.Contains(TEXT("AB")) && Lines.Contains(TEXT("JD")),
				TEXT("retry saves both credits without another discovery"));
			UE_LOG(LogTemp,Display,TEXT("AtlasTest retry checks=%d passed=%d"),Checks,bPassed);
			return true;
		}
		}
		++Phase;
		return false;
	}
};
#endif

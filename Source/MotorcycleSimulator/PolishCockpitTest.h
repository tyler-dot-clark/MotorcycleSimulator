#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "County.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "PracticeGameMode.h"
#include "RiderController.h"
#include "UnrealClient.h"

// Rendered QA only. Actual title, ride, camera, roads and input routing.
// Force transient icons at the HUD boundary instead of injecting fake tire
// states into the motorcycle. Run -CountyDaylight for both road exposures.
struct FPolishCockpitTest
{
	using EEvent=WheelIndicators::EEvent;
	bool bPassed=true;
	int32 Phase=0;
	float Wait=0.f;

	void Check(bool bOK,const TCHAR* Name)
	{
		bPassed &= bOK;
		UE_LOG(LogTemp,Display,TEXT("PolishCockpit %s phase=%d pass=%d"),Name,Phase,bOK);
	}

	void CheckIndicators()
	{
		FWheelEnd Sample;
		Sample.bLocked=Sample.bSpinning=true;
		Sample.GapM=.005;
		Check(WheelIndicators::Read(Sample,true)==EEvent::None,TEXT("airborne flags invalid below lift threshold"));
		Sample.GapM=.006;
		Check(WheelIndicators::Read(Sample,true)==EEvent::Lift && WheelIndicators::Read(Sample,false)==EEvent::None,
			TEXT("coupled lift"));
		Sample.bContact=true;
		Check(WheelIndicators::Read(Sample,true)==EEvent::Lock,TEXT("lock precedence"));
		Sample.bLocked=false;
		Check(WheelIndicators::Read(Sample,true)==EEvent::Spin,TEXT("spin with contact"));
		WheelIndicators::FIndicator Cue;
		Check(Cue.Update(EEvent::Spin,1.)==1.f && Cue.Update(EEvent::None,1.19)==1.f &&
			FMath::IsNearlyEqual(Cue.Update(EEvent::None,1.29),.5f,.001f),TEXT("onset hold fade"));
		Check(Cue.Update(EEvent::Lift,1.30)==1.f && Cue.Event==EEvent::Lift &&
			Cue.Update(EEvent::None,1.7)==0.f && Cue.Event==EEvent::None,TEXT("replace and expire"));
	}

	bool Tick(ARiderController& PC,AMotorcyclePawn& Bike,float Dt)
	{
		if (Phase>22) return true;
		if (FScreenshotRequest::IsScreenshotRequested() || (Wait-=FMath::Min(.065f,Dt))>0.f) return false;
		auto* HUD=Cast<APracticeHUD>(PC.GetHUD());
		if (!HUD || !PC.Experience) return false;
		const auto& Player=*PC.Experience;
		const auto Tap=[&](FKey K)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));
		};
		const auto Shot=[&](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Name,true,true); };
		const auto Clear=[&]()
		{
			HUD->TestFront=HUD->TestRear=EEvent::None;
			HUD->FrontIndicator={};
			HUD->RearIndicator={};
		};
		Wait=.08f;
		switch (Phase)
		{
		case 0:
			CheckIndicators();
			Tap(EKeys::Enter);
			Check(Player.IsTitle() && !Player.Ready(),TEXT("loading gate"));
			Shot(TEXT("PolishLoading"));
			Wait=1.2f;
			break;
		case 1:
			Check(Player.IsTitle() && Player.Ready(),TEXT("title ready"));
			Shot(TEXT("PolishTitle"));
			break;
		case 2:
			Tap(EKeys::Gamepad_FaceButton_Bottom);
			Wait=.7f;
			break;
		case 3:
			Check(!Player.IsOpen() && Bike.GetRide().GetGear()==0 && Bike.GetRide().GetRpm()==0.f,
				TEXT("entered ride parked"));
			Shot(TEXT("PolishRide"));
			break;
		case 4:
		case 12:
		{
			Clear();
			const auto& County=FCounty::Get();
			const int32 Road=County.FindEdge(Phase==4 ? TEXT("AB") : TEXT("DE"));
			Check(Road!=INDEX_NONE,TEXT("photo site"));
			if (Road!=INDEX_NONE) Bike.TestRide().Park(County.Spawn(Road,Phase==4 ? 134. : 355.));
			Wait=.8f;
			break;
		}
		case 20:
			Tap(EKeys::F3);
			Check(PC.ShowTelemetry(),TEXT("F3 telemetry"));
			Shot(TEXT("PolishTelemetryPair"));
			break;
		case 21:
			Tap(EKeys::H);
			Check(PC.HidePanels(),TEXT("hide panels"));
			Shot(TEXT("PolishHidden"));
			break;
		case 22:
			Check(HUD->FrontIndicator.Event==EEvent::None && HUD->RearIndicator.Event==EEvent::None,
				TEXT("hidden indicators cleared"));
			Clear();
			if (PC.HidePanels()) Tap(EKeys::H);
			Bike.Park(false);
			break;
		default:
		{
			static constexpr struct { const TCHAR* Name; EEvent Front,Rear; } Samples[]={
				{TEXT("FrontLock"),EEvent::Lock,EEvent::None},
				{TEXT("RearLock"),EEvent::None,EEvent::Lock},
				{TEXT("FrontSpin"),EEvent::Spin,EEvent::None},
				{TEXT("RearSpin"),EEvent::None,EEvent::Spin},
				{TEXT("FrontLift"),EEvent::Lift,EEvent::None},
				{TEXT("RearLift"),EEvent::None,EEvent::Lift},
				{TEXT("Pair"),EEvent::Lift,EEvent::Spin}
			};
			const auto& Sample=Samples[Phase<12 ? Phase-5 : Phase-13];
			Clear();
			HUD->TestFront=Sample.Front;
			HUD->TestRear=Sample.Rear;
			Shot(*FString::Printf(TEXT("Polish%s%s"),Phase<12 ? TEXT("Bright") : TEXT("Shade"),Sample.Name));
			break;
		}
		}
		++Phase;
		return Phase>22;
	}
};
#endif

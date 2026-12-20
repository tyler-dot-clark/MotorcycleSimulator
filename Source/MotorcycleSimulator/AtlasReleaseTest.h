#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyMap.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"

// Runs at the stationary engine-off start. Exercise real menu input and the
// next pawn samples, including buttons pressed *before* a screen transition.
struct FAtlasReleaseTest
{
	bool bPassed=true;
	int32 Step=0,Checks=0,AxisTrials=0;
	uint32 KillBase=0,ShiftBase=0;
	float Wait=0.f;

	void Check(bool bOK,const TCHAR* What)
	{
		++Checks;
		if (!bOK)
		{
			bPassed=false;
			UE_LOG(LogTemp,Error,TEXT("AtlasRelease step=%d %s"),Step,What);
		}
	}

	bool Tick(ARiderController& PC,AMotorcyclePawn& Bike,float Dt)
	{
		if ((Wait-=FMath::Clamp(Dt,0.f,.065f))>0.f) return false;
		Wait=.085f;
		auto& E=*PC.Experience;
		const auto& C=Bike.GetRide().GetCommands();
		const FKey A=EKeys::Gamepad_FaceButton_Bottom,X=EKeys::Gamepad_FaceButton_Left;
		const FKey LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
		const FKey Start=EKeys::Gamepad_Special_Right,Back=EKeys::Gamepad_Special_Left;
		const FKey LT=EKeys::Gamepad_LeftTriggerAxis,RT=EKeys::Gamepad_RightTriggerAxis,LX=EKeys::Gamepad_LeftX;
		const auto Pad=FInputDeviceId::CreateFromInternalId(422);
		auto Send=[&](FKey K,EInputEvent Type,float V)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,V,Type==IE_Axis ? 1 : 0,Pad));
		};
		auto Press=[&](FKey K){Send(K,IE_Pressed,1.f);};
		auto Release=[&](FKey K){Send(K,IE_Released,0.f);};
		auto Tap=[&](FKey K){Press(K);Release(K);};
		auto Arm=[&](){Press(Back);Tap(X);Release(Back);};
		auto Axes=[&](float Gas,float Brake,float Turn)
		{
			Send(RT,IE_Axis,Gas); Send(LT,IE_Axis,Brake); Send(LX,IE_Axis,Turn);
		};
		auto Visit=[&](bool CheckPause)
		{
			if (CheckPause)
			{
				Tap(Start);
				Check(E.Screen==FPlayerExperience::EScreen::Pause,TEXT("pause while remapped controls held"));
				Tap(Start);
				Check(!E.IsOpen(),TEXT("resume before opening map"));
			}
			Tap(Back);
			Check(PC.IsMapOpen(),TEXT("open from ride"));
			Tap(Back);
			Check(!E.IsOpen(),TEXT("map returns directly to ride"));
		};
		auto Chord=[&](FKey Button,bool bBackFirst)
		{
			Press(Back); Press(Button);
			Release(bBackFirst ? Back : Button);
			Check(!E.IsOpen() && !Bike.IsInspecting(),TEXT("partial chord release keeps helmet view"));
			Release(bBackFirst ? Button : Back);
			Check(!E.IsOpen() && !Bike.IsInspecting() && !PC.Events.Held(),TEXT("complete chord release keeps helmet view"));
		};
		auto Inhibited=[&](const TCHAR* Reason)
		{
			Check(!E.IsOpen() && PC.IsAwaitingNeutral() && !C.bValid && !C.Clutch &&
				!C.RearBrake && !C.FrontBrake && !C.Steer && !C.Throttle,Reason);
		};
		auto Ready=[&]()
		{
			Check(!E.IsOpen() && !PC.IsAwaitingNeutral() && C.bValid && !C.Clutch &&
				!C.RearBrake && !C.FrontBrake && !C.Steer && !C.Throttle && !Bike.GetRide().Shaft().bRunning,
				TEXT("clean resume after release"));
		};
		switch (Step)
		{
		case 0:
			Ready();
			Press(LB); Visit(false);
			break;
		case 1:
			Inhibited(TEXT("LB held before Back"));
			Release(LB);
			break;
		case 2:
			Ready();
			Press(A); Visit(false);
			break;
		case 3:
			Inhibited(TEXT("rear brake held before Back"));
			Release(A);
			break;
		case 4:
			Ready();
			E.Settings.Buttons.Swap(0,3);
			Press(RB); Press(A); Visit(true);
			break;
		case 5:
			Inhibited(TEXT("remapped clutch and brake across Pause and Map"));
			Release(A);
			break;
		case 6:
			Inhibited(TEXT("last remapped button still held"));
			Release(RB); E.Settings.Buttons.Swap(0,3);
			break;
		case 7:
			Ready();
			PC.bReplayPadAxes=true;
			Axes(.8f,.7f,.9f); Visit(false);
			break;
		case 8:
			Inhibited(TEXT("triggers and turn input held"));
			Axes(0,.7f,.9f);
			break;
		case 9:
			Inhibited(TEXT("LT and steering still held"));
			Axes(0,0,.9f);
			break;
		case 10:
			Inhibited(TEXT("steering still held"));
			Axes(0,0,0);
			if (++AxisTrials<10) { Step=7; return false; }
			PC.bReplayPadAxes=false;
			UE_LOG(LogTemp,Display,TEXT("AtlasRelease trials=%d conflictingLiveSamples=%d"),AxisTrials,PC.ReplaySteerConflicts);
			break;
		case 11:
			Ready();
			Press(LB); Tap(Back); PC.FlushPressedKeys();
			Check(PC.IsMapOpen(),TEXT("focus flush leaves map available"));
			Tap(Back);
			break;
		case 12:
			Inhibited(TEXT("focus flush inhibits drive"));
			Arm();
			break;
		case 13:
			Check(PC.Events.NeedsArm(),TEXT("cannot rearm with clutch still held after focus flush"));
			Release(LB);
			break;
		case 14:
			if (PC.Events.NeedsArm()) Arm();
			break;
		case 15:
			Ready();
			Press(LB); Tap(Back); PC.HandlePadLoss();
			Check(E.Lost() && E.Screen==FPlayerExperience::EScreen::Pause,TEXT("disconnect pauses"));
			PC.HandlePadConnection(Pad);
			Press(A);
			break;
		case 16:
			Check(E.Screen==FPlayerExperience::EScreen::Pause,TEXT("reconnection poll cannot resume"));
			Tap(EKeys::Escape);
			break;
		case 17:
			Inhibited(TEXT("reconnection inhibits drive"));
			Arm();
			break;
		case 18:
			Check(PC.Events.NeedsArm(),TEXT("cannot rearm with brake held on reconnect"));
			Release(A);
			break;
		case 19:
			if (PC.Events.NeedsArm()) Arm();
			break;
		case 20:
			Ready();
			KillBase=PC.Events.Delivered[3];
			ShiftBase=PC.Events.Delivered[0]+PC.Events.Delivered[1];
			Chord(EKeys::Gamepad_FaceButton_Right,false);
			break;
		case 21:
		case 23:
			Check(PC.Events.NeedsArm() && PC.Events.Delivered[3]==KillBase+(Step==21 ? 1u : 2u),
				TEXT("one kill per ride chord"));
			Chord(X,Step==23);
			break;
		case 22:
			Ready();
			Chord(EKeys::Gamepad_FaceButton_Right,true);
			break;
		case 24:
			Ready();
			Check(!Bike.IsInspecting() && !Bike.GetRide().GetGear() &&
				PC.Events.Delivered[0]+PC.Events.Delivered[1]==ShiftBase,TEXT("no camera or shift leaks from ride chords"));
			Check(!PC.Events.Pending() && !PC.Events.Delivered[2] && !Bike.GetRide().GetSpeedKmh(),
				TEXT("no ignition or movement during gate checks"));
			UE_LOG(LogTemp,Display,TEXT("AtlasRelease rideChords=4 kills=%u shifts=%u"),PC.Events.Delivered[3]-KillBase,
				PC.Events.Delivered[0]+PC.Events.Delivered[1]-ShiftBase);
			UE_LOG(LogTemp,Display,TEXT("AtlasRelease checks=%d passed=%d"),Checks,bPassed);
			return true;
		}
		++Step;
		return false;
	}
};
#endif

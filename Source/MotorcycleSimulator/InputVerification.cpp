#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "SRiderBench.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"

extern bool VerifyRiderBuffer();

namespace
{
	TSharedPtr<SWidget> FindBenchWidget(TSharedRef<SWidget> Parent, FName Tag)
	{
		if (Parent->GetTag() == Tag) return Parent;
		FChildren* Children = Parent->GetChildren();
		for (int32 I = 0; I < Children->Num(); ++I)
			if (auto Found = FindBenchWidget(Children->GetChildAt(I), Tag)) return Found;
		return nullptr;
	}

	struct FInputVerification
	{
		int32 Frame = 0, Failures = 0;
		double Wait = 0.;
		FVector Frozen{};
		float FrozenSpeed = 0.f;
		float Knob = 0.f;
		bool bConnected = true;
		bool bPulse = false;
		bool bBootChecked = false;
		void Check(bool bPass, const TCHAR* Reason)
		{
			if (bPass) return;
			++Failures;
			UE_LOG(LogTemp, Error, TEXT("InputTest FAIL frame=%d %s"), Frame, Reason);
		}
		void Finish()
		{
			UE_LOG(LogTemp, Display, TEXT("InputTest %s failures=%d"), Failures ? TEXT("FAILED") : TEXT("PASSED"), Failures);
			FPlatformMisc::RequestExitWithStatus(false, Failures ? 1 : 0);
		}
		void Tick(UWorld* World, float Dt)
		{
			Wait += Dt;
			if (Wait < .25) return;
			auto* Rider = Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike = Rider ? Cast<AMotorcyclePawn>(Rider->GetPawn()) : nullptr;
			Check(Bike && Rider->Rig, TEXT("possessed bike"));
			if (!Bike || !Rider->Rig) { Finish(); return; }
			auto Key=[&](FKey K, bool bDown)
			{
				Rider->InputKey(FInputKeyEventArgs::CreateSimulated(K,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f));
			};
			auto Tap=[&](FKey K){Key(K,true);Key(K,false);};
			auto Axis=[&](FKey K,float Value)
			{
				Rider->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Axis,Value));
			};
			if (!bBootChecked && FParse::Param(FCommandLine::Get(),TEXT("ControllerBench")))
			{
				if (Wait < .5)
				{
					if (Rider->IsBenchOpen()) Tap(EKeys::F4);
					return;
				}
				Check(Rider->Events.NeedsArm() && !Rider->IsBenchOpen(),TEXT("launcher bench and exit"));
				Tap(EKeys::I);
				bBootChecked=true;
			}
			if (Wait < 1.) return;
			const auto& Ride = Bike->GetRide();
			const auto& C = Ride.GetCommands();
			const auto& Queue = Rider->Events;
			const uint32* Count = Queue.Delivered;
			auto& Rig = *Rider->Rig;
			switch (++Frame)
			{
			case 1:
				Check(VerifyRiderCalibration(),TEXT("profile verification"));
				Check(VerifyRiderBuffer(),TEXT("source verification"));
				Check(C.bValid && C.Sequence && !Rider->IsAwaitingNeutral(),TEXT("ready"));
				Key(EKeys::C,true); Key(EKeys::S,true); Key(EKeys::SpaceBar,true);
				Tap(EKeys::E); Tap(EKeys::Q); Tap(EKeys::I); Key(EKeys::E,true);
				break;
			case 2:
				Check(C.Clutch==1.f && C.FrontBrake==1.f && C.RearBrake==1.f,TEXT("clutch and both brakes"));
				Check(Queue.LastCount==4 && Queue.Last[0]==ERiderEvent::Up && Queue.Last[1]==ERiderEvent::Down &&
					Queue.Last[2]==ERiderEvent::Start && Queue.Last[3]==ERiderEvent::Up,TEXT("same-frame tap order"));
				Key(EKeys::C,false); Key(EKeys::S,false); Key(EKeys::SpaceBar,false);
				Key(EKeys::W,true);
				break;
			case 7:
				Check(Count[0]==2 && Count[1]==1 && Count[2]==1 && C.Throttle>0.f && Ride.GetSpeedKmh()>0.f,TEXT("hold without repeats"));
				Key(EKeys::E,false);
				Tap(EKeys::Q); Tap(EKeys::K);
				break;
			case 8:
				Check(!C.bValid && C.Throttle==0.f && Count[1]==1 && Count[3]==1 && Queue.NeedsArm(),TEXT("kill wins"));
				Tap(EKeys::I);
				break;
			case 9:
				Check(Queue.NeedsArm() && !C.bValid,TEXT("held throttle blocks restart"));
				Key(EKeys::W,false);
				break;
			case 12:
				Tap(EKeys::I);
				break;
			case 15:
				Check(C.bValid && Count[2]==1,TEXT("deliberate rearm"));
				Key(EKeys::W,true);
				break;
			case 23:
				Frozen = Bike->GetActorLocation();
				FrozenSpeed = Ride.GetSpeedKmh();
				Tap(EKeys::E); Tap(EKeys::F4);
				Check(Rider->IsBenchOpen() && !Queue.Pending(),TEXT("open and discard pending"));
				Key(EKeys::W,false);
				break;
			case 32:
			{
				auto Panel=Rider->GetControls();
				if (!Panel) { Check(false,TEXT("panel unavailable")); Finish(); return; }
				auto Click=[&](FName Tag)
				{
					auto Button=StaticCastSharedPtr<SButton>(FindBenchWidget(Panel.ToSharedRef(),Tag));
					Check(Button.IsValid(),TEXT("button missing"));
					if (Button) Button->SimulateClick();
				};
				Click(TEXT("Demo"));
				auto Slider=StaticCastSharedPtr<SSlider>(FindBenchWidget(Panel.ToSharedRef(),TEXT("DemoAxis2")));
				Check(Slider.IsValid(),TEXT("throttle slider"));
				if (Slider && FApp::CanEverRender())
				{
					const FGeometry Geo=Slider->GetCachedGeometry();
					const FVector2D Mid=Geo.LocalToAbsolute(Geo.GetLocalSize()*.5f);
					const FPointerEvent Press(0,Mid,Mid,{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0.f,FModifierKeysState());
					Slider->OnMouseButtonDown(Geo,Press);
					Check(FMath::IsNearlyEqual(Rig.Raw.Axes[1],.5f,.01f),TEXT("rendered slider midpoint"));
				}
				else Rig.Raw.Axes[1]=.5f;
				Rig.Raw.Axes[0]=.65f; Rig.Raw.Axes[2]=.72f; Rig.Raw.Axes[3]=.32f; Rig.Raw.Axes[4]=.17f;
				Click(TEXT("Tap")); Panel->Pulse(1); Panel->Pulse(0);
				Check(Rig.Presses[0]==2 && Rig.Presses[1]==1,TEXT("mock switch counters"));
				Click(TEXT("Ride with USB"));
				Check(Rider->IsBenchOpen() && !Rig.bDrive,TEXT("demo drive blocked"));
				Panel->SetName(TEXT("Bench test"));
				Rig.Profile.Axes[2].bInvert=true;
				Click(TEXT("Save"));
				Rig.Profile.Axes[2].bInvert=false;
				Click(TEXT("Save"));
				Click(TEXT("Load"));
				Check(Rig.Profile.Axes[2].bInvert && Rig.Output(2)>.25f && Rig.Output(2)<.3f,TEXT("saved inversion and overwrite guard"));
				Panel->Pulse(0); Panel->Pulse(1); Panel->Pulse(0);
				Check(Rig.LastButton==1,TEXT("last button display"));
				break;
			}
			case 39:
				if (FApp::CanEverRender()) FScreenshotRequest::RequestScreenshot(TEXT("ControllerBench"),true,true);
				break;
			case 54:
				UE_LOG(LogTemp, Display,TEXT("InputTest dt=%.6f frozenKmh=%.3f driftCm=%.3f clutch=%.4f mockUp=%u mockDown=%u"),
					Dt,FrozenSpeed,FVector::Dist(Bike->GetActorLocation(),Frozen),Rig.Output(2),Rig.Presses[0],Rig.Presses[1]);
				Check(FrozenSpeed>0.f && Frozen.Equals(Bike->GetActorLocation(),.001) && Ride.GetSpeedKmh()==FrozenSpeed,TEXT("no motion in bench"));
				Tap(EKeys::F4);
				break;
			case 57:
				Check(!Rider->IsBenchOpen() && Queue.NeedsArm() && !C.bValid && Count[0]==2,TEXT("no input leaks"));
				Tap(EKeys::I);
				break;
			case 60:
				Check(C.bValid,TEXT("resume"));
				Tap(EKeys::Q); Key(EKeys::R,true);
				break;
			case 61:
				Key(EKeys::R,false);
				Check(Bike->GetResetCount()==1 && !Queue.Pending() && Count[1]==1 && !Ride.GetSpeedKmh(),TEXT("reset clears shift"));
				break;
			case 65:
				Check(C.bValid && C.Throttle==0,TEXT("reset recovery"));
				Tap(EKeys::F4);
				break;
			case 68:
			{
				// Feed the same poll boundary as a real device. No USB hardware is acquired.
				Rig.bDemo=false;
				Rig.bLive=true;
				Rig.Devices.Add(FRiderUsbDevice{TEXT("synthetic"),TEXT("One knob")});
				Rig.DeviceIndex=Rig.Devices.Num()-1;
				Rig.Profile=FRiderProfile{};
				Rig.Profile.DeviceId=TEXT("synthetic");
				Rig.Profile.Axes[1].Channel=4;
				Rig.Profile.Axes[1].DeadZone=0.f;
				Rig.Profile.Buttons[0]=2;
				Rig.Profile.Buttons[1]=3;
				Rig.TestRead=[this](FRiderUsbSample& Out)
				{
					Out=FRiderUsbSample{};
					Out.AxisMask=16;
					Out.Axes[4]=Knob;
					Out.ButtonMask=12;
					if (bPulse)
					{
						Out.Changes.Add(4); Out.Changes.Add(0);
						Out.Changes.Add(8); Out.Changes.Add(0);
						bPulse=false;
					}
					return bConnected;
				};
				break;
			}
			case 71:
				Rider->CloseControls(true);
				Check(!Rider->IsBenchOpen() && Rider->UsingUsb(),TEXT("select test USB"));
				break;
			case 74:
				Tap(EKeys::I);
				break;
			case 77:
				Check(C.bValid,TEXT("armed in mixed mode"));
				Knob=.625f;
				bPulse=true;
				Key(EKeys::C,true);
				break;
			case 78:
				Check(C.Clutch==1.f && C.Throttle==Knob && Count[0]==3 && Count[1]==2,TEXT("direct knob, clutch key, two quick shifts"));
				Key(EKeys::C,false);
				break;
			case 90:
				FrozenSpeed=Ride.GetSpeedKmh();
				Check(FrozenSpeed>0 && C.bValid,TEXT("synthetic drive"));
				bConnected=false;
				Key(EKeys::W,true);
				break;
			case 93:
				Check(!C.bValid && C.Throttle==0 && Ride.GetSpeedKmh()<FrozenSpeed && Rider->UsbLost() && Queue.NeedsArm(),
					TEXT("USB unplug inhibits held throttle and no fallback"));
				UE_LOG(LogTemp, Display,TEXT("InputTest synthetic disconnect %.3f to %.3f km/h, up=%u down=%u start=%u kill=%u valid=%d"),
					FrozenSpeed,Ride.GetSpeedKmh(),Count[0],Count[1],Count[2],Count[3],C.bValid);
				Key(EKeys::W,false);
				Rig.TestRead=nullptr;
				Tap(EKeys::F4);
				Tap(EKeys::F4);
				break;
			case 96:
				Check(Queue.NeedsArm() && !Rider->UsingUsb(),TEXT("manual fallback still locked"));
				Tap(EKeys::I);
				break;
			case 100:
				Check(C.bValid && !C.Throttle,TEXT("deliberate return to keyboard"));
				Tap(EKeys::Gamepad_RightShoulder);
				Key(EKeys::Gamepad_Special_Left,true);
				Tap(EKeys::Gamepad_FaceButton_Left);
				Tap(EKeys::Gamepad_FaceButton_Right);
				Key(EKeys::Gamepad_Special_Left,false);
				Rider->FlushPressedKeys();
				Check(Queue.KillPending() && Queue.Pending()==1,TEXT("gamepad kill survives focus flush before step"));
				break;
			case 103:
				Check(!C.bValid && Queue.NeedsArm() && Count[0]==3 && Count[2]==1 && Count[3]==2,
					TEXT("gamepad kill supersedes shift and start"));
				Key(EKeys::Gamepad_Special_Left,true);
				Tap(EKeys::Gamepad_FaceButton_Left);
				Key(EKeys::Gamepad_Special_Left,false);
				break;
			case 106:
				Check(C.bValid && !C.Throttle && !Queue.Awaiting() && Count[2]==1 && Count[3]==2,
					TEXT("gamepad rearm without starter leak"));
				UE_LOG(LogTemp, Display,TEXT("InputTest simulated gamepad after flush up=%u start=%u kill=%u valid=%d"),
					Count[0],Count[2],Count[3],C.bValid);
				Check(!Rider->bHighBeam && !Rider->TurnSignal,TEXT("lighting defaults"));
				Key(EKeys::Gamepad_LeftThumbstick,true);
				Key(EKeys::Gamepad_LeftThumbstick,true);
				Rider->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftThumbstick,IE_Repeat,1.f));
				Check(Rider->bHighBeam,TEXT("one beam edge per press"));
				Key(EKeys::Gamepad_LeftThumbstick,false);
				Tap(EKeys::L);
				Check(!Rider->bHighBeam,TEXT("keyboard beam"));
				Tap(EKeys::Gamepad_DPad_Left);
				Check(Rider->TurnSignal==-1,TEXT("left signal"));
				Tap(EKeys::Gamepad_DPad_Right);
				Check(Rider->TurnSignal==1,TEXT("opposite signal"));
				Tap(EKeys::Gamepad_DPad_Right);
				Check(!Rider->TurnSignal,TEXT("cancel signal"));
				Key(EKeys::Gamepad_RightThumbstick,true);
				Axis(EKeys::Gamepad_RightTriggerAxis,.525f);
				Axis(EKeys::Gamepad_LeftTriggerAxis,.2875f);
				Axis(EKeys::Gamepad_LeftX,.57f);
				Axis(EKeys::Gamepad_RightX,.575f);
				Axis(EKeys::Gamepad_RightY,-.575f);
				break;
			case 109:
				UE_LOG(LogTemp, Display,TEXT("InputTest gamepad RT=%.3f LT=%.3f steer=%.3f look=(%.3f,%.3f)"),
					C.Throttle,C.FrontBrake,C.Steer,C.LookYaw,C.LookPitch);
				Check(C.bValid && Rider->bRearLook && FMath::IsNearlyEqual(C.Throttle,.5f,.001f) &&
					FMath::IsNearlyEqual(C.FrontBrake,.25f,.001f) && C.Steer>0.f &&
					FMath::IsNearlyEqual(C.LookYaw,.5f,.001f) && FMath::IsNearlyEqual(C.LookPitch,.5f,.001f),
					TEXT("concurrent analog controls and rear look"));
				Key(EKeys::Gamepad_RightThumbstick,false);
				Check(!Rider->bRearLook,TEXT("release rear look"));
				Rider->ResetMenuInput();
				break;
			case 112:
				Check(!C.bValid && !C.Throttle && !C.FrontBrake && Queue.Awaiting(),TEXT("held triggers gated after menu"));
				Axis(EKeys::Gamepad_RightTriggerAxis,0.f);
				Axis(EKeys::Gamepad_LeftTriggerAxis,0.f);
				Axis(EKeys::Gamepad_LeftX,.05f);
				Axis(EKeys::Gamepad_RightX,-.05f);
				Axis(EKeys::Gamepad_RightY,.05f);
				break;
			case 115:
				Check(C.bValid && !C.Steer && !C.LookYaw && !C.LookPitch,TEXT("stick drift ignored"));
				Key(EKeys::Gamepad_FaceButton_Bottom,true);
				Key(EKeys::Gamepad_LeftShoulder,true);
				Tap(EKeys::Gamepad_RightShoulder);
				Tap(EKeys::Gamepad_FaceButton_Right);
				break;
			case 118:
			{
				Check(C.bValid && C.Clutch>0.f && C.RearBrake>0.f && Count[0]==4 && Count[1]==3,
					TEXT("gamepad clutch, rear brake and unmodified shifting"));
				Key(EKeys::Gamepad_FaceButton_Bottom,false);
				Key(EKeys::Gamepad_LeftShoulder,false);
				const auto Pad = FInputDeviceId::CreateFromInternalId(421);
				Rider->HandlePadConnection(Pad);
				for (const FKey& K : {EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,
					EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_Special_Left})
					Rider->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f,0,Pad));
				Rider->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_RightTriggerAxis,IE_Axis,.9f,1,Pad));
				break;
			}
			case 121:
				Check(C.bValid && !C.Throttle && !C.RearBrake && !Rider->bHighBeam && Count[1]==3 &&
					Bike->GetResetCount()==1,TEXT("held inputs ignored on controller connection"));
				for (const FKey& K : {EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,
					EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_Special_Left})
					Key(K,false);
				Axis(EKeys::Gamepad_RightTriggerAxis,0.f);
				Tap(EKeys::Gamepad_LeftThumbstick);
				break;
			case 124:
				Check(Rider->bHighBeam,TEXT("fresh beam press after connection"));
				Rider->Experience->Settings.bInvert=true;
				Axis(EKeys::Gamepad_RightY,-.575f);
				break;
			case 127:
				Check(FMath::IsNearlyEqual(C.LookPitch,-.5f,.001f),TEXT("inverted vertical look"));
				UE_LOG(LogTemp,Display,TEXT("InputTest after connection high=%d invertedLook=%.3f resets=%d"),
					Rider->bHighBeam,C.LookPitch,Bike->GetResetCount());
				Finish();
				break;
			}
		}
	};
}
void StartInputVerification(APracticeGameMode* Mode)
{
	const auto Test=MakeShared<FInputVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(World,Dt);
	});
}
#endif

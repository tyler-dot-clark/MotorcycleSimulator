#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "BikeVisuals.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "PracticeLot.h"
#include "ProceduralMeshComponent.h"
#include "RiderController.h"
#include "UnrealClient.h"

// Run once from the rendered experience test after entering a new ride.
// Game time drives input sequencing. Only the benchmark consumes wall time.
class FExperienceLampTest
{
	enum class EPhase
	{
		Start, Low, High, Hold, Pause, Resume, RearLook, Return, Helmet, Profile, SelectFront, Front,
		Blink, Running, FrontBrake, RearBrake, Cancel, Timing, Restore
	};
	EPhase Phase = EPhase::Start;
	float Age = 0.f;
	float SunBefore = 0.f, SkyBefore = 0.f;
	TWeakObjectPtr<UDirectionalLightComponent> Sun;
	TWeakObjectPtr<USkyLightComponent> Sky;
	FTransform HelmetPose;

	// Rotate the order across three blocks to distribute warm-up and clock drift.
	static constexpr int32 Order[] = {0,1,2, 1,2,0, 2,0,1};
	int32 Window = 0, Frames = 0;
	double ChangedAt = 0., StartAt = 0.;
	double TotalSeconds[3]{};
	int32 TotalFrames[3]{};

	void Check(bool bOK, const TCHAR* Test)
	{
		bPassed &= bOK;
		UE_LOG(LogTemp,Display,TEXT("Ride21 lighting %s pass=%d"),Test,bOK);
	}

	void Next(EPhase InPhase)
	{
		Phase = InPhase;
		Age = 0.f;
	}

	static void Key(ARiderController& PC, FKey Button, EInputEvent Event)
	{
		PC.InputKey(FInputKeyEventArgs::CreateSimulated(Button,Event,Event==IE_Released ? 0.f : 1.f));
	}

	static void Tap(ARiderController& PC, FKey Button)
	{
		Key(PC,Button,IE_Pressed);
		Key(PC,Button,IE_Released);
	}

	static void Shot(const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(Name,true,true);
	}

	// Independent observer of the two outboard instrument lamps. A frozen
	// indicator must fail even if the selected input and emitter agree.
	static bool Indicators(AMotorcyclePawn& Bike, int32 Side)
	{
		TInlineComponentArray<UProceduralMeshComponent*> Parts(&Bike);
		const auto* Spot = Bike.FindComponentByClass<USpotLightComponent>();
		for (const auto* Part : Parts)
			if (Spot && Part->GetAttachParent()==Spot->GetAttachParent() && Part->GetNumSections()==16)
				return Part->IsMeshSectionVisible(14)==(Side<0) && Part->IsMeshSectionVisible(15)==(Side>0);
		return false;
	}

	// Exercise the actual mounted components with known pose inputs. No write to
	// simulation state. Restore the original pose before the viewport draws.
	void PoseCheck(AMotorcyclePawn& Bike, UBikeVisuals& Art)
	{
		const auto& Ride = Bike.GetRide();
		auto* Spot = Bike.FindComponentByClass<USpotLightComponent>();
		if (!Spot) { Check(false,TEXT("missing projector")); return; }
		const auto Pose = [&](float Lean, float Bar, const FWheelState& Wheels)
		{
			Art.UpdatePose(Lean,Bar,0.f,Ride.GetDisplaySpeedMph(),FMath::RoundToInt(Ride.GetRpm()),Ride.GetGear(),&Wheels);
		};
		FWheelState Probe = Ride.Wheels();
		Probe.bCoupled = true;
		Probe.PitchRad = 0.;
		Pose(0,0,Probe);
		const FVector Forward = Spot->GetForwardVector();
		const FVector Upright = Spot->GetUpVector();
		Pose(0,16,Probe);
		Check(Art.CheckLighting(true,0,false) && Forward.Dot(Spot->GetForwardVector()) < .99,TEXT("steer 16 deg"));
		Pose(-27,0,Probe);
		// Roll rotates the asymmetric cutoff around the common optical axis.
		// The straight-ahead ray itself must remain invariant in pure roll.
		Check(Art.CheckLighting(true,0,false) && FMath::Abs(Art.GetRelativeRotation().Roll+27.)<.01 &&
			Spot->GetForwardVector().Equals(Forward,.001) &&
			FMath::IsNearlyEqual(Upright.Dot(Spot->GetUpVector()),FMath::Cos(FMath::DegreesToRadians(27.)),.001),
			TEXT("lean -27 deg"));
		Probe.PitchRad = FMath::DegreesToRadians(8.);
		Pose(0,0,Probe);
		Check(Art.CheckLighting(true,0,false) && FMath::Abs(Art.GetRelativeRotation().Pitch-8.)<.01 &&
			Forward.Dot(Spot->GetForwardVector()) < .995,TEXT("pitch 8 deg"));
		Pose(Ride.GetLeanDegrees(),float(FMath::RadiansToDegrees(Ride.Balance().BarRad)),Ride.Wheels());
	}

	void SelectWindow(ARiderController& PC, AMotorcyclePawn& Bike)
	{
		const int32 Mode = Order[Window];
		Bike.bTestDark = Mode==0;
		if (PC.bHighBeam != (Mode==2)) Tap(PC,EKeys::Gamepad_LeftThumbstick);
		ChangedAt = FPlatformTime::Seconds();
		StartAt = 0.;
		Frames = 0;
	}

	void TimeWindow(ARiderController& PC, AMotorcyclePawn& Bike, UBikeVisuals& Art)
	{
		const double Now = FPlatformTime::Seconds();
		const int32 Mode = Order[Window];
		if (!StartAt)
		{
			if (Now-ChangedAt < .35) return;
			TInlineComponentArray<USpotLightComponent*> Lights(&Bike);
			int32 Count = 0;
			for (const auto* Light : Lights) Count += Light->IsVisible() ? 1 : 0;
			Check(Count==Mode && Bike.CameraIndex()==0 && (Mode==0 || Art.CheckLighting(Mode==2,0,false)),
				TEXT("projection count and helmet"));
			StartAt = FPlatformTime::Seconds();
			return;
		}
		++Frames;
		const double Seconds = Now-StartAt;
		if (Seconds < 1.25) return;
		TotalFrames[Mode] += Frames;
		TotalSeconds[Mode] += Seconds;
		UE_LOG(LogTemp,Display,TEXT("Ride21 lighting window=%d spots=%d frames=%d seconds=%.4f wall_ms=%.3f"),
			Window,Mode,Frames,Seconds,1000.*Seconds/Frames);
		if (++Window < UE_ARRAY_COUNT(Order))
		{
			SelectWindow(PC,Bike);
			return;
		}
		const double Off = 1000.*TotalSeconds[0]/TotalFrames[0];
		const double Low = 1000.*TotalSeconds[1]/TotalFrames[1];
		const double High = 1000.*TotalSeconds[2]/TotalFrames[2];
		UE_LOG(LogTemp,Display,TEXT("Ride21 lighting mean wall_ms off=%.3f low=%.3f high=%.3f low_delta=%.3f high_delta=%.3f"),
			Off,Low,High,Low-Off,High-Off);
		Bike.bTestDark = false;
		if (PC.bHighBeam) Tap(PC,EKeys::L);
		Next(EPhase::Restore);
	}

public:
	bool bPassed = true;

	bool Tick(ARiderController& PC, AMotorcyclePawn& Bike, float Dt)
	{
		auto* Art = Bike.FindComponentByClass<UBikeVisuals>();
		auto* Camera = Bike.FindComponentByClass<UCameraComponent>();
		if (!Art || !Camera || !PC.Experience)
		{
			Check(false,TEXT("missing rig or experience"));
			return true;
		}
		Age += Dt;
		const auto& Input = Bike.GetRide().GetCommands();
		const auto Lit = [&](bool bHigh, int32 Signal=0, bool bStop=false)
		{
			return PC.bHighBeam==bHigh && PC.TurnSignal==Signal && Art->CheckLighting(bHigh,Signal,bStop);
		};
		const auto SameHelmet = [&]()
		{
			return Bike.CameraIndex()==0 && HelmetPose.GetLocation().Equals(Camera->GetComponentLocation(),1.) &&
				HelmetPose.GetRotation().Equals(Camera->GetComponentQuat(),.001);
		};
		const auto FrontInput = [&](float Value)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftTriggerAxis,IE_Axis,Value));
		};
		const FKey L3 = EKeys::Gamepad_LeftThumbstick, R3 = EKeys::Gamepad_RightThumbstick;
		const FKey X = EKeys::Gamepad_FaceButton_Left, A = EKeys::Gamepad_FaceButton_Bottom;
		const FKey Start = EKeys::Gamepad_Special_Right;
		switch (Phase)
		{
		case EPhase::Start:
			if (Age < .35f) break;
			Check(Lit(false) && Bike.CameraIndex()==0,TEXT("default low and running tail"));
			for (TActorIterator<APracticeLot> It(Bike.GetWorld()); It; ++It)
			{
				Sun = It->FindComponentByClass<UDirectionalLightComponent>();
				Sky = It->FindComponentByClass<USkyLightComponent>();
				break;
			}
			if (!Sun.IsValid() || !Sky.IsValid())
			{
				Check(false,TEXT("missing environment lights"));
				return true;
			}
			SunBefore = Sun->Intensity;
			SkyBefore = Sky->Intensity;
			Sun->SetIntensity(.20f);
			Sky->SetIntensity(.025f);
			Next(EPhase::Low);
			break;
		case EPhase::Low:
			if (Age < .7f) break;
			Check(Lit(false) && Sun->Intensity<.21f && Sky->Intensity<.03f,TEXT("reduced ambient low"));
			HelmetPose = Camera->GetComponentTransform();
			Shot(TEXT("Ride21Low"));
			Next(EPhase::High);
			break;
		case EPhase::High:
			Key(PC,L3,IE_Pressed);
			Next(EPhase::Hold);
			break;
		case EPhase::Hold:
			if (Age < .45f)
			{
				Key(PC,L3,IE_Repeat);
				Key(PC,L3,IE_Pressed);
				if (!Lit(true)) Check(false,TEXT("held L3 changed beam"));
				break;
			}
			Key(PC,L3,IE_Released);
			Check(Lit(true) && SameHelmet() && Sun->Intensity<.21f && Sky->Intensity<.03f,TEXT("held L3 matched high"));
			Shot(TEXT("Ride21High"));
			Next(EPhase::Pause);
			break;
		case EPhase::Pause:
			PoseCheck(Bike,*Art);
			Tap(PC,Start);
			Next(EPhase::Resume);
			break;
		case EPhase::Resume:
			if (Age < .4f) break;
			Tap(PC,L3);
			Tap(PC,R3);
			Check(PC.Experience->IsOpen() && Lit(true) && !PC.bRearLook,TEXT("paused stick clicks blocked"));
			Tap(PC,Start);
			Next(EPhase::RearLook);
			break;
		case EPhase::RearLook:
			if (Age < .4f) break;
			Check(!PC.Experience->IsOpen() && Lit(true),TEXT("resume high"));
			Key(PC,R3,IE_Pressed);
			Next(EPhase::Return);
			break;
		case EPhase::Return:
			if (Age < .4f) break;
			Check(Lit(true) && PC.bRearLook && Camera->GetForwardVector().Dot(Bike.GetActorForwardVector())<-.9,
				TEXT("R3 rearward high"));
			Shot(TEXT("Ride21Behind"));
			Key(PC,R3,IE_Released);
			Next(EPhase::Helmet);
			break;
		case EPhase::Helmet:
			if (Age < .6f) break;
			Check(SameHelmet() && Lit(true) && !PC.bRearLook,TEXT("helmet restored"));
			Tap(PC,X);
			Next(EPhase::Profile);
			break;
		case EPhase::Profile:
			if (Age < .32f) break;
			Check(Bike.CameraIndex()==1 && Lit(true),TEXT("X profile"));
			Shot(TEXT("Ride21Profile"));
			Next(EPhase::SelectFront);
			break;
		case EPhase::SelectFront:
			Tap(PC,X);
			Tap(PC,EKeys::Gamepad_DPad_Left);
			Next(EPhase::Front);
			break;
		case EPhase::Front:
			if (Age < .23f) break;
			Check(Bike.CameraIndex()==2 && Lit(true,-1) && Indicators(Bike,-1),TEXT("X front left signal"));
			Shot(TEXT("Ride21FrontLeft"));
			Next(EPhase::Blink);
			break;
		case EPhase::Blink:
			if (Age < .21f) break;
			Check(Lit(true,-1) && Indicators(Bike,0),TEXT("left dark phase"));
			Tap(PC,X);
			Tap(PC,EKeys::Gamepad_DPad_Right);
			Next(EPhase::Running);
			break;
		case EPhase::Running:
			if (Age < .23f) break;
			Check(Bike.CameraIndex()==3 && Lit(true,1) && Indicators(Bike,1),TEXT("X rear running right signal"));
			Shot(TEXT("Ride21RunningRight"));
			FrontInput(.85f);
			Next(EPhase::FrontBrake);
			break;
		case EPhase::FrontBrake:
			if (Age < .68f) break;
			Check(Input.FrontBrake>.1f && Input.RearBrake<.001f && Lit(true,1,true),TEXT("front only stop light"));
			Shot(TEXT("Ride21FrontBrake"));
			FrontInput(0.f);
			Key(PC,A,IE_Pressed);
			Next(EPhase::RearBrake);
			break;
		case EPhase::RearBrake:
			if (Age < .68f) break;
			Check(Input.FrontBrake<.001f && Input.RearBrake>.1f && Lit(true,1,true),TEXT("rear only stop light"));
			Shot(TEXT("Ride21RearBrake"));
			Key(PC,A,IE_Released);
			Tap(PC,EKeys::Gamepad_DPad_Right);
			Next(EPhase::Cancel);
			break;
		case EPhase::Cancel:
			if (Age < .65f) break;
			Check(Lit(true),TEXT("cancel and tail restored"));
			Tap(PC,X);
			Tap(PC,EKeys::L);
			Sun->SetIntensity(SunBefore);
			Sky->SetIntensity(SkyBefore);
			UE_LOG(LogTemp,Display,TEXT("Ride21 lighting timing t.MaxFPS=%.2f r.VSync=%d"),
				IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))->GetFloat(),
				IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))->GetInt());
			Check(!PC.bHighBeam,TEXT("keyboard L off"));
			SelectWindow(PC,Bike);
			Next(EPhase::Timing);
			break;
		case EPhase::Timing:
			TimeWindow(PC,Bike,*Art);
			break;
		case EPhase::Restore:
			if (Age < .2f) break;
			Check(SameHelmet() && Lit(false) && Sun->Intensity==SunBefore && Sky->Intensity==SkyBefore,
				TEXT("low helmet and ambient restored"));
			return true;
		}
		return false;
	}
};
#endif

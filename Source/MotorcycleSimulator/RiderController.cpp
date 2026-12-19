#include "RiderController.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineBench.h"
#include "AssistedRide.h"
#include "County.h"
#include "CountyMap.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "MotorcyclePawn.h"
#include "RideTuning.h"
#include "RiderRig.h"
#include "SCountyGraphics.h"
#include "SRiderBench.h"
#include "SRideTuning.h"
#include "UnrealClient.h"

void ARiderController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
	if (!Bike || !IsLocalPlayerController()) return;
	RequireNeutral();
	if (!Rig) Rig = MakeShared<FRiderRig>();
	bAutoOpen = FParse::Param(FCommandLine::Get(), TEXT("ControllerBench"));
#if WITH_DEV_AUTOMATION_TESTS
	if (GetWorld()->WorldType == EWorldType::Game && FNeutralBench::Requested()) return;
#endif

	FString Directory = FPaths::ProjectSavedDir() / TEXT("Tuning");
	const TCHAR* Args = FCommandLine::Get();
	if (FParse::Param(Args, TEXT("TuningTest")) || FParse::Param(Args, TEXT("ManualTest")) || FParse::Param(Args,TEXT("CountyTest")))
	{
		Directory = FPaths::ProjectSavedDir() / TEXT("Automation/Tuning") / FGuid::NewGuid().ToString();
	}
	else if (FApp::IsUnattended() || FParse::Param(Args, TEXT("RideTest")) || FParse::Param(Args, TEXT("RideViews")) || FParse::Param(Args, TEXT("InputTest")))
	{
		return; // Regression runs always use factory values and never touch rider files.
	}
	if (Bike->GetRide().UsesBalance()) Directory /= TEXT("Balance");
	else if (Bike->GetRide().UsesWheels()) Directory /= TEXT("Wheels");
	else if (Bike->GetRide().IsManual()) Directory /= TEXT("Manual");
	else if (Bike->GetRide().IsMT07()) Directory /= TEXT("MT07");
	Tuning = MakeShared<FRideTuning>(*Bike, *this, Directory);
}

bool ARiderController::InputKey(const FInputKeyEventArgs& Params)
{
	if (Params.Key == EKeys::F5 && County::Enhanced())
	{
		if (Params.Event == IE_Pressed) ToggleGraphics();
		return true;
	}
	if (IsGraphicsOpen()) return true;
	if (Atlas && !Controls && !IsTuningOpen() && Params.Key != EKeys::F1)
	{
		if (Params.Key == EKeys::M && Params.Event == IE_Pressed)
		{
			const auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
			if (bMapOpen || (Bike && Bike->GetRide().GetSpeedKmh() < .1f))
			{
				MapWarningUntil = 0.;
				bMapOpen = !bMapOpen;
				RequireNeutral();
			}
			else MapWarningUntil = FPlatformTime::Seconds() + 2.;
			return true;
		}
		if (bMapOpen)
		{
			if (Params.Key == EKeys::G && Params.Event == IE_Pressed)
			{
				Atlas->bHome = !Atlas->bHome;
				return true;
			}
			// Keep actual held levels so the release gate sees them on resume.
			// Skip rider event queues, jumps and other panels while parked.
			return Super::InputKey(Params);
		}
	}
	if (Params.Key == EKeys::F1)
	{
		if (Params.Event == IE_Pressed)
		{
			if (auto* Viewport = GetWorld()->GetGameViewport()) Viewport->SetViewMode(VMI_Lit);
		}
		return true;
	}
	if (Params.Key == EKeys::X && Params.Event == IE_Pressed && !Controls && !IsTuningOpen())
	{
		// Leave the cue visible long enough to explain a quick tap at zero pull.
		ClutchHintSeconds = 2.f;
	}
	if (Params.Event == IE_Pressed && Params.Key == EKeys::F4 && !IsTuningOpen() && Rig && !IsInputKeyDown(EKeys::LeftAlt) && !IsInputKeyDown(EKeys::RightAlt))
	{
		if (Controls) CloseControls(false);
		else OpenControls();
		return true;
	}
	if (Controls) return true;
	if (!IsTuningOpen() && Params.Event == IE_Pressed && (Params.Key == EKeys::N || Params.Key == EKeys::Home))
	{
		if (auto* Bike = Cast<AMotorcyclePawn>(GetPawn()); Bike && Bike->IsFlint())
		{
			Bike->RequestStation(Params.Key == EKeys::Home);
			return true;
		}
	}
	if (!IsTuningOpen() && (Params.Event == IE_Pressed || Params.Event == IE_Released))
	{
		const FKey& Key = Params.Key;
		const int32 Bit = (Key == EKeys::E || Key == EKeys::Gamepad_DPad_Up) ? 1 :
			(Key == EKeys::Q || Key == EKeys::Gamepad_DPad_Down) ? 2 :
			(Key == EKeys::I || Key == EKeys::Gamepad_Special_Right) ? 4 :
			(Key == EKeys::K || Key == EKeys::Gamepad_Special_Left) ? 8 : 0;
		if (Bit)
		{
			uint8& Held = Key.IsGamepadKey() ? PadMask : KeyMask;
			if (Params.Event == IE_Pressed) Held |= Bit;
			else Held &= ~Bit;
			const uint8 Hardware = UsingUsb() ? Rig->MapButtons(Rig->Raw.Buttons) : 0;
			Events.Buttons(KeyMask | PadMask | Hardware, FPlatformTime::Seconds());
			return true;
		}
	}
	if (Params.Event == IE_Pressed && Params.Key == EKeys::V && !IsTuningOpen())
	{
		if (auto* Bike = Cast<AMotorcyclePawn>(GetPawn()))
		{
#if WITH_DEV_AUTOMATION_TESTS
			if (Bike->GetEngineBench()) return false;
#endif
			Bike->CycleView();
			return true;
		}
	}
	if (Params.Event == IE_Pressed && Tuning)
	{
		if (Params.Key == EKeys::F2)
		{
			if (IsTuningOpen()) CloseTuning();
			else OpenTuning();
			return true;
		}
		if (Params.Key == EKeys::H && !IsTuningOpen())
		{
			bHidePanels = !HidePanels();
			bTelemetry = false;
			return true;
		}
		if (Params.Key == EKeys::F3)
		{
			bTelemetry = !bTelemetry;
			return true;
		}
	}
	return IsTuningOpen() || Super::InputKey(Params);
}

void ARiderController::ToggleGraphics()
{
	auto* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (GraphicsPanel)
	{
		if (Viewport)
		{
			SetShowMouseCursor(false);
			SetInputMode(FInputModeGameOnly());
			Viewport->RemoveViewportWidgetContent(GraphicsPanel.ToSharedRef());
		}
		GraphicsPanel.Reset();
		Super::FlushPressedKeys();
		RequireNeutral();
		return;
	}
	const auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
	if (!Viewport || !Bike || !Bike->IsCounty() || !County::Enhanced() ||
		!IsLocalPlayerController() || IsTuningOpen() || IsMapOpen() || IsBenchOpen()) return;
	Super::FlushPressedKeys();
	RequireNeutral();
	GraphicsPanel = SNew(SCountyGraphics).Rider(this);
	Viewport->AddViewportWidgetContent(GraphicsPanel.ToSharedRef(), 110);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly().SetWidgetToFocus(GraphicsPanel).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void ARiderController::OpenTuning()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport) return;
	Super::FlushPressedKeys();
	RequireNeutral();
	Tuning->BeginEdit();
	Panel = SNew(SRideTuning).Model(Tuning).Rider(this);
	Viewport->AddViewportWidgetContent(Panel.ToSharedRef(), 100);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void ARiderController::CloseTuning()
{
	if (!Panel) return;
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	Super::FlushPressedKeys();
	RequireNeutral();
	if (auto* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
	}
	Panel.Reset();
	if (!Tuning->SaveSession())
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not autosave tuning: %s"), *Tuning->Message());
	}
}

void ARiderController::FinishTuning()
{
	if (!Tuning) return;
	if (Panel) CloseTuning();
	else if (!Tuning->SaveSession())
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not save final tuning: %s"), *Tuning->Message());
	}
	Tuning.Reset();
}

void ARiderController::OnUnPossess()
{
	if (IsGraphicsOpen()) ToggleGraphics();
	Atlas.Reset();
	bMapOpen = false;
	MapWarningUntil = 0.;
	if (Controls) CloseControls(false);
	Rig.Reset();
	RequireNeutral();
	FinishTuning();
	Super::OnUnPossess();
}

void ARiderController::SetupInputComponent()
{
	Super::SetupInputComponent();

	auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem || RiderContext)
	{
		return;
	}

	RiderContext = NewObject<UInputMappingContext>(this);
	auto MapAxis = [this](const FName Name, FKey Positive, FKey Pad, float DeadZone, FKey Negative = EKeys::Invalid)
	{
		auto* Action = NewObject<UInputAction>(RiderContext, Name);
		Action->ValueType = EInputActionValueType::Axis1D;
		if (Positive.IsValid()) RiderContext->MapKey(Action, Positive);
		if (Negative.IsValid())
		{
			// Pressing both direction keys cancels out.
			Action->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
			RiderContext->MapKey(Action, Negative).Modifiers.Add(NewObject<UInputModifierNegate>(RiderContext));
		}
		if (!Pad.IsValid()) return Action;
		FEnhancedActionKeyMapping& Mapping = RiderContext->MapKey(Action, Pad);
		if (DeadZone > 0.f)
		{
			auto* Modifier = NewObject<UInputModifierDeadZone>(RiderContext);
			Modifier->Type = EDeadZoneType::Axial;
			Modifier->LowerThreshold = DeadZone;
			Mapping.Modifiers.Add(Modifier);
		}
		return Action;
	};

	ThrottleAction = MapAxis(TEXT("Throttle"), EKeys::W, EKeys::Gamepad_RightTriggerAxis, .05f);
	ClutchAction = MapAxis(TEXT("Clutch"), EKeys::C, EKeys::Gamepad_LeftShoulder, 0.f);
	// Sample the trigger independently so it never inherits the keyboard pressure ramp.
	FrontBrakeAction = MapAxis(TEXT("FrontBrake"), EKeys::SpaceBar, EKeys::Invalid, 0.f);
	FrontTriggerAction = MapAxis(TEXT("FrontTrigger"), EKeys::Invalid, EKeys::Gamepad_LeftTriggerAxis, .05f);
	RearBrakeAction = MapAxis(TEXT("RearBrake"), EKeys::S, EKeys::Gamepad_FaceButton_Bottom, 0.f);
	SteerAction = MapAxis(TEXT("Steer"), EKeys::D, EKeys::Gamepad_LeftX, .2f, EKeys::A);
	LookYawAction = MapAxis(TEXT("LookYaw"), EKeys::Right, EKeys::Gamepad_RightX, .2f, EKeys::Left);
	LookPitchAction = MapAxis(TEXT("LookPitch"), EKeys::Up, EKeys::Gamepad_RightY, .2f, EKeys::Down);
	ResetAction = MapAxis(TEXT("Reset"), EKeys::R, EKeys::Gamepad_FaceButton_Top, 0.f);
	FModifyContextOptions Options;
	Options.bForceImmediately = true;
	Subsystem->AddMappingContext(RiderContext, 0, Options);

	// Single-rider session. Both disconnection and reconnection invalidate held commands.
	IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddWeakLambda(this,
		[this](EInputDeviceConnectionState, FPlatformUserId, FInputDeviceId) { FlushPressedKeys(); });
}

void ARiderController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsGraphicsOpen()) ToggleGraphics();
	if (Controls) CloseControls(false);
	Rig.Reset();
	FinishTuning();
	if (RiderContext)
	{
		IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().RemoveAll(this);
		if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(RiderContext);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ARiderController::FlushPressedKeys()
{
	Super::FlushPressedKeys();
	if (bSeenFocus && !IsTuningOpen() && !Controls && !IsGraphicsOpen()) Events.Clear(true);
	RequireNeutral();
}

void ARiderController::RequireNeutral()
{
	Events.Clear(false);
	KeyMask = PadMask = 0;
	bResetHeld = false;
	KeyPull = 0.f;
	KeyFrontPressure = KeyRearPressure = 0.f;
	bHoldRelease = false;
	bRapidHeld = false;
	ClutchHintSeconds = 0.f;
	Throttle = 0.f;
	Steer = 0.f;
}

FRiderCommands ARiderController::SampleCommands(float DeltaSeconds)
{
	FRiderCommands Commands;
	Commands.Sequence = ++SampleNumber;
	const auto* Input = Cast<UEnhancedPlayerInput>(PlayerInput);
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	const bool bNeedFocus = FApp::CanEverRender() && !FApp::IsUnattended();
	const bool bCanSample = !bNeedFocus || (FApp::HasFocus() && Client && Client->Viewport && Client->Viewport->HasFocus());
	if (!Input || !RiderContext || !bCanSample)
	{
		if (bSeenFocus) Events.Clear(true);
		RequireNeutral();
		return Commands;
	}
	bSeenFocus = true;
	Commands.bValid = true;
	Commands.SampleTimeSeconds = FPlatformTime::Seconds();

	float Drive = FMath::Clamp(Input->GetActionValue(ThrottleAction).Get<float>(), 0.f, 1.f);
	const float Space = FMath::Clamp(Input->GetActionValue(FrontBrakeAction).Get<float>(), 0.f, 1.f);
	const float Trigger = FMath::Clamp(Input->GetActionValue(FrontTriggerAction).Get<float>(), 0.f, 1.f);
	const float Front = FMath::Max(Space, Trigger);
	const float Rear = FMath::Clamp(Input->GetActionValue(RearBrakeAction).Get<float>(), 0.f, 1.f);
	const float Turn = FMath::Clamp(Input->GetActionValue(SteerAction).Get<float>(), -1.f, 1.f);
	const float Yaw = FMath::Clamp(Input->GetActionValue(LookYawAction).Get<float>(), -1.f, 1.f);
	const float Pitch = FMath::Clamp(Input->GetActionValue(LookPitchAction).Get<float>(), -1.f, 1.f);
	const bool bResetDown = Input->GetActionValue(ResetAction).Get<bool>();

	Commands.Clutch = FMath::Clamp(Input->GetActionValue(ClutchAction).Get<float>(), 0.f, 1.f);
	const auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
	const bool bCoupled = Bike && Bike->GetRide().UsesCoupled();
	const bool bForward = bCoupled && IsInputKeyDown(EKeys::U);
	const bool bBack = bCoupled && IsInputKeyDown(EKeys::J);
	Commands.RiderShift = float(bForward) - float(bBack);
	bRapidHeld = bCoupled && !HasUsbClutch() && IsInputKeyDown(EKeys::Z);
	if (Bike && Bike->GetRide().IsManual())
	{
		// Digital lever only. Calibrated hardware replaces this level below.
		const bool bHoldingX = IsInputKeyDown(EKeys::X);
		const float LeverDt = FMath::Clamp(DeltaSeconds, 0.f, 8.f / 120.f);
		ClutchHintSeconds = FMath::Max(0.f, ClutchHintSeconds - DeltaSeconds);
		bHoldRelease = !HasUsbClutch() && !Events.Awaiting() && bHoldingX && Commands.Clutch == 0.f && KeyPull > 0.f;
		if (Commands.Clutch > 0.f)
			KeyPull = FMath::Min(1.f, KeyPull + LeverDt / ClutchPullSeconds);
		else if (!bHoldingX)
		{
			const float ReleaseTime = bRapidHeld ? RapidReleaseSeconds : ClutchReleaseSeconds;
			KeyPull = FMath::Max(0.f, KeyPull - LeverDt / ReleaseTime);
		}
		Commands.Clutch = KeyPull;
		if (IsInputKeyDown(EKeys::T)) Drive = FMath::Max(Drive, .25f);
	}
	Throttle = Events.Awaiting() ? 0.f : FMath::FInterpConstantTo(Throttle, Drive, DeltaSeconds, ThrottleUnitsPerSecond);
	// Only the legacy ride uses a frame-based steering ramp. MT-07 assistance runs at 120 Hz.
	Steer = Bike && Bike->GetRide().IsMT07() ? Turn : FMath::FInterpConstantTo(Steer, Turn, DeltaSeconds, SteerUnitsPerSecond);
	Commands.bSteeringValid = true;
	Commands.Throttle = Throttle;
	Commands.FrontBrake = Front;
	Commands.RearBrake = Rear;
	Commands.Steer = Steer;
	Commands.LookYaw = Yaw;
	Commands.LookPitch = Pitch;
	Commands.bReset = bResetDown && !bResetHeld;
	bResetHeld = bResetDown;
	if (UsingUsb())
	{
		Rig->Poll();
		Commands.bValid = Rig->Apply(Commands, Events, KeyMask | PadMask, FPlatformTime::Seconds());
	}
	const bool bNeutral = Drive == 0 && Front == 0 && Rear == 0 && Turn == 0 && Yaw == 0 && Pitch == 0 &&
		!bForward && !bBack && !bRapidHeld &&
		!bResetDown && Commands.Clutch == 0 && Commands.Throttle == 0 && Commands.Steer == 0 &&
		Commands.FrontBrake == 0 && Commands.RearBrake == 0;
	FRiderCommands Accepted = Events.Accept(Commands, FPlatformTime::Seconds(), bNeutral);
	if (!Accepted.bValid)
	{
		// Keep fresh braking available during a drive lockout, without retaining a release tail.
		KeyFrontPressure = KeyRearPressure = 0.f;
	}
	else if (Bike && Bike->GetRide().UsesBalance())
	{
		const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 8.f / 120.f);
		const auto Ramp = [&](float Current, float Target)
		{
			const float Seconds = Target > Current ? BrakeApplySeconds : BrakeReleaseSeconds;
			return FMath::FInterpConstantTo(Current, Target, Dt, 1.f / Seconds);
		};
		const bool bLight = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
		const float KeyTarget = bLight ? TrailPressure : 1.f;
		if (UsingUsb() && Rig->Profile.Axes[3].Channel >= 0) KeyFrontPressure = 0.f;
		else
		{
			KeyFrontPressure = Ramp(KeyFrontPressure, Space * KeyTarget);
			Accepted.FrontBrake = FMath::Max(KeyFrontPressure, Trigger);
		}
		if (UsingUsb() && Rig->Profile.Axes[4].Channel >= 0) KeyRearPressure = 0.f;
		else
		{
			const float RearTarget = IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) ? 1.f : KeyTarget;
			KeyRearPressure = Ramp(KeyRearPressure, Rear * RearTarget);
			Accepted.RearBrake = KeyRearPressure;
		}
	}
	return Accepted;
}

bool ARiderController::UsingUsb() const { return Rig && Rig->bDrive; }
bool ARiderController::HasUsbClutch() const { return UsingUsb() && Rig->Profile.Axes[2].Channel >= 0; }
bool ARiderController::UsbLost() const { return UsingUsb() && !Rig->bLive; }

void ARiderController::TickControls()
{
	if (const auto* Bike = Cast<AMotorcyclePawn>(GetPawn()); Bike && Bike->IsCounty())
	{
		if (!Atlas) Atlas = MakeShared<FCountyMap>();
		if (!bMapOpen) Atlas->Track(*Bike);
	}
	if (bAutoOpen && Rig && !IsTuningOpen() && !IsGraphicsOpen())
	{
		bAutoOpen = false;
		OpenControls();
	}
	if (Controls || ((IsTuningOpen() || bMapOpen || IsGraphicsOpen()) && UsingUsb())) Rig->Poll();
}

void ARiderController::OpenControls()
{
	auto* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport || !Rig || Controls) return;
	Super::FlushPressedKeys();
	RequireNeutral();
	Controls = SNew(SRiderBench).Rig(Rig).Rider(this);
	Viewport->AddViewportWidgetContent(Controls.ToSharedRef(), 110);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Controls).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void ARiderController::CloseControls(bool bUseDevice)
{
	if (!Controls || !Rig) return;
	FString Error;
	if (bUseDevice && !Rig->CanUse(Error)) return;
	if (!bUseDevice && !Rig->bDemo)
	{
		Rig->Usb.Close();
		Rig->bLive = false;
	}
	Rig->bDrive = bUseDevice;
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	Super::FlushPressedKeys();
	RequireNeutral();
	Events.Clear(true);
	if (auto* Viewport = GetWorld()->GetGameViewport())
		Viewport->RemoveViewportWidgetContent(Controls.ToSharedRef());
	Controls.Reset();
}

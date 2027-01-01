#include "RiderController.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineBench.h"
#include "AssistedRide.h"
#include "County.h"
#include "CountyMap.h"
#include "FireTower.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/IInputInterface.h"
#include "Input/Events.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RideTuning.h"
#include "RiderRig.h"
#include "SCountyGraphics.h"
#include "SRiderBench.h"
#include "SRideTuning.h"
#include "UnrealClient.h"

namespace
{
	// F2/F5 use UI-only input, bypassing PlayerController::InputKey. Reserve the
	// emergency stop before a focused slider or text field can swallow it.
	class FRiderPanelSafety final : public IInputProcessor
	{
	public:
		explicit FRiderPanelSafety(ARiderController* Owner) : Rider(Owner) {}
		void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}
		bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			return Route(Event, Event.IsRepeat() ? IE_Repeat : IE_Pressed);
		}
		bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			return Route(Event, IE_Released);
		}
		bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Event) override
		{
			// Keep the neutral gate informed of releases even inside UI-only panels.
			auto* PC=Rider.Get();
			if (PC && (PC->IsTuningOpen() || PC->IsGraphicsOpen() || PC->IsBenchOpen()) && Event.GetKey().IsGamepadKey())
			{
				// Match the viewport's conversion from raw Slate to game axes.
				const float Value=Event.GetKey()==EKeys::Gamepad_RightY ? -Event.GetAnalogValue() : Event.GetAnalogValue();
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(Event.GetKey(),IE_Axis,Value,1,Event.GetInputDeviceId()));
			}
			return false;
		}
	private:
		TWeakObjectPtr<ARiderController> Rider;
		bool Route(const FKeyEvent& Event, EInputEvent Type)
		{
			auto* PC = Rider.Get();
			if (PC && PC->Experience && Type==IE_Released && Event.GetKey().IsGamepadKey() &&
				(PC->IsTuningOpen() || PC->IsGraphicsOpen() || PC->IsBenchOpen()))
				PC->Experience->ObserveBlockedPad(Event.GetKey(),false);
			if (!PC || !(PC->IsTuningOpen() || PC->IsGraphicsOpen()) || (!FApp::HasFocus() && !FApp::IsUnattended())) return false;
			const FKey Key = Event.GetKey();
			if (Key != EKeys::K && Key != EKeys::Gamepad_Special_Left && Key != EKeys::Gamepad_FaceButton_Right) return false;
			return PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Type,Type==IE_Released ? 0.f : 1.f,0,Event.GetInputDeviceId()));
		}
	};

	float ShapePad(float Value, float Dead, float Scale=1.f, float Curve=1.f)
	{
		if (!FMath::IsFinite(Value) || FMath::Abs(Value)<=Dead) return 0.f;
		const float Travel = (FMath::Abs(Value)-Dead)/(1.f-Dead);
		const float X=FMath::Pow(FMath::Min(1.f,Travel),Curve);
		// Change the initial gain without truncating the available lock.
		return FMath::Sign(Value)*Scale*X/(1.f+(Scale-1.f)*X);
	}
}

void ARiderController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
	if (!Bike || !IsLocalPlayerController()) return;
#if WITH_DEV_AUTOMATION_TESTS
	bOriginalFeedback=FParse::Param(FCommandLine::Get(),TEXT("OriginalRiderExperience"));
	if (FParse::Param(FCommandLine::Get(),TEXT("RiderHapticsTest"))) FRiderHaptics::Verify();
#endif
	if (!Rig) Rig = MakeShared<FRiderRig>();
	ResetRideButtons();
	Experience = MakeShared<FPlayerExperience>();
	Experience->Init(*this);
	bAutoOpen = FParse::Param(FCommandLine::Get(), TEXT("ControllerBench"));
#if WITH_DEV_AUTOMATION_TESTS
	if (GetWorld()->WorldType == EWorldType::Game && FNeutralBench::Requested()) return;
#endif

	FString Directory = FPaths::ProjectSavedDir() / TEXT("Tuning");
	const TCHAR* Args = FCommandLine::Get();
	if (Garage05::Test() || FParse::Param(Args, TEXT("TuningTest")) || FParse::Param(Args, TEXT("ManualTest")) || FParse::Param(Args,TEXT("CountyTest")))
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

void ARiderController::SendButtons()
{
	const uint8 Hardware = UsingUsb() ? Rig->MapButtons(Rig->Raw.Buttons) : 0;
	Events.Buttons(KeyMask | PadMask | Hardware, FPlatformTime::Seconds(), Garage05::On() && !UsingUsb() && ((KeyMask | PadMask) & 8));
}

bool ARiderController::IsMapOpen() const
{
	return Experience && Experience->Screen==FPlayerExperience::EScreen::Map;
}

void ARiderController::ReadPadButton(const FKey& Key, bool bDown)
{
	if (!Experience) return;
	if (Key==EKeys::Gamepad_Special_Left)
	{
		const bool bMap = bPadBack && !bDown && !bPadChord;
		bPadBack = bDown;
		bPadChord = false;
		if (bMap && Garage05::On())
		{
			// Resolve a tap on release so Back+B can never crank the engine.
			PadMask |= 4; SendButtons();
			PadMask &= ~4; SendButtons();
		}
		else if (bMap && Atlas) Experience->OpenMap();
		return;
	}

	// Choose the action on the press. Releasing Back first must not turn an
	// ignition press into a camera change or an engine stop into a downshift.
	const uint8 Chord = !Garage05::On() && Key==EKeys::Gamepad_FaceButton_Left ? 4 :
		Key==EKeys::Gamepad_FaceButton_Right ? 8 : 0;
	if (Chord && (bDown ? bPadBack : (PadMask & Chord)!=0))
	{
		if (bDown)
		{
			bPadChord = true;
			PadMask |= Chord;
		}
		else PadMask &= ~Chord;
		SendButtons();
		return;
	}
	if (Key==EKeys::Gamepad_DPad_Up) bPadForward = bDown;
	if (Key==EKeys::Gamepad_DPad_Down) bPadBackward = bDown;
	switch (Experience->Settings.Buttons.IndexOfByKey(Key))
	{
	case 0:
	case 1:
	{
		const uint8 Bit = Key==Experience->Settings.Buttons[0] ? 1 : 2;
		if (bDown) PadMask |= Bit;
		else PadMask &= ~Bit;
		SendButtons();
		break;
	}
	case 2: bPadBrake = bDown; break;
	case 3: bPadClutch = bDown; break;
	case 4:
		if (bDown)
			if (auto* Bike=Cast<AMotorcyclePawn>(GetPawn())) Bike->CycleView();
		break;
	case 5: if (bDown) bPadRecover = true; break;
	case 6: if (bDown) bHighBeam = !bHighBeam; break;
	case 7: bRearLook = bDown; break;
	default: break;
	}
}

bool ARiderController::InputKey(const FInputKeyEventArgs& Params)
{
	const FKey& Button = Params.Key;
	const bool bPad = Button.IsGamepadKey();
	const bool bPressed = Params.Event==IE_Pressed;
	const bool bReleased = Params.Event==IE_Released;
	const bool bPanel = IsGraphicsOpen() || IsTuningOpen();
	const bool bInactive = FApp::CanEverRender() && !FApp::IsUnattended() && !FApp::HasFocus();
	const bool bInitialPoll = bPad && ConnectionFrame==GFrameCounter && ConnectedDevices.Contains(Params.InputDevice);
	if (bInactive && Garage05::On() && Params.Event==IE_Axis) return true;
	if (bPad && Experience && Params.Event==IE_Axis)
	{
#if WITH_DEV_AUTOMATION_TESTS
		if (bReplayPadAxes && !Params.IsSimulatedInput())
		{
			if (Button==EKeys::Gamepad_LeftX && FMath::Abs(PadSteer)>.5f &&
				FMath::Abs(Params.AmountDepressed)<Experience->Settings.StickDead)
			{
				if (++ReplaySteerConflicts==1)
					UE_LOG(LogTemp,Display,TEXT("AtlasRelease isolated live device=%d raw=%.4f replay steer=%.3f"),
						Params.InputDevice.GetId(),Params.AmountDepressed,PadSteer);
			}
			return true;
		}
#endif
		// Keep levels through pauses to require release of held analog inputs.
		// Raw axes avoid stacking Enhanced Input dead zones with player preferences.
		const auto& Pref = Experience->Settings;
		const float V = Params.AmountDepressed;
		if (Button==EKeys::Gamepad_RightTriggerAxis) PadGas=FMath::Max(0.f,ShapePad(V,.05f));
		if (Button==EKeys::Gamepad_LeftTriggerAxis) PadFront=FMath::Max(0.f,ShapePad(V,.05f));
		if (Button==EKeys::Gamepad_LeftX) PadSteer=ShapePad(V,Pref.StickDead,Pref.Steering,Pref.Curve);
		if (Button==EKeys::Gamepad_RightX) PadYaw=ShapePad(V,Pref.LookDead,Pref.Look);
		// FSceneViewport::OnAnalogValueChanged negates physical right-stick Y.
		if (Button==EKeys::Gamepad_RightY) PadPitch=ShapePad(V,Pref.LookDead,Pref.Look)*(Pref.bInvert ? 1.f : -1.f);
		if (V!=0.f && Params.InputDevice.IsValid() && (PadGas || PadFront || PadSteer || PadYaw || PadPitch))
			PadDevice = Params.InputDevice;
		if (bInitialPoll || bInactive) bPadNeedsNeutral=true;
		if (Button==EKeys::Gamepad_LeftX || Button==EKeys::Gamepad_LeftY)
		{
			bool& Wait = Button==EKeys::Gamepad_LeftX ? bWaitStickX : bWaitStickY;
			if (bInitialPoll || bInactive) Wait=true;
			if (FMath::Abs(V)<.32f) Wait=false;
			if (Wait) return true; // don't navigate a menu with a pre-existing deflection
		}
	}
	// Keep sampling held axes above, but never queue menu or bike actions behind the cover.
	if (const auto* Bike=Cast<AMotorcyclePawn>(GetPawn()); Bike && Bike->IsLoadingCockpit())
	{
		if (bPad && Experience && (bPressed || bReleased)) Experience->ObserveBlockedPad(Button,bPressed);
		return true;
	}
	// XInput reports held buttons as fresh presses on connection. Record
	// their physical state for the release gate without dispatching actions.
	if (bPad && Experience && (bInitialPoll || bInactive) && (bPressed || bReleased))
	{
		if (bPressed && Params.InputDevice.IsValid()) PadDevice=Params.InputDevice;
		Experience->ObserveBlockedPad(Button,bPressed);
	}
	if (bInitialPoll) return true;
	if (!bInactive) bInactiveBack=false;
	if ((bPanel || bInactive) && (Button==EKeys::K || Button==EKeys::Gamepad_Special_Left || Button==EKeys::Gamepad_FaceButton_Right))
	{
		bool& Back=bInactive ? bInactiveBack : bPanelBack;
		if (Button==EKeys::Gamepad_Special_Left && (bPressed || bReleased)) Back=bPressed;
		if (bPressed && (Button==EKeys::K || (Back && Button==EKeys::Gamepad_FaceButton_Right)) &&
			!Controls && !(Experience && Experience->IsTitle()))
			Events.Buttons(8,FPlatformTime::Seconds());
		return true;
	}
	// Slate can keep polling Xbox controllers while another application is active.
	if (bInactive) return true;
	if (Experience && !Controls && !bPanel)
	{
		const bool bMoving = bPad && Params.Event==IE_Axis && FMath::Abs(Params.AmountDepressed)>.22f;
		if (bPressed || bMoving)
		{
			Experience->UsingPad(bPad);
			if (bPad && Params.InputDevice.IsValid()) PadDevice = Params.InputDevice;
		}
		if (Experience->Input(Params) || Experience->IsOpen()) return true;
		// A held keyboard key may send repeats after the menu consumed its press.
		if (Params.Event==IE_Repeat && !IsInputKeyDown(Button)) return true;
		if ((Atlas || Garage05::On()) && bPressed && Button==EKeys::M)
		{
			Experience->OpenMap();
			return true;
		}
	}
	if (bPad || Button==EKeys::L || Button==EKeys::Comma || Button==EKeys::Period)
	{
		if (bPanel || Controls || (!bPressed && !bReleased)) return true;
		if (bPressed)
		{
			if (PadHeld.Contains(Button)) return true;
			PadHeld.Add(Button);
		}
		else if (!PadHeld.Remove(Button)) return true;
		if (bPressed && Button==EKeys::L) bHighBeam=!bHighBeam;
		const int32 Direction = (Button==EKeys::Comma || Button==EKeys::Gamepad_DPad_Left) ? -1 :
			(Button==EKeys::Period || Button==EKeys::Gamepad_DPad_Right) ? 1 : 0;
		if (bPressed && Direction) TurnSignal = TurnSignal==Direction ? 0 : Direction;
		if (bPad) ReadPadButton(Button,bPressed);
		return true;
	}
	if (Params.Key == EKeys::F5 && County::Enhanced())
	{
		if (Params.Event == IE_Pressed) ToggleGraphics();
		return true;
	}
	if (IsGraphicsOpen()) return true;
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
		const int32 Bit = Key==EKeys::E ? 1 : Key==EKeys::Q ? 2 : Key==EKeys::I ? 4 : Key==EKeys::K ? 8 : 0;
		if (Bit)
		{
			if (bPressed) KeyMask |= Bit;
			else KeyMask &= ~Bit;
			SendButtons();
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
	StopFeedback();
	if (Experience) Experience->Shutdown();
	Experience.Reset();
	if (IsGraphicsOpen()) ToggleGraphics();
	Atlas.Reset();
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
	auto MapAxis = [this](const FName Name, FKey Positive, FKey Negative = EKeys::Invalid)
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
		return Action;
	};

	ThrottleAction = MapAxis(TEXT("Throttle"), EKeys::W);
	ClutchAction = MapAxis(TEXT("Clutch"), EKeys::C);
	FrontBrakeAction = MapAxis(TEXT("FrontBrake"), EKeys::SpaceBar);
	RearBrakeAction = MapAxis(TEXT("RearBrake"), EKeys::S);
	SteerAction = MapAxis(TEXT("Steer"), EKeys::D, EKeys::A);
	LookYawAction = MapAxis(TEXT("LookYaw"), EKeys::Right, EKeys::Left);
	LookPitchAction = MapAxis(TEXT("LookPitch"), EKeys::Up, EKeys::Down);
	ResetAction = MapAxis(TEXT("Reset"), EKeys::R);
	FModifyContextOptions Options;
	Options.bForceImmediately = true;
	Subsystem->AddMappingContext(RiderContext, 0, Options);

	if (FSlateApplication::IsInitialized())
	{
		PanelSafety = MakeShared<FRiderPanelSafety>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(PanelSafety);
	}
	IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddWeakLambda(this,
		[this](EInputDeviceConnectionState Connection, FPlatformUserId, FInputDeviceId Id)
		{
			if (Connection==EInputDeviceConnectionState::Connected && Id.IsValid()) HandlePadConnection(Id);
			if (Connection==EInputDeviceConnectionState::Disconnected && Id==PadDevice && Id.IsValid()) HandlePadLoss();
		});
}

void ARiderController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PanelSafety && FSlateApplication::IsInitialized())
		FSlateApplication::Get().UnregisterInputPreProcessor(PanelSafety);
	PanelSafety.Reset();
	if (Experience) Experience->Shutdown();
	Experience.Reset();
	StopFeedback();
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

bool ARiderController::SuspendForFocus()
{
	if (!Garage05::On() || UsingUsb()) return false;
	auto* Client=GetWorld()->GetGameViewport();
	bool Away=!FApp::IsUnattended() && FApp::CanEverRender() &&
		(!FApp::HasFocus() || !Client || !Client->Viewport || !Client->Viewport->HasFocus());
#if WITH_DEV_AUTOMATION_TESTS
	Away |= bGarageTestAway && Garage05::Test();
#endif
	if (Away && !bFocusPaused) FlushPressedKeys();
	bFocusPaused=Away;
	return Away;
}

void ARiderController::FlushPressedKeys()
{
	// Do not turn a synthetic Back release into a starter tap.
	if (Garage05::On()) bPadBack=false;
	Super::FlushPressedKeys();
	if (Experience) Experience->LostFocus();
	if (Garage05::On() && !UsingUsb() && Experience && !Experience->IsOpen() &&
		!IsTuningOpen() && !Controls && !IsGraphicsOpen())
	{
		StopFeedback();
		Events.DiscardFocusEdges();
		KeyMask=PadMask=0;
		PadHeld.Reset();
		PadGas=PadFront=PadSteer=PadYaw=PadPitch=0.f;
		bPadBrake=bPadClutch=bPadRecover=bPadForward=bPadBackward=false;
		bPadBack=bPadChord=bPanelBack=bRearLook=bResetHeld=false;
		bPadNeedsNeutral=Events.Awaiting();
		// Preserve actual clutch travel for the normal lever release ramp.
		const float Pull=Actuators.Pull;
		Actuators={};
		Actuators.Pull=Pull;
		ClutchHintSeconds=0.f;
		return;
	}
	if (bSeenFocus && (!Garage05::On() || UsingUsb()) && !IsTuningOpen() && !Controls && !IsGraphicsOpen()) Events.Clear(true);
	RequireNeutral();
}

void ARiderController::RequireNeutral()
{
	// Also covers focus flush, controller loss, map, pause and repositioning.
	StopFeedback();
	Events.Clear(false);
	KeyMask = PadMask = 0;
	// Gamepad buttons bypass Enhanced Input. Hand their release ownership
	// to the same gate as menu-consumed presses before clearing ride state.
	if (Experience)
		for (const FKey& Key : PadHeld)
			if (Key.IsGamepadKey()) Experience->ObserveBlockedPad(Key,true);
	PadHeld.Reset();
	bPadBack = bPadChord = bPanelBack = bRearLook = false;
	bPadBrake = bPadClutch = bPadRelease = bPadRecover = false;
	bPadForward = bPadBackward = false;
	bPadNeedsNeutral = true;
	bResetHeld = false;
	Actuators = {};
	ClutchHintSeconds = 0.f;
}

void ARiderController::ResetMenuInput()
{
	Super::FlushPressedKeys();
	RequireNeutral();
}

void ARiderController::ResetRideButtons()
{
	bHighBeam = bRearLook = false;
	TurnSignal = 0;
	LastGear = -1;
	ResetMenuInput();
}

void ARiderController::HandlePadConnection(FInputDeviceId Device)
{
	if (ConnectionFrame!=GFrameCounter) ConnectedDevices.Reset();
	ConnectionFrame=GFrameCounter;
	ConnectedDevices.Add(Device);
}

void ARiderController::HandlePadLoss()
{
	PadDevice = INPUTDEVICEID_NONE;
	bInactiveBack = false;
	bWaitStickX = bWaitStickY = false;
	PadGas = PadFront = PadSteer = PadYaw = PadPitch = 0.f;
	ResetMenuInput();
	Events.Clear(true);
	if (Experience) Experience->Disconnected();
}

void ARiderController::TickActor(float DeltaTime,ELevelTick TickType,FActorTickFunction& ThisTickFunction)
{
	Super::TickActor(DeltaTime,TickType,ThisTickFunction);
	if (Experience)
	{
		Experience->Tick(DeltaTime);
		TickFeedback(DeltaTime);
	}
}

void ARiderController::StopFeedback()
{
	RiderHaptics.Reset();
	EnginePhase = FeedbackPulse = 0.f;
	bWasBlocked = false;
	LastGear = -1;
	if (!MotorFeedback && !FineFeedback) return;
	for (auto* Handle : {&MotorFeedback,&FineFeedback})
		if (*Handle) *Handle=PlayDynamicForceFeedback(0.f,0.f,false,false,false,false,EDynamicForceFeedbackAction::Stop,*Handle);
	// Stopping an action only removes it from the next mix. Flush the platform
	// values now as a focus transition may also suspend the next game tick.
	if (ULocalPlayer* Local=GetLocalPlayer(); Local && FSlateApplication::IsInitialized())
		if (IInputInterface* Input=FSlateApplication::Get().GetInputInterface())
			Input->SetForceFeedbackChannelValues(Local->GetControllerId(),FForceFeedbackValues());
}

void ARiderController::TickFeedback(float Dt)
{
	const auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
	const bool bActive = Bike && Experience && Experience->IsPad() && !Experience->IsOpen() &&
		!IsGraphicsOpen() && !IsTuningOpen() && !IsBenchOpen() &&
		Experience->Settings.Vibration>0.f && FApp::HasFocus() &&
		FSlateApplication::IsInitialized() && FSlateApplication::Get().IsGamepadAttached();
	if (!bActive || (!bOriginalFeedback && (UsingUsb() || !PadDevice.IsValid() || bPadNeedsNeutral)))
	{
		StopFeedback();
		return;
	}
	const auto& Ride = Bike->GetRide();
	if (!bOriginalFeedback && Ride.UsesWheels())
	{
		const auto Values=RiderHaptics.Sample(Ride,Dt,Experience->Settings.Vibration);
		bForceFeedbackEnabled=true;
		// Reuse two short actions so a stopped mixer cannot sustain a pulse.
		MotorFeedback=PlayDynamicForceFeedback(Values.Large,.12f,true,false,false,false,EDynamicForceFeedbackAction::Start,MotorFeedback);
		FineFeedback=PlayDynamicForceFeedback(Values.Small,.12f,false,false,false,true,EDynamicForceFeedbackAction::Start,FineFeedback);
		return;
	}
	// Original single-amplitude mix retained for A/B and non-wheel rides.
	FeedbackPulse = FMath::Max(0.f,FeedbackPulse-Dt);
	if (LastGear>=0 && Ride.GetGear()!=LastGear) FeedbackPulse = .10f;
	if (LastGear>=0 && Ride.IsBlocked() && !bWasBlocked) FeedbackPulse = .16f;
	bWasBlocked = Ride.IsBlocked();
	LastGear = Ride.GetGear();
	// Presentation cues only. Use a slow RPM-dependent envelope to keep the
	// pulse discernible on consumer motors and sample suspension travel for bumps.
	const float Rpm = Ride.GetRpm();
	const float Rate = FMath::Clamp(Rpm/10000.f,0.f,1.f);
	EnginePhase = FMath::Fmod(EnginePhase+Dt*(3.f+6.f*Rate),1.f);
	const float Motor = Rpm>0.f ? .09f + .12f*Rate + .046f*FMath::Sin(2.f*PI*EnginePhase) : 0.f;
	float Road = 0.f;
	if (Ride.UsesWheels() && Ride.GetSpeedKmh()>4.f)
	{
		const auto& Wheels = Ride.Wheels();
		const float Slip = float(FMath::Max(FMath::Abs(Wheels.Rear.Slip),FMath::Abs(Wheels.Front.Slip)));
		const float Bump = float(FMath::Max(FMath::Abs(Wheels.Rear.TravelRate),FMath::Abs(Wheels.Front.TravelRate)));
		Road = FMath::Clamp(Slip-.12f,0.f,.55f) + FMath::Min(.28f,.7f*Bump);
	}
	const float Intensity = FMath::Min(1.f,FMath::Max(Motor+Road,FeedbackPulse*6.f))*Experience->Settings.Vibration;
	bForceFeedbackEnabled = true;
	MotorFeedback = PlayDynamicForceFeedback(Intensity,.12f,true,false,false,true,EDynamicForceFeedbackAction::Start,MotorFeedback);
}

FRiderCommands ARiderController::SampleCommands(float DeltaSeconds)
{
	FRiderCommands Commands;
	Commands.Sequence = ++SampleNumber;
	const auto* Input = Cast<UEnhancedPlayerInput>(PlayerInput);
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	const bool bNeedFocus = FApp::CanEverRender() && !FApp::IsUnattended();
	const bool bCanSample = !bNeedFocus || (FApp::HasFocus() && Client && Client->Viewport && Client->Viewport->HasFocus());
	if (Experience && Experience->IsOpen()) return Commands;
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
	// An axis held across a menu must return to neutral before it drives
	// anything, including a brake that would normally pass the inhibit gate.
	if (PadGas==0 && PadFront==0 && PadSteer==0 && PadYaw==0 && PadPitch==0) bPadNeedsNeutral=false;
	const float PadThrottle = bPadNeedsNeutral ? 0.f : PadGas;
	const float Space = FMath::Clamp(Input->GetActionValue(FrontBrakeAction).Get<float>(), 0.f, 1.f);
	const float Trigger = bPadNeedsNeutral ? 0.f : PadFront;
	const float Front = FMath::Max(Space, Trigger);
	const float Rear = bPadBrake ? 1.f : FMath::Clamp(Input->GetActionValue(RearBrakeAction).Get<float>(), 0.f, 1.f);
	auto Axis = [&](const UInputAction* Action, float Pad)
	{
		const float K = Input->GetActionValue(Action).Get<float>();
		return FMath::Clamp(K+(bPadNeedsNeutral ? 0.f : Pad),-1.f,1.f);
	};
	const float Turn = Axis(SteerAction,PadSteer);
	const float Yaw = Axis(LookYawAction,PadYaw);
	const float Pitch = Axis(LookPitchAction,PadPitch);
	const bool bResetDown = bPadRecover || Input->GetActionValue(ResetAction).Get<bool>();
	bPadRecover=false;

	Commands.Clutch = FMath::Clamp(Input->GetActionValue(ClutchAction).Get<float>(), 0.f, 1.f);
	if (bPadClutch || Commands.Clutch>0.f) bPadRelease = bPadClutch;
	if (bPadClutch) Commands.Clutch = 1.f;
	const auto* Bike = Cast<AMotorcyclePawn>(GetPawn());
	const bool bCoupled = Bike && Bike->GetRide().UsesCoupled();
	const bool bForward = bCoupled && (bPadForward || IsInputKeyDown(EKeys::U));
	const bool bBack = bCoupled && (bPadBackward || IsInputKeyDown(EKeys::J));
	Commands.RiderShift = float(bForward) - float(bBack);
	auto& A = Actuators;
	A.bManual = Bike && Bike->GetRide().IsManual();
	A.bBalance = Bike && Bike->GetRide().UsesBalance();
	A.bLegacy = Bike && !Bike->GetRide().IsMT07();
	A.bUsbThrottle = UsingUsb() && Rig->Profile.Axes[1].Channel>=0;
	A.bUsbClutch = HasUsbClutch();
	A.bUsbFront = UsingUsb() && Rig->Profile.Axes[3].Channel>=0;
	A.bUsbRear = UsingUsb() && Rig->Profile.Axes[4].Channel>=0;
	A.bRapid = bCoupled && !A.bUsbClutch && IsInputKeyDown(EKeys::Z);
	A.bHold = A.bManual && !A.bUsbClutch && IsInputKeyDown(EKeys::X) && Commands.Clutch==0.f;
	ClutchHintSeconds = FMath::Max(0.f, ClutchHintSeconds - DeltaSeconds);
	if (A.bManual && IsInputKeyDown(EKeys::T)) Drive = FMath::Max(Drive, .25f);

	const bool bLight = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	A.KeyThrottle = Drive;
	A.KeyFront = Space * (bLight ? TrailPressure : 1.f);
	A.KeyRear = Rear * (bLight && !bPadBrake ? TrailPressure : 1.f);
	A.Trigger = Trigger;
	A.ThrottleRate = ThrottleUnitsPerSecond;
	A.SteerRate = SteerUnitsPerSecond;
	A.ApplySeconds = BrakeApplySeconds;
	A.EaseSeconds = BrakeReleaseSeconds;
	A.PullSeconds = ClutchPullSeconds;
	A.ReleaseSeconds = bPadRelease && Experience ? Experience->Settings.Clutch : ClutchReleaseSeconds;
	Commands.bSteeringValid = true;
	Commands.Throttle = PadThrottle;
	Commands.FrontBrake = Front;
	Commands.RearBrake = Rear;
	Commands.Steer = Turn;
	Commands.LookYaw = Yaw;
	Commands.LookPitch = Pitch;
	Commands.bReset = bResetDown && !bResetHeld;
	bResetHeld = bResetDown;
	if (UsingUsb())
	{
		Rig->Poll();
		Commands.bValid = Rig->Apply(Commands, Events, KeyMask | PadMask, FPlatformTime::Seconds());
	}
	const bool bNeutral = !bPadNeedsNeutral && (!Experience || !Experience->WaitingForMapRelease()) &&
		Drive == 0 && Front == 0 && Rear == 0 && Turn == 0 && Yaw == 0 && Pitch == 0 &&
		!bForward && !bBack && !A.bRapid &&
		!bResetDown && Commands.Clutch == 0 && Commands.Throttle == 0 && Commands.Steer == 0 &&
		Commands.FrontBrake == 0 && Commands.RearBrake == 0;
	FRiderCommands Accepted = Events.Accept(Commands, FPlatformTime::Seconds(), bNeutral);
	// A fresh inhibited sample can still look around or recover a downed
	// bike. Invalid samples and the propulsion gate remain untouched.
	if (!Accepted.bValid && Accepted.Sequence==Commands.Sequence)
	{
		if (Bike && (Bike->GetRide().IsCrashed() || Bike->GetRide().IsAirborne() || Bike->GetRide().IsStranded()))
		{
			Accepted.bReset=Commands.bReset;
			Accepted.LookYaw=Commands.LookYaw;
			Accepted.LookPitch=Commands.LookPitch;
		}
	}
	#if WITH_DEV_AUTOMATION_TESTS
	if (bReplayPadAxes && Garage05::Test() && PadSteer!=0.f)
		UE_LOG(LogTemp,Display,TEXT("Garage fresh axes steer=%.3f accepted=%.3f gas=%.3f valid=%d gate=%d"),
			PadSteer,Accepted.Steer,Accepted.Throttle,int(Accepted.bValid),int(bPadNeedsNeutral));
#endif
	if (!Accepted.bValid) A.Reset();
	return Accepted;
}

bool ARiderController::UsingUsb() const { return Rig && Rig->bDrive; }
bool ARiderController::HasUsbClutch() const { return UsingUsb() && Rig->Profile.Axes[2].Channel >= 0; }
bool ARiderController::UsbLost() const { return UsingUsb() && !Rig->bLive; }

void ARiderController::TickControls()
{
	const bool bPlayerMenu = Experience && Experience->IsOpen();
	// Keeping the atlas absent also disables its discovery writes. Back remains
	// a modifier for the existing ignition and kill-switch chords.
	if (const auto* Bike = Cast<AMotorcyclePawn>(GetPawn()); Bike && Bike->IsCounty() && !FireTower::Enabled())
	{
		if (!Atlas) Atlas = MakeShared<FCountyMap>();
	}
	if (bAutoOpen && !bPlayerMenu && Rig && !IsTuningOpen() && !IsGraphicsOpen())
	{
		bAutoOpen = false;
		OpenControls();
	}
	if (Controls) Rig->Poll(); // F4 is a separate, stationary device preview.
	else if ((IsTuningOpen() || IsGraphicsOpen() || bPlayerMenu) && UsingUsb())
	{
		Rig->Poll();
		Rig->CheckStop(Events,KeyMask | PadMask,FPlatformTime::Seconds());
	}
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

#include "RiderController.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Misc/App.h"
#include "UnrealClient.h"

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
		RiderContext->MapKey(Action, Positive);
		if (Negative.IsValid())
		{
			// Pressing both direction keys cancels out.
			Action->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
			RiderContext->MapKey(Action, Negative).Modifiers.Add(NewObject<UInputModifierNegate>(RiderContext));
		}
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
	FrontBrakeAction = MapAxis(TEXT("FrontBrake"), EKeys::SpaceBar, EKeys::Gamepad_LeftTriggerAxis, .05f);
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
	RequireNeutral();
}

void ARiderController::RequireNeutral()
{
	bAwaitingNeutral = true;
	bResetHeld = false;
	Throttle = 0.f;
	Steer = 0.f;
}

FRiderCommands ARiderController::SampleCommands(float DeltaSeconds)
{
	FRiderCommands Commands;
	Commands.SampleTimeSeconds = GetWorld()->GetTimeSeconds();
	const auto* Input = Cast<UEnhancedPlayerInput>(PlayerInput);
	const UGameViewportClient* Client = GetWorld()->GetGameViewport();
	const bool bNeedFocus = FApp::CanEverRender() && !FApp::IsUnattended();
	const bool bCanSample = !bNeedFocus || (FApp::HasFocus() && Client && Client->Viewport && Client->Viewport->HasFocus());
	if (!Input || !RiderContext || !bCanSample)
	{
		RequireNeutral();
		return Commands;
	}

	const float Drive = FMath::Clamp(Input->GetActionValue(ThrottleAction).Get<float>(), 0.f, 1.f);
	const float Front = FMath::Clamp(Input->GetActionValue(FrontBrakeAction).Get<float>(), 0.f, 1.f);
	const float Rear = FMath::Clamp(Input->GetActionValue(RearBrakeAction).Get<float>(), 0.f, 1.f);
	const float Turn = FMath::Clamp(Input->GetActionValue(SteerAction).Get<float>(), -1.f, 1.f);
	const float Yaw = FMath::Clamp(Input->GetActionValue(LookYawAction).Get<float>(), -1.f, 1.f);
	const float Pitch = FMath::Clamp(Input->GetActionValue(LookPitchAction).Get<float>(), -1.f, 1.f);
	const bool bResetDown = Input->GetActionValue(ResetAction).Get<bool>();

	if (bAwaitingNeutral)
	{
		bAwaitingNeutral = Drive > 0.f || Front > 0.f || Rear > 0.f || Turn != 0.f || Yaw != 0.f || Pitch != 0.f || bResetDown;
		return Commands;
	}

	Throttle = FMath::FInterpConstantTo(Throttle, Drive, DeltaSeconds, ThrottleUnitsPerSecond);
	Steer = FMath::FInterpConstantTo(Steer, Turn, DeltaSeconds, SteerUnitsPerSecond);
	Commands.Throttle = Throttle;
	Commands.FrontBrake = Front;
	Commands.RearBrake = Rear;
	Commands.Steer = Steer;
	Commands.LookYaw = Yaw;
	Commands.LookPitch = Pitch;
	Commands.bReset = bResetDown && !bResetHeld;
	bResetHeld = bResetDown;
	return Commands;
}

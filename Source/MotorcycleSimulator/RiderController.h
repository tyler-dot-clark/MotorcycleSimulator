#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RiderActuators.h"
#include "RiderHaptics.h"
#include "RiderController.generated.h"

class UInputAction;
class UInputMappingContext;
class FRideTuning;
class SRideTuning;
class SRiderBench;
class SCountyGraphics;
class FPlayerExperience;
class IInputProcessor;
struct FRiderRig;
struct FCountyMap;

UCLASS()
class MOTORCYCLESIMULATOR_API ARiderController : public APlayerController
{
	GENERATED_BODY()

public:
	TSharedPtr<FPlayerExperience> Experience;
	bool bHighBeam = false, bRearLook = false;
	int32 TurnSignal = 0;
	void ResetRideButtons();
	bool SuspendForFocus();
#if WITH_DEV_AUTOMATION_TESTS
	bool bGarageTestAway=false;
#endif
	void ResetMenuInput();
	void HandlePadLoss();
	void HandlePadConnection(FInputDeviceId Device);
	virtual void TickActor(float DeltaTime, ELevelTick TickType, FActorTickFunction& ThisTickFunction) override;
	// Called once per pawn tick, after the controller has processed input.
	FRiderCommands SampleCommands(float DeltaSeconds);
	void RequireNeutral();
	bool IsAwaitingNeutral() const { return Events.Awaiting(); }
	FRiderBuffer Events;
	FRiderActuators Actuators;
	TSharedPtr<FRiderRig> Rig;
	bool IsBenchOpen() const { return Controls.IsValid(); }
	bool IsGraphicsOpen() const { return GraphicsPanel.IsValid(); }
	void ToggleGraphics();
	bool IsMapOpen() const;
	const FCountyMap* GetCountyMap() const { return Atlas.Get(); }
	FCountyMap* GetCountyMap() { return Atlas.Get(); }
	void CloseControls(bool bUseDevice);
	void TickControls();
	bool UsingUsb() const;
	bool UsbLost() const;
	bool HasUsbClutch() const;
	bool IsHoldingClutchRelease() const { return Actuators.bHold && Actuators.Pull>0.f; }
	bool IsRapidReleaseHeld() const { return Actuators.bRapid; }
	bool ShowClutchHint() const { return ClutchHintSeconds > 0.f; }
	virtual void FlushPressedKeys() override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	bool IsTuningOpen() const { return Panel.IsValid(); }
	bool ShowTelemetry() const { return bTelemetry || IsTuningOpen(); }
	bool HidePanels() const { return bHidePanels && !ShowTelemetry(); }
	TSharedPtr<FRideTuning> GetTuning() const { return Tuning; }
#if WITH_DEV_AUTOMATION_TESTS
	TSharedPtr<SRideTuning> GetTuningPanel() const { return Panel; }
	TSharedPtr<SRiderBench> GetControls() const { return Controls; }
	TSharedPtr<SCountyGraphics> GetGraphicsPanel() const { return GraphicsPanel; }
	// The atlas input replay owns analog samples while active. Keep live
	// controller drift from supplying a false release between injected polls.
	bool bReplayPadAxes = false;
	int32 ReplaySteerConflicts = 0;
#endif
	void CloseTuning();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend class FRideTuning;
	void OpenTuning();
	void FinishTuning();
	void OpenControls();
	TSharedPtr<SRiderBench> Controls;
	TSharedPtr<SCountyGraphics> GraphicsPanel;
	uint64 SampleNumber = 0;
	uint8 KeyMask = 0;
	uint8 PadMask = 0;
	void ReadPadButton(const FKey& Key, bool bDown);
	void SendButtons();
	void TickFeedback(float Dt);
	void StopFeedback();
	TSharedPtr<IInputProcessor> PanelSafety;
	FInputDeviceId PadDevice = INPUTDEVICEID_NONE;
	uint64 ConnectionFrame = 0;
	TSet<FInputDeviceId> ConnectedDevices;
	bool bWaitStickX = false, bWaitStickY = false;
	TSet<FKey> PadHeld;
	bool bPadBack = false, bPadChord = false, bPanelBack = false;
	bool bInactiveBack = false;
	bool bPadBrake = false, bPadClutch = false, bPadRelease = false, bPadRecover = false;
	bool bPadForward = false, bPadBackward = false;
	bool bPadNeedsNeutral = false;
	float PadGas = 0.f, PadFront = 0.f, PadSteer = 0.f, PadYaw = 0.f, PadPitch = 0.f;
	FDynamicForceFeedbackHandle MotorFeedback = 0;
	FDynamicForceFeedbackHandle FineFeedback = 0;
	FRiderHaptics RiderHaptics;
	bool bOriginalFeedback = false;
	float FeedbackPulse = 0.f, EnginePhase = 0.f;
	bool bWasBlocked = false;
	int32 LastGear = -1;
	bool bSeenFocus = false, bFocusPaused = false;
	bool bAutoOpen = false;
	TSharedPtr<FRideTuning> Tuning;
	TSharedPtr<SRideTuning> Panel;
	bool bTelemetry = false;
	bool bHidePanels = false;
	TSharedPtr<FCountyMap> Atlas;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.5", ClampMax="30"))
	float ThrottleUnitsPerSecond = 9.f;

	// Digital lever only. The minimum exceeds a single capped frame.
	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.07", ClampMax="1", Units="s"))
	float ClutchPullSeconds = .075f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.08", ClampMax="4"))
	float ClutchReleaseSeconds = 1.2f;
	float ClutchHintSeconds = 0.f;

	// Full-stroke digital brake times. Each end keeps its own pressure.
	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.1", ClampMax="1.5", Units="s"))
	float BrakeApplySeconds = .45f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.08", ClampMax="1.5", Units="s"))
	float BrakeReleaseSeconds = .40f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.05", ClampMax="0.6"))
	float TrailPressure = .25f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.5", ClampMax="30"))
	float SteerUnitsPerSecond = 10.f;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> RiderContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ClutchAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FrontBrakeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RearBrakeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SteerAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookYawAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookPitchAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ResetAction;

	bool bResetHeld = false;
};

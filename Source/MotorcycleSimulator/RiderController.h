#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RiderCommands.h"
#include "RiderController.generated.h"

class UInputAction;
class UInputMappingContext;
class FRideTuning;
class SRideTuning;
class SRiderBench;
class SCountyGraphics;
struct FRiderRig;
struct FCountyMap;

UCLASS()
class MOTORCYCLESIMULATOR_API ARiderController : public APlayerController
{
	GENERATED_BODY()

public:
	// Called once per pawn tick, after the controller has processed input.
	FRiderCommands SampleCommands(float DeltaSeconds);
	void RequireNeutral();
	bool IsAwaitingNeutral() const { return Events.Awaiting(); }
	FRiderBuffer Events;
	TSharedPtr<FRiderRig> Rig;
	bool IsBenchOpen() const { return Controls.IsValid(); }
	bool IsGraphicsOpen() const { return GraphicsPanel.IsValid(); }
	void ToggleGraphics();
	bool IsMapOpen() const { return bMapOpen; }
	bool MapNeedsStop() const { return FPlatformTime::Seconds() < MapWarningUntil; }
	const FCountyMap* GetCountyMap() const { return Atlas.Get(); }
	void CloseControls(bool bUseDevice);
	void TickControls();
	bool UsingUsb() const;
	bool UsbLost() const;
	bool HasUsbClutch() const;
	bool IsHoldingClutchRelease() const { return bHoldRelease; }
	bool IsRapidReleaseHeld() const { return bRapidHeld; }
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
	bool bSeenFocus = false;
	bool bAutoOpen = false;
	TSharedPtr<FRideTuning> Tuning;
	TSharedPtr<SRideTuning> Panel;
	bool bTelemetry = false;
	bool bHidePanels = false;
	bool bMapOpen = false;
	double MapWarningUntil = 0.;
	TSharedPtr<FCountyMap> Atlas;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.5", ClampMax="30"))
	float ThrottleUnitsPerSecond = 9.f;

	// Digital lever only. The minimum exceeds a single capped frame.
	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.07", ClampMax="1", Units="s"))
	float ClutchPullSeconds = .075f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.08", ClampMax="4"))
	float ClutchReleaseSeconds = 1.2f;
	static constexpr float RapidReleaseSeconds = .08f;
	float KeyPull = 0.f;
	bool bHoldRelease = false;
	bool bRapidHeld = false;
	float ClutchHintSeconds = 0.f;

	// Full-stroke digital brake times. Each end keeps its own pressure.
	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.1", ClampMax="1.5", Units="s"))
	float BrakeApplySeconds = .45f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.08", ClampMax="1.5", Units="s"))
	float BrakeReleaseSeconds = .40f;

	UPROPERTY(EditDefaultsOnly, Category="Rider|Input", meta=(ClampMin="0.05", ClampMax="0.6"))
	float TrailPressure = .25f;
	float KeyFrontPressure = 0.f;
	float KeyRearPressure = 0.f;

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
	TObjectPtr<UInputAction> FrontTriggerAction;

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

	float Throttle = 0.f;
	float Steer = 0.f;
	bool bResetHeld = false;
};

#pragma once

#include "CoreMinimal.h"

// Raw samples and endpoints use the device's [0,1] range. Channel -1 disables this input.
struct FRiderAxis
{
	int32 Channel = -1;
	float Low = 0.f;
	float Center = .5f;
	float High = 1.f;
	float DeadZone = .02f;
	bool bInvert = false;
	float FilterMs = 0.f; // Input filter time constant, 0–100 ms. Zero bypasses smoothing.

	bool Valid(bool bSteer) const;
	float Normalize(float Raw, bool bSteer) const;
};

// Calibration belongs to a particular input device, independent of the bike and riding assists.
struct FRiderProfile
{
	FString DeviceId;
	FRiderAxis Axes[5]; // Steering, throttle, clutch, front brake, rear brake.
	int32 Buttons[4] = {-1, -1, -1, -1}; // Shift up, shift down, starter, kill. -1 disables.
	float SteeringDegrees = 25.f; // Angle at each end of the calibrated range.

	bool Valid(FString& Error) const;
	bool Save(const FString& Directory, const FString& Name, FString& Error) const;
	bool Load(const FString& Directory, const FString& Name, FString& Error);
	static TArray<FString> List(const FString& Directory);
};

#if WITH_DEV_AUTOMATION_TESTS
bool VerifyRiderCalibration();
#endif

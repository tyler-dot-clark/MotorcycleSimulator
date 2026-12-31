#pragma once
#include "CoreMinimal.h"
#include "FlintMix.h"
#include "InputCoreTypes.h"

// Consumer controls, mix and appearance. Rig calibration stays in F4.
struct FPlayerPreferences
{
	float Steering=1.f, Curve=1.f, StickDead=.14f, LookDead=.15f, Look=1.f, Clutch=1.2f, Vibration=.35f;
	bool bInvert=false;
	bool bIceFluo=false;
	float Master=1.f, Motor=1.f, Interface=.6f, Environment=.6f, Music=.30f;
	FlintMix::FLevels EnvironmentMix=FlintMix::Defaults();
	TArray<FKey> Buttons={EKeys::Gamepad_RightShoulder,EKeys::Gamepad_FaceButton_Right,
		EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_FaceButton_Left,
		EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_RightThumbstick};
	void ResetControls();
	bool Load();
	bool Save() const;
	bool operator==(const FPlayerPreferences&) const = default;
};

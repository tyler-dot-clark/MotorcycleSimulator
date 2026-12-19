#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class ARiderController;
class AHUD;
class UCanvas;

namespace RideMenuUI
{
	const TCHAR* Button(FKey Key);
	int32 EnvironmentMixRow();
	int32 EngineMixRow();
}

enum class ERideChoice : uint8 { None, Resume, Map, Recover, Home, Title, Exit };

// Player-facing menu state. The controller owns input capture and the ride owns pause.
struct FRideMenu
{
	void Reset();
	ERideChoice Key(ARiderController& PC, FKey Key);
	void Draw(ARiderController& PC, AHUD& HUD, UCanvas& Canvas, bool bPad, bool bLost);
	bool IsBinding() const { return bBinding; }
	int32 GetSelection() const { return Selected; }
	int32 PreviewRow() const;
	void StopPreview() { bPreview=false; }

private:
	friend class FPlayerExperience;
	enum class EPage : uint8 { Main, Bike, Controls, Graphics, Audio, Layout, EngineMix, EnvironmentMix };
	enum class EPrompt : uint8 { None, Home, Title, Exit, Restore, Swap, RestoreMix, RestoreEnvironment };
	EPage Page=EPage::Main;
	EPrompt Prompt=EPrompt::None;
	int32 Selected=0;
	int32 SwapIndex=INDEX_NONE;
	bool bBinding=false;
	bool bConfirm=false;
	bool bPreview=false;
	FString Error;
	double Changed=0.;
	FVector2D LastMouse=FVector2D(-1,-1);
	float Scale=1.f, Left=0.f, Top=0.f;

	int32 Count() const;
	bool CanAdjust(int32 Row) const;
	int32 Hit(FVector2D Mouse) const;
	void Adjust(ARiderController& PC, int32 Direction);
	ERideChoice Select(ARiderController& PC);
};

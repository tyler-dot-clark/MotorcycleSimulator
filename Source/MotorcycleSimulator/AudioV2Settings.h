#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR
// Game-thread state for the private listening preview. The mixer consumes a
// snapshot, never this storage. Gains are linear with unity at 100%.
struct FAudioV2Settings
{
	float Exhaust=1.f, Intake=1.f, Mechanical=1.f, Overrun=1.f, Events=1.f, Recordings=1.f;
	bool bEnabled=true;

	static bool IsPreview();
	static const FAudioV2Settings& Get();
	bool Save() const;
	bool operator==(const FAudioV2Settings&) const = default;
};

namespace AudioV2Menu
{
	struct FChannel
	{
		const TCHAR* Key;
		const TCHAR* Label;
		const TCHAR* Help;
		float FAudioV2Settings::* Member;
	};
	inline constexpr FChannel Channels[]={
		{TEXT("exhaust"),TEXT("Exhaust depth"),TEXT("Shape the low exhaust pulse."),&FAudioV2Settings::Exhaust},
		{TEXT("intake"),TEXT("Intake growl"),TEXT("Set the growl as the throttle opens."),&FAudioV2Settings::Intake},
		{TEXT("mechanical"),TEXT("Mechanical detail"),TEXT("Adjust the higher engine harmonics."),&FAudioV2Settings::Mechanical},
		{TEXT("overrun"),TEXT("Engine braking"),TEXT("Adjust the engine tone when you roll off in gear."),&FAudioV2Settings::Overrun},
		{TEXT("events"),TEXT("Mechanical events"),TEXT("Set the level of brief mechanical sounds."),&FAudioV2Settings::Events},
		{TEXT("recordings"),TEXT("Recording blend"),TEXT("Adjust the recorded layer where available."),&FAudioV2Settings::Recordings}
	};
	inline constexpr int32 ResetRow=UE_ARRAY_COUNT(Channels)+1;
}
#endif

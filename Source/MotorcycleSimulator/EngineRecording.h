#pragma once

#include "CoreMinimal.h"

struct FManualState;
enum class EVoicePhase : uint8 { Stopped, Cranking, Running, Killed, Paused };

namespace EngineVoice
{
	EVoicePhase PhaseOf(const FManualState& Shaft);

	// Immutable 48 kHz source, owned by the shared feed. Read only before playback.
	struct FRecording
	{
		TArray<int16> PCM;
		bool Load();
		float Read(double Index, int32 End, int32 Next) const;
	};

	struct FPlayback
	{
		EVoicePhase Phase = EVoicePhase::Stopped;
		double Time = 0., IdleIndex = 0.;
		float IdleWeight = 0.f, From = 0.f, Last = 0.f;
		bool bCaught = false, bStopping = false;

		void Select(EVoicePhase NewPhase);
		bool HasSound() const;
		float Mix(const FRecording& Recording, float Dry, float Rpm, float Throttle, float Rate);
	};
}

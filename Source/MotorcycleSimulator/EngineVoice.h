#pragma once

#include "CoreMinimal.h"
#include "EngineRecording.h"
#include "Components/ActorComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "EngineVoice.generated.h"

class UAudioComponent;

// Per-bike procedural source. The audio generator retains only the shared controls.
UCLASS(Transient)
class UEnginePulseWave final : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	TSharedPtr<struct FEngineVoiceFeed, ESPMode::ThreadSafe> Feed;
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;
	virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override;
};

UCLASS()
class UEngineVoice final : public UActorComponent
{
	GENERATED_BODY()

public:
	// Rpm from the last completed step, throttle and volume 0..1, load -1 (overrun) to +1.
	void UpdateVoice(float Rpm, float Throttle, float Load, EVoicePhase Phase, float Volume,
		bool bCut = false, uint32 CutSerial = 0, int32 Gear = 0, float Clutch = 0.f, float RoadMps = 0.f,
		uint32 ResetCount = 0, float IntakeDistress = 0.f);
	// Interactive map/pause only. Reuse the completed ride snapshot without
	// advancing physics. A real kill still invalidates that snapshot.
	void HoldForMenu(EVoicePhase ShaftPhase, float Volume, uint32 ResetCount);
	int32 RenderCount() const;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UEnginePulseWave> Wave;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Player;
};

#if WITH_DEV_AUTOMATION_TESTS
bool VerifyEngineVoice();
bool VerifyCrashEngineVoice();
#endif

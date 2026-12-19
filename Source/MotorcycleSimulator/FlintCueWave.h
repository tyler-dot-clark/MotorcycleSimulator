#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "FlintCueWave.generated.h"

// One local, non-spatial source. Baked cues stay independent of the score.
UCLASS(Transient)
class UFlintCueWave final : public USoundWaveProcedural
{
	GENERATED_BODY()
public:
	TSharedPtr<struct FFlintCueFeed,ESPMode::ThreadSafe> Feed;
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;
	virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override;
};

#if WITH_DEV_AUTOMATION_TESTS
bool VerifyFlintCues();
#endif

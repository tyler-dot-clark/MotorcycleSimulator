#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "FlintMenuWave.generated.h"

// One stereo UI voice per local player. The generator owns no UObject references.
UCLASS(Transient)
class UFlintMenuWave final : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	TSharedPtr<struct FFlintMusicFeed,ESPMode::ThreadSafe> Feed;
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;
	virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override;
};

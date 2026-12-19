#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "FlintMix.h"
#include "FlintEnvironment.generated.h"

class AMotorcyclePawn;

UCLASS(Transient)
class UFlintEnvironmentWave final : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	TSharedPtr<struct FFlintEnvironmentFeed,ESPMode::ThreadSafe> Feed;
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
	virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override;
};

class FFlintEnvironment
{
public:
	FFlintEnvironment();
	~FFlintEnvironment();
	void Update(AMotorcyclePawn& Bike,float Volume,bool bAudible,bool bHardMute,
		const FlintMix::FLevels& Levels,int32 PreviewRow);
private:
	TUniquePtr<struct FFlintEnvironmentSession> Session;
};

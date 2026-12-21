#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "FlintMix.h"
#include "FlintEnvironment.generated.h"

class AMotorcyclePawn;

#if WITH_DEV_AUTOMATION_TESTS
namespace FlintEnvironment
{
	// Game thread, sound review only. Negative clears the override.
	void SetReviewTuck(float Tuck);
	void SetReviewCall(int32 Call);
	void ReadNightReview(uint32& Transitions,uint32& Finished);
	bool SaveCricketComparison();
}
#endif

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

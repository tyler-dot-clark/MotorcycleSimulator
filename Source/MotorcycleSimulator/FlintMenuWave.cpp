#include "FlintMenuWave.h"

#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "MenuMusicPlayer.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "Sound/SoundGenerator.h"
#include "UObject/StrongObjectPtr.h"
#include <atomic>

struct FFlintMusicFeed
{
	// Written once before playback. Only the command changes afterwards.
	TArray<int16> Samples;
	std::atomic<uint32> Command{0};
};

namespace FlintScore
{
	using FBus=TSharedPtr<FFlintMusicFeed,ESPMode::ThreadSafe>;

	// This personal file format is intentionally narrow, as in EngineRecording.
	// The only supported input is the canonical WAV shipped with this patch.
	static FBus LoadLoop(const FString& File)
	{
		constexpr int32 Bytes=192*48000*2*2;
		TArray<uint8> Data;
		if (IFileManager::Get().FileSize(*File)!=Bytes+44 ||
			!FFileHelper::LoadFileToArray(Data,*File) || Data.Num()!=Bytes+44) return nullptr;
		const uint8* P=Data.GetData();
		auto Word=[P](int32 Offset)
		{
			uint32 V=0;
			FMemory::Memcpy(&V,P+Offset,4);
			return V;
		};
		if (FMemory::Memcmp(P,"RIFF",4) || Word(4)!=Bytes+36 ||
			FMemory::Memcmp(P+8,"WAVEfmt ",8) || Word(16)!=16 ||
			Word(20)!=0x00020001 || Word(24)!=48000 || Word(28)!=192000 ||
			Word(32)!=0x00100004 || FMemory::Memcmp(P+36,"data",4) || Word(40)!=Bytes)
			return nullptr;
		FBus Result=MakeShared<FFlintMusicFeed,ESPMode::ThreadSafe>();
		Result->Samples.SetNumUninitialized(Bytes/2);
		FMemory::Memcpy(Result->Samples.GetData(),P+44,Bytes);
		return Result;
	}

	class FGenerator final : public ISoundGenerator
	{
		FBus Bus;
		FPlayer Player;
	public:
		FGenerator(FBus InBus,int32 SampleRate) : Bus(MoveTemp(InBus)),Player(SampleRate) {}
		virtual int32 GetNumChannels() const override { return 2; }
		virtual int32 OnGenerateAudio(float* Out, int32 Count) override
		{
			const uint32 Cmd=Bus->Command.load(std::memory_order_relaxed);
			Player.Set(static_cast<EScene>(Cmd & 3u),static_cast<float>(Cmd>>3)/10000.f,(Cmd&4u)!=0);
			Player.Render(Bus->Samples.GetData(),Bus->Samples.Num()/2,Out,Count);
			return Count;
		}
	};
}

ISoundGeneratorPtr UFlintMenuWave::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	if (!Feed) return nullptr;
	return MakeShared<FlintScore::FGenerator,ESPMode::ThreadSafe>(Feed,InParams.SampleRate);
}

Audio::EAudioMixerStreamDataFormat::Type UFlintMenuWave::GetGeneratedPCMDataFormat() const
{
	return Audio::EAudioMixerStreamDataFormat::Float;
}

struct FFlintMenuSession
{
	FlintScore::FBus Bus;
	TFuture<FlintScore::FBus> Pending;
	TStrongObjectPtr<UAudioComponent> Voice;
	bool bUnavailable=false, bPreviewDucked=false;

	FFlintMenuSession()
	{
		const FString File=FPaths::ProjectSavedDir()/TEXT("MenuMusic/FlintCounty-Menu.wav");
		Pending=Async(EAsyncExecution::ThreadPool,[File]{ return FlintScore::LoadLoop(File); });
	}

	~FFlintMenuSession()
	{
		if (IsValid(Voice.Get())) Voice->Stop();
	}

	void Update(ARiderController* Owner,FlintScore::EScene Scene,float Volume)
	{
		if (bUnavailable) return;
		if (!Bus)
		{
			if (!Pending.IsReady()) return;
			Bus=Pending.Get();
			if (!Bus)
			{
				bUnavailable=true;
				UE_LOG(LogTemp,Display,TEXT("FlintMenuMusic loaded=0 (optional personal loop absent or invalid)"));
				return;
			}
		}
		const uint32 Gain=static_cast<uint32>(FMath::RoundToInt(FMath::Clamp(Volume,0.f,1.f)*10000.f));
		Bus->Command.store((Gain<<3)|(bPreviewDucked ? 4u : 0u)|static_cast<uint32>(Scene),std::memory_order_relaxed);
		if (IsValid(Voice.Get()) || Scene==FlintScore::EScene::Ride || !Gain) return;
		auto* Sound=NewObject<UFlintMenuWave>(Owner);
		Sound->Feed=Bus;
		Sound->NumChannels=2;
		Sound->SetSampleRate(48000);
		Sound->Duration=INDEFINITELY_LOOPING_DURATION;
		Sound->bLooping=true;
		Sound->bCanProcessAsync=true;
		Sound->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
		if (auto* Component=UGameplayStatics::CreateSound2D(Owner,Sound))
		{
			Voice.Reset(Component);
			Component->bIsUISound=true;
			Component->Play();
			UE_LOG(LogTemp,Display,TEXT("FlintMenuMusic loaded=1 channels=2 frames=%d"),Bus->Samples.Num()/2);
		}
		else bUnavailable=true;
	}
};

void FPlayerExperience::UpdateMenuMusic()
{
	if (!bEnabled || !PC || !GEngine || !GEngine->UseSound() || !PC->GetWorld() || !PC->GetWorld()->AllowAudioPlayback()) return;
	if (!MenuMusic)
	{
		if (Screen==EScreen::Ride || FParse::Param(FCommandLine::Get(),TEXT("NoMenuMusic"))) return;
		MenuMusic=MakeShared<FFlintMenuSession>();
	}
	if (Screen==EScreen::Title && !bReady) return;
	FlintScore::EScene Next=FlintScore::EScene::Ride;
	if (Screen==EScreen::Title || bTitlePanel) Next=FlintScore::EScene::Title;
	else if (Screen==EScreen::Pause) Next=FlintScore::EScene::Pause;
	else if (!WorldAudible()) Next=FlintScore::EScene::Map;
	// Keep the cursor moving during auditions. When Start resumes directly
	// from a preview, leave the score down through the entire ride release.
	if (Next!=FlintScore::EScene::Ride) MenuMusic->bPreviewDucked=EnvironmentPreviewRow()!=INDEX_NONE;
	MenuMusic->Update(PC,Next,Settings.Master*Settings.Music);
}

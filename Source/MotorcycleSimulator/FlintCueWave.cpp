#include "FlintCueWave.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "Sound/SoundGenerator.h"
#include "UObject/StrongObjectPtr.h"
#include <atomic>

struct FFlintCueFeed
{
	using C=FlintAtlasCues::ECue;
	static constexpr int32 Count=int32(C::Resume)+1;
	TArray<float> Sounds[Count];
	std::atomic<float> Volume{0.f};

	// Bounded SPSC. Only the game thread posts, only the generator consumes.
	static constexpr uint32 Capacity=32;
	C Pending[Capacity];
	std::atomic<uint32> Read{0},Write{0};

	FFlintCueFeed()
	{
		for (int32 I=0;I<Count;++I)
		{
			auto& Buffer=Sounds[I];
			Buffer.SetNumUninitialized(FlintAtlasCues::Frames(C(I)));
			FlintAtlasCues::Bake(C(I),Buffer.GetData(),Buffer.Num());
		}
	}

	void Post(C Sound)
	{
		const uint32 Head=Write.load(std::memory_order_relaxed);
		if (Head-Read.load(std::memory_order_acquire)>=Capacity) return;
		Pending[Head%Capacity]=Sound;
		Write.store(Head+1,std::memory_order_release);
	}
};

namespace FlintCues
{
	using C=FlintAtlasCues::ECue;
	using FFeed=TSharedPtr<FFlintCueFeed,ESPMode::ThreadSafe>;

	struct FVoice
	{
		const TArray<float>* Clip=nullptr;
		double Cursor=0.;
		float Trim=0.f;
	};

	class FGenerator final : public ISoundGenerator
	{
		FFeed Feed;
		FVoice Voices[6];
		const int32 Rate;
		const double Stride;
		int32 QuietFrames=0,Ramp=0;
		float Gain,Target;

		void Trigger(C Sound)
		{
			const bool Light=Sound==C::Step || Sound==C::Focus || Sound==C::Recenter;
			if (Light && QuietFrames>0) return;
			// Reserve two slots for transitions. Let older tails finish naturally.
			const auto* Clip=&Feed->Sounds[int32(Sound)];
			int32 Active=0;
			for (const auto& Voice:Voices)
			{
				if (Voice.Clip==Clip && Voice.Cursor<.032*FlintAtlasCues::SampleRate) return;
				if (Voice.Clip) ++Active;
			}
			if (Light && Active>=4) return;
			const int32 Limit=UE_ARRAY_COUNT(Voices);
			for (int32 I=0;I<Limit;++I)
			{
				if (Voices[I].Clip) continue;
				const float Headroom=Active<2 ? 1.f : 2.f/float(Active+1);
				Voices[I]={Clip,0.,Headroom*(Light ? .64f : .80f)};
				if (Light) QuietFrames=Rate/20;
				break;
			}
		}
	public:
		FGenerator(FFeed In,int32 SampleRate)
			: Feed(MoveTemp(In)),Rate(SampleRate>=8000 ? SampleRate : 48000),
			  Stride(double(FlintAtlasCues::SampleRate)/Rate),
			  Gain(Feed->Volume.load(std::memory_order_relaxed)),Target(Gain) {}

		virtual int32 GetNumChannels() const override { return 1; }
		virtual int32 OnGenerateAudio(float* Out,int32 Count) override
		{
			const uint32 End=Feed->Write.load(std::memory_order_acquire);
			uint32 At=Feed->Read.load(std::memory_order_relaxed);
			while (At!=End) Trigger(Feed->Pending[(At++)%FFlintCueFeed::Capacity]);
			Feed->Read.store(At,std::memory_order_release);
			const float Next=Feed->Volume.load(std::memory_order_relaxed);
			if (Next!=Target) { Target=Next; Ramp=Rate/100; }
			QuietFrames=FMath::Max(0,QuietFrames-Count);
			FMemory::Memzero(Out,sizeof(float)*Count);
			for (auto& Voice:Voices)
			{
				if (!Voice.Clip) continue;
				const float* Data=Voice.Clip->GetData();
				const int32 Last=Voice.Clip->Num()-1;
				for (int32 I=0;I<Count;++I)
				{
					const int32 A=int32(Voice.Cursor);
					if (A>=Last) { Voice.Clip=nullptr; break; }
					Out[I]+=Voice.Trim*FMath::Lerp(Data[A],Data[A+1],float(Voice.Cursor-A));
					Voice.Cursor+=Stride;
				}
			}
			for (int32 I=0;I<Count;++I)
			{
				if (Ramp>0)
				{
					Gain+=(Target-Gain)/Ramp;
					if (--Ramp==0) Gain=Target;
				}
				Out[I]*=Gain;
			}
			return Count;
		}
	};
}

ISoundGeneratorPtr UFlintCueWave::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	if (!Feed) return nullptr;
	return MakeShared<FlintCues::FGenerator,ESPMode::ThreadSafe>(Feed,InParams.SampleRate);
}

Audio::EAudioMixerStreamDataFormat::Type UFlintCueWave::GetGeneratedPCMDataFormat() const
{
	return Audio::EAudioMixerStreamDataFormat::Float;
}

struct FFlintCueSession
{
	FlintCues::FFeed Feed=MakeShared<FFlintCueFeed,ESPMode::ThreadSafe>();
	TStrongObjectPtr<UAudioComponent> Voice;
	~FFlintCueSession()
	{
		if (IsValid(Voice.Get())) Voice->Stop();
	}
};

void FPlayerExperience::InitCues()
{
	if (Cues || !PC || !GEngine || !GEngine->UseSound() || !PC->GetWorld() ||
		!PC->GetWorld()->AllowAudioPlayback()) return;
#if WITH_DEV_AUTOMATION_TESTS
	if (FParse::Param(FCommandLine::Get(),TEXT("SoundBefore"))) return;
#endif
	Cues=MakeShared<FFlintCueSession>();
	UpdateCues();
	auto* Sound=NewObject<UFlintCueWave>(PC);
	Sound->Feed=Cues->Feed;
	Sound->NumChannels=1;
	Sound->SetSampleRate(FlintAtlasCues::SampleRate);
	Sound->Duration=INDEFINITELY_LOOPING_DURATION;
	Sound->bLooping=true;
	Sound->bCanProcessAsync=true;
	Sound->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
	if (auto* Component=UGameplayStatics::CreateSound2D(PC,Sound))
	{
		Cues->Voice.Reset(Component);
		Component->bIsUISound=true;
		Component->Play();
	}
}

void FPlayerExperience::UpdateCues()
{
	if (Cues) Cues->Feed->Volume.store(Settings.Master*Settings.Interface,std::memory_order_relaxed);
}

void FPlayerExperience::Play(FlintAtlasCues::ECue Sound)
{
#if WITH_DEV_AUTOMATION_TESTS
	++CueSerial;
	++CueEvents[int32(Sound)];
	LastCue=Sound;
	if (FParse::Param(FCommandLine::Get(),TEXT("SoundReview")))
		UE_LOG(LogTemp,Display,TEXT("FlintCue event=%u sound=%d gain=%.2f"),CueSerial,int32(Sound),Settings.Master*Settings.Interface);
#endif
	if (!Cues) InitCues();
	UpdateCues();
	if (Cues && Settings.Master*Settings.Interface>0.f) Cues->Feed->Post(Sound);
}

#if WITH_DEV_AUTOMATION_TESTS
bool VerifyFlintCues()
{
	using C=FlintAtlasCues::ECue;
	bool bPassed=true;
	for (int32 Rate:{44100,48000})
	{
		auto Feed=MakeShared<FFlintCueFeed,ESPMode::ThreadSafe>();
		Feed->Volume.store(1.f);
		FlintCues::FGenerator Mixer(Feed,Rate);
		float Samples[512];
		auto Render=[&]()
		{
			Mixer.OnGenerateAudio(Samples,UE_ARRAY_COUNT(Samples));
			float Peak=0.f;
			for (float V:Samples)
			{
				bPassed &= FMath::IsFinite(V) && FMath::Abs(V)<1.f;
				Peak=FMath::Max(Peak,FMath::Abs(V));
			}
			return Peak;
		};
		float Weakest=1.f;
		for (int32 I=0;I<FFlintCueFeed::Count;++I)
		{
			Feed->Post(C(I));
			float Peak=0.f;
			for (int32 N=0;N<Rate;N+=UE_ARRAY_COUNT(Samples)) Peak=FMath::Max(Peak,Render());
			Weakest=FMath::Min(Weakest,Peak);
			bPassed &= Peak>.005f && Render()==0.f;
		}
		// Saturate the queue with transition attacks. No more than six can
		// enter the mix. Muting in flight must reach exact silence.
		for (int32 I=0;I<64;++I) Feed->Post(C(I%FFlintCueFeed::Count));
		const float Burst=Render();
		Feed->Volume.store(0.f);
		Render();
		bPassed &= Burst>.02f && Render()==0.f;
		UE_LOG(LogTemp,Display,TEXT("FlintCue rate=%d designs=%d weakest=%.4f burst=%.4f slots=6 passed=%d"),
			Rate,FFlintCueFeed::Count,Weakest,Burst,bPassed);
	}
	return bPassed;
}
#endif

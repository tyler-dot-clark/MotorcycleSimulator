#include "EngineVoice.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Sound/SoundGenerator.h"
#include <atomic>

#if WITH_DEV_AUTOMATION_TESTS
#include "Audio.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

// One atomic publication per frame. No UObject or queued game-thread work in the generator.
struct FEngineVoiceFeed
{
	std::atomic<uint64> Command{0};
	std::atomic<int32> Buffers{0};

	void Send(float Rpm, float Throttle, float Load, bool bRunning, bool bPaused, float Volume)
	{
		auto Pack = [](float Value, float Maximum)
		{
			return FMath::IsFinite(Value) ? uint64(FMath::RoundToInt(FMath::Clamp(Value, 0.f, Maximum))) : 0ull;
		};
		const uint64 Speed = bRunning ? Pack(Rpm, 20000.f) : 0;
		const uint64 Level = Speed && !bPaused ? Pack(Volume * 1000.f, 1000.f) : 0;
		Command.store(Speed | (Pack(Throttle * 1000.f, 1000.f) << 16)
			| (Pack(1000.f + Load * 1000.f, 2000.f) << 32) | (Level << 48), std::memory_order_relaxed);
	}
};

namespace EngineVoice
{
	// Damped resonators model the exhaust body, intake and short metallic transients.
	// Their frequencies and decay times are voicing choices, not measured pipe modes.
	struct FMode
	{
		float C, S;
		float X = 0.f, Y = 0.f;

		FMode(float Rate, float Hertz, float Seconds)
		{
			const float Decay = FMath::Exp(-1.f / (Seconds * Rate));
			const float Angle = 2.f * UE_PI * Hertz / Rate;
			C = FMath::Cos(Angle) * Decay;
			S = FMath::Sin(Angle) * Decay;
		}

		float Step(float Pulse)
		{
			X += Pulse;
			const float OldX = X;
			X = C * OldX - S * Y;
			Y = S * OldX + C * Y;
			return Y;
		}
	};

	class FGenerator final : public ISoundGenerator
	{
		TSharedRef<FEngineVoiceFeed, ESPMode::ThreadSafe> Feed;
		const float Rate;
		FMode Body, Pipe, Intake, Tick;
		FRandomStream Noise{4763};
		double Cycle = 0.;
		float Rpm = 0.f, Throttle = 0.f, Load = 0.f, Gain = 0.f;
		float Breath = 0.f, Air = 0.f, Wind = 0.f, DC = 0.f;
		bool bSilent = true;

	public:
		uint32 Pulses = 0;

		FGenerator(TSharedRef<FEngineVoiceFeed, ESPMode::ThreadSafe> InFeed, float InRate)
			: Feed(InFeed), Rate(FMath::Max(InRate, 8000.f)), Body(Rate, 91.f, .019f),
			Pipe(Rate, 173.f, .010f), Intake(Rate, 394.f, .005f), Tick(Rate, 1460.f, .002f) {}

		virtual int32 GetNumChannels() const override { return 1; }

		virtual int32 OnGenerateAudio(float* Out, int32 Count) override
		{
			const uint64 Cmd = Feed->Command.load(std::memory_order_relaxed);
			const float NewRpm = float(Cmd & 65535);
			const float NewThrottle = .001f * float((Cmd >> 16) & 65535);
			const float NewLoad = .001f * float((Cmd >> 32) & 65535) - 1.f;
			const float NewGain = .001f * float(Cmd >> 48);
			if (bSilent)
			{
				Cycle = 0.;
				Rpm = NewRpm;
				Throttle = NewThrottle;
				Load = NewLoad;
			}

			for (int32 I = 0; I < Count; ++I)
			{
				// Smooth control changes independently of game frame rate. Fade before stopping.
				Gain += (NewGain - Gain) * (200.f / Rate);
				if (NewGain == 0.f && Gain < .00001f)
				{
					Gain = 0.f;
					bSilent = true;
					FMemory::Memzero(Out + I, (Count - I) * sizeof(float));
					break;
				}
				Rpm += (NewRpm - Rpm) * (78.f / Rate);
				Throttle += (NewThrottle - Throttle) * (60.f / Rate);
				Load += (NewLoad - Load) * (60.f / Rate);
				const float Rev = FMath::Min(1.f, Rpm / 10000.f);
				const float Power = FMath::Clamp(.67f * Throttle + .33f * Load, 0.f, 1.f);
				const float White = Noise.FRand() * 2.f - 1.f;

				// A four-stroke parallel twin, with pulses separated by 270 and 450 crank degrees.
				const double Previous = Cycle;
				Cycle += Rpm / (120. * Rate);
				const bool bSecond = Previous < .375 && Cycle >= .375;
				const bool bIgnition = bSilent || bSecond || Cycle >= 1.;
				if (Cycle >= 1.) Cycle -= 1.;
				bSilent = false;
				float Pulse = 0.f;
				if (bIgnition)
				{
					++Pulses;
					Pulse = (bSecond ? .94f : 1.f) + .085f * White;
					Breath = Pulse;
				}

				// A short rasp under throttle, airbox noise, and a quieter shaft-speed layer.
				Breath -= Breath * (165.f / Rate);
				Air += (White - Air) * (9100.f / Rate);
				Wind += (Air - Wind) * (1500.f / Rate);
				const float Rasp = (Air - Wind) * (.25f + .75f * Breath);
				const float Low = .38f * Body.Step(Pulse) + .24f * Pipe.Step(Pulse);
				const float Mid = Intake.Step(Pulse + .08f * Rasp);
				const float High = Tick.Step(Pulse + .14f * Rasp);
				const float Shaft = FMath::Sin(float(Cycle) * 4.f * UE_PI);
				float Mix = Low * (.49f + .54f * Power + .12f * Rev)
					+ Mid * (.085f + .21f * Power) + High * (.027f + .07f * Rev)
					+ (.055f + .15f * Power + .06f * Rev) * Rasp + .052f * Shaft;
				DC += (Mix - DC) * (94.f / Rate);
				Mix = 1.7f * (Mix - DC);
				Out[I] = Gain * Mix / (1.f + FMath::Abs(Mix));
			}
			Feed->Buffers.fetch_add(1, std::memory_order_relaxed);
			return Count;
		}
	};
}

ISoundGeneratorPtr UEnginePulseWave::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	if (!Feed) return nullptr;
	return MakeShared<EngineVoice::FGenerator, ESPMode::ThreadSafe>(Feed.ToSharedRef(), InParams.SampleRate);
}

Audio::EAudioMixerStreamDataFormat::Type UEnginePulseWave::GetGeneratedPCMDataFormat() const
{
	return Audio::EAudioMixerStreamDataFormat::Float;
}

void UEngineVoice::UpdateVoice(float Rpm, float Throttle, float Load, bool bRunning, bool bPaused, float Volume)
{
	if (!Wave)
	{
		if (Volume <= 0.f || !FApp::CanEverRenderAudio() || !GetWorld() || !GetWorld()->AllowAudioPlayback()) return;
		Wave = NewObject<UEnginePulseWave>(this);
		Wave->Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		Wave->NumChannels = 1;
		Wave->SetSampleRate(48000);
		Wave->Duration = INDEFINITELY_LOOPING_DURATION;
		Wave->bLooping = true;
		Wave->bCanProcessAsync = true;
		Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		Wave->Feed->Send(Rpm, Throttle, Load, bRunning, bPaused, Volume);
		Player = UGameplayStatics::SpawnSound2D(this, Wave);
		return;
	}
	Wave->Feed->Send(Rpm, Throttle, Load, bRunning, bPaused, Volume);
}

int32 UEngineVoice::RenderCount() const
{
	return Wave ? Wave->Feed->Buffers.load(std::memory_order_relaxed) : 0;
}

void UEngineVoice::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(Player)) Player->Stop();
	Player = nullptr;
	Wave = nullptr;
	Super::EndPlay(Reason);
}

#if WITH_DEV_AUTOMATION_TESTS
bool VerifyEngineVoice()
{
	constexpr int32 Rate = 48000, Block = Rate / 120;
	auto Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
	EngineVoice::FGenerator Generator(Feed, Rate), Replay(Feed, Rate);
	TArray<int16> PCM;
	PCM.Reserve(Rate * 9);
	float Peak = 0.f;
	bool bOk = true;
	// Synthetic controls for listening and regression. Neither a ride recording nor a measured bike.
	auto Segment = [&](int32 Steps, float From, float To, float Gas, float Load, bool bRun, bool bPause)
	{
		double Energy = 0.;
		float Out[Block], Copy[Block];
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const float Rpm = FMath::Lerp(From, To, float(Step + 1) / Steps);
			Feed->Send(Rpm, Gas, Load, bRun, bPause, 1.f);
			Generator.OnGenerateAudio(Out, Block);
			Replay.OnGenerateAudio(Copy, Block);
			bOk &= FMemory::Memcmp(Out, Copy, sizeof(Out)) == 0;
			for (float Value : Out)
			{
				if (!FMath::IsFinite(Value) || FMath::Abs(Value) >= 1.f)
				{
					bOk = false;
					Value = 0.f;
				}
				Peak = FMath::Max(Peak, FMath::Abs(Value));
				if (Step >= Steps / 2) Energy += Value * Value;
				PCM.Add(int16(FMath::RoundToInt(Value * 32767.f)));
			}
		}
		return FMath::Sqrt(Energy / ((Steps - Steps / 2) * Block));
	};
	const double Idle = Segment(240, 1350, 1350, 0, 0, true, false);
	const int32 IdlePulses = int32(Generator.Pulses);
	Segment(150, 1350, 6000, .78f, .85f, true, false);
	const int32 Before = int32(Generator.Pulses);
	const double Pull = Segment(120, 6000, 6000, .6f, 1, true, false);
	const int32 PullPulses = int32(Generator.Pulses) - Before;
	const double Overrun = Segment(90, 6000, 6000, .6f, -1, true, false);
	Segment(16, 6000, 4100, 0, 0, true, false);
	Segment(106, 4100, 8200, 1, 1, true, false);
	Segment(120, 8200, 450, 0, -.6f, true, false);
	const double Stopped = Segment(60, 0, 0, 0, 0, false, false);
	const double Restart = Segment(100, 1350, 1350, 0, 0, true, false);
	const double Paused = Segment(48, 1350, 1350, 0, 0, true, true);
	bOk &= FMath::Abs(IdlePulses - 45) <= 1 && FMath::Abs(PullPulses - 100) <= 1;
	bOk &= Pull > Overrun && Overrun > 0.01 && Idle > 0.01 && Restart > 0.01 && Paused == 0. && Stopped == 0.;

	TArray<uint8> Wav;
	SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * sizeof(int16), 1, Rate);
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation");
	IFileManager::Get().MakeDirectory(*Folder, true);
	bOk &= FFileHelper::SaveArrayToFile(Wav, *(Folder / TEXT("EngineVoice.wav")));
	UE_LOG(LogTemp, Display, TEXT("EngineVoice ok=%d samples=%d peak=%.4f pulses1350_2s=%d pulses6000_1s=%d RMS idle=%.4f pull=%.4f overrun=%.4f stop=%.4f restart=%.4f pause=%.4f"),
		bOk, PCM.Num(), Peak, IdlePulses, PullPulses, Idle, Pull, Overrun, Stopped, Restart, Paused);
	return bOk;
}
#endif

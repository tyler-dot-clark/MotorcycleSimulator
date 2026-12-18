#include "EngineVoice.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Sound/SoundGenerator.h"
#include <atomic>

#if WITH_DEV_AUTOMATION_TESTS
#include "Audio.h"
#include "ManualDrive.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

// One atomic publication per frame. No UObject or queued game-thread work in the generator.
struct FEngineVoiceFeed
{
	std::atomic<uint64> Command{0};
	std::atomic<int32> Buffers{0};

	void Send(float Rpm, float Throttle, float Load, bool bRunning, bool bPaused, float Volume, bool bCut = false, uint32 CutSerial = 0)
	{
		auto Pack = [](float Value, float Maximum)
		{
			return FMath::IsFinite(Value) ? uint64(FMath::RoundToInt(FMath::Clamp(Value, 0.f, Maximum))) : 0ull;
		};
		const uint64 Speed = bRunning ? Pack(Rpm, 20000.f) : 0;
		const uint64 Level = Speed && !bPaused ? Pack(Volume * 1000.f, 1000.f) : 0;
		// The low five bits of the cut count preserve a short cut that begins and ends
		// between mixer buffers. Multiple missed cuts coalesce, never queue a burst.
		Command.store(Speed | (Pack(Throttle * 1000.f, 1000.f) << 16)
			| (Pack(1000.f + Load * 1000.f, 2000.f) << 32) | (Level << 48)
			| (uint64(bCut) << 58) | (uint64(CutSerial & 31) << 59), std::memory_order_relaxed);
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
		FMode Chest, Pipe, Header, Intake, SnarlMode, Bark, Tick;
		const float TurbulenceScale;
		FRandomStream Noise{4763};
		double Cycle = 0.;
		float Rpm = 0.f, Throttle = 0.f, Load = 0.f, Gain = 0.f;
		float Breath = 0.f, Air = 0.f, Wind = 0.f, DC = 0.f, Floor = 0.f;
		float SlowThrottle = 0.f, ReturnKick = 0.f, CutSeconds = 0.f;
		float Pressure = 0.f;
		uint32 LastCut = 0;
		bool bCutting = false;
		bool bSilent = true;

	public:
		uint32 Pulses = 0;
		uint32 CutCount = 0, Skipped = 0;

		FGenerator(TSharedRef<FEngineVoiceFeed, ESPMode::ThreadSafe> InFeed, float InRate)
			: Feed(InFeed), Rate(FMath::Max(InRate, 8000.f)),
			Chest(Rate, 73.f, .020f), Pipe(Rate, 163.f, .011f), Header(Rate, 262.f, .005f),
			Intake(Rate, 485.f, .004f), SnarlMode(Rate, 780.f, .0028f),
			Bark(Rate, 1210.f, .0021f), Tick(Rate, 2740.f, .0011f),
			TurbulenceScale(FMath::Sqrt(48000.f / Rate)) {}

		virtual int32 GetNumChannels() const override { return 1; }

		virtual int32 OnGenerateAudio(float* Out, int32 Count) override
		{
			const uint64 Cmd = Feed->Command.load(std::memory_order_relaxed);
			const float NewRpm = float(Cmd & 65535);
			const float NewThrottle = .001f * float((Cmd >> 16) & 65535);
			const float NewLoad = .001f * float((Cmd >> 32) & 65535) - 1.f;
			const float NewGain = .001f * float((Cmd >> 48) & 1023);
			const bool bCut = ((Cmd >> 58) & 1) != 0;
			const uint32 Serial = uint32(Cmd >> 59);
			if (!bSilent && NewGain > 0.f && Serial != LastCut && NewRpm > 8500.f)
			{
				++CutCount;
				CutSeconds = .032f;
			}
			LastCut = Serial;
			if (bSilent)
			{
				Cycle = 0.;
				Rpm = NewRpm;
				Throttle = SlowThrottle = NewThrottle;
				ReturnKick = CutSeconds = 0.f;
				bCutting = false;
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
				SlowThrottle += (NewThrottle - SlowThrottle) * (9.f / Rate);
				const float Attack = FMath::Max(0.f, Throttle - SlowThrottle);
				const float Lift = FMath::Max(0.f, SlowThrottle - Throttle);
				const float Power = FMath::Clamp(.76f * Throttle + .31f * Load, 0.f, 1.f);
				// Suppress individual combustion events. Leave the pipe ringing through the cut.
				// The first firing on resumption has a short, pressure-rich attack.
				const bool bSkip = bCut || CutSeconds > 0.f;
				CutSeconds = FMath::Max(0.f, CutSeconds - 1.f / Rate);
				if (bCutting && !bSkip) ReturnKick = Throttle;
				bCutting = bSkip;
				const float White = Noise.FRand() * 2.f - 1.f;

				// A four-stroke parallel twin, with pulses separated by 270 and 450 crank degrees.
				const double Previous = Cycle;
				Cycle += Rpm / (120. * Rate);
				const bool bSecond = Previous < .375 && Cycle >= .375;
				const bool bIgnition = bSilent || bSecond || Cycle >= 1.;
				if (Cycle >= 1.) Cycle -= 1.;
				bSilent = false;
				float Pulse = 0.f;
				if (bIgnition && !bSkip)
				{
					++Pulses;
					// Hot gases still move through the exhaust when the rider snaps shut.
					// Let subsequent pulses vary in strength as that pressure falls.
					Pulse = (bSecond ? .89f : 1.f) + (.31f - .17f * Power + .39f * Lift) * White;
					Pressure = FMath::Max(Pressure, Attack);
					Pulse *= 1.f + .75f * ReturnKick;
					Breath = Pulse;
					ReturnKick = 0.f;
				}
				else if (bIgnition) ++Skipped;

				// Rough gas flow drives the low modes between the two unequal cylinder hits.
				// Without it a periodic impulse train drops the bass as harmonics sweep past.
				Breath -= Breath * (145.f / Rate);
				Pressure -= Pressure * (22.f / Rate);
				const float Flow = White * TurbulenceScale * Breath;
				const float Low = Chest.Step(Pulse + .063f * Flow);
				const float Throat = Pipe.Step(Pulse + .072f * Flow);
				const float Upper = Header.Step(Pulse + .064f * Flow);
				const float Body = .36f * Low + .40f * Throat + .195f * Upper;

				// A separate airbox growl and brief broadband edge open up under load.
				Air += (White - Air) * FMath::Min(1.f, 17500.f / Rate);
				Wind += (Air - Wind) * (4200.f / Rate);
				const float Rasp = (Air - Wind) * TurbulenceScale * Breath;
				const float Growl = Intake.Step(Pulse + .11f * Flow);
				const float Snarl = SnarlMode.Step(Pulse + .12f * Flow);
				const float Crack = Bark.Step(Pulse + .20f * Flow);
				const float Edge = Tick.Step(Pulse + .21f * Flow);
				const float Snap = .022f + .43f * Power * Rev + 1.08f * Pressure + .13f * Lift;
				const float Bite = .044f + .245f * Power + .38f * Pressure + .09f * Rev;
				// Intake and valve train stay in motion when combustion is interrupted.
				const float Angle = float(Cycle) * (2.f * UE_PI);
				const float Mechanical = Rev * (.038f + .044f * Throttle) *
					(FMath::Sin(3.f * Angle) + .56f * FMath::Sin(8.f * Angle + .26f * Wind));
				const float Exhaust = Body * (.72f + .64f * Power + .82f * Attack) +
					Growl * Bite + (.48f * Snarl + .91f * Crack + .48f * Edge + Rasp) * Snap + Mechanical;
				// Remove sub-bass and boost the leading pressure change. Saturate before rider gain.
				DC += (Exhaust - DC) * (220.f / Rate);
				Floor += (Exhaust - DC - Floor) * (215.f / Rate);
				const float Mix = (Exhaust - DC - Floor) * 1.12f;
				Out[I] = Gain * Mix / FMath::Sqrt(1.f + Mix * Mix);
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

void UEngineVoice::UpdateVoice(float Rpm, float Throttle, float Load, bool bRunning, bool bPaused, float Volume,
	bool bCut, uint32 CutSerial)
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
		Wave->Feed->Send(Rpm, Throttle, Load, bRunning, bPaused, Volume, bCut, CutSerial);
		Player = UGameplayStatics::SpawnSound2D(this, Wave);
		return;
	}
	Wave->Feed->Send(Rpm, Throttle, Load, bRunning, bPaused, Volume, bCut, CutSerial);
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

	const int32 FixtureSamples = PCM.Num();
	// Drive a second, listenable fixture from the actual neutral manual shaft.
	// Publish at 30 Hz to exercise the same frame-to-mixer handoff as the game.
	FManualDrive Bike;
	FRiderCommands Rider;
	Rider.bValid = true;
	EngineVoice::FGenerator Preview(Feed, Rate);
	PCM.Reset();
	double FireEnergy = 0., CutEnergy = 0.;
	int32 FireSamples = 0, CutSamples = 0;
	float PreviewPeak = 0.f;
	for (int32 Frame = 0; Frame < 330; ++Frame)
	{
		Rider.Throttle = (Frame >= 60 && Frame < 66) || (Frame >= 102 && Frame < 106)
			|| (Frame >= 135 && Frame < 231) ? 1.f : 0.f;
		for (int32 Sub = 0; Sub < 4; ++Sub) Bike.Step(0., Rider);
		const auto& Shaft = Bike.State;
		Feed->Send(float(Shaft.Rpm), Rider.Throttle, 0.f, true, false, .65f, Shaft.bCut, Shaft.CutSerial);
		float Output[Block * 4];
		Preview.OnGenerateAudio(Output, UE_ARRAY_COUNT(Output));
		for (int32 I = 0; I < UE_ARRAY_COUNT(Output); ++I)
		{
			const float Value = Output[I];
			if (!FMath::IsFinite(Value) || FMath::Abs(Value) >= 1.f) return false;
			PreviewPeak = FMath::Max(PreviewPeak, FMath::Abs(Value));
			PCM.Add(int16(FMath::RoundToInt(Value * 32767.f)));
			if (Frame >= 174 && Frame < 231 && I >= 2 * Block)
			{
				(Shaft.bCut ? CutEnergy : FireEnergy) += Value * Value;
				++(Shaft.bCut ? CutSamples : FireSamples);
			}
		}
	}
	const double FireRms = FMath::Sqrt(FireEnergy / FMath::Max(FireSamples, 1));
	const double CutRms = FMath::Sqrt(CutEnergy / FMath::Max(CutSamples, 1));
	bOk &= Preview.CutCount == Bike.State.CutSerial && Preview.CutCount >= 20 && Preview.Skipped > 0
		&& FireRms > .05 && CutSamples > 0 && CutRms < FireRms * .65;
	Wav.Reset();
	SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * sizeof(int16), 1, Rate);
	bOk &= FFileHelper::SaveArrayToFile(Wav, *(Folder / TEXT("MT07Preview.wav")));
	UE_LOG(LogTemp, Display, TEXT("EngineVoice preview peak=%.4f cuts=%u rendered=%u skipped=%u RMS firing=%.4f cut=%.4f"),
		PreviewPeak, Bike.State.CutSerial, Preview.CutCount, Preview.Skipped, FireRms, CutRms);
	UE_LOG(LogTemp, Display, TEXT("EngineVoice ok=%d samples=%d peak=%.4f pulses1350_2s=%d pulses6000_1s=%d RMS idle=%.4f pull=%.4f overrun=%.4f stop=%.4f restart=%.4f pause=%.4f"),
		bOk, FixtureSamples, Peak, IdlePulses, PullPulses, Idle, Pull, Overrun, Stopped, Restart, Paused);
	return bOk;
}
#endif

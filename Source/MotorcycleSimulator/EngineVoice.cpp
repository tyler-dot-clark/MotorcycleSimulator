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
#include "MT07Reference.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

// One atomic publication per frame. No UObject or queued game-thread work in the generator.
struct FEngineVoiceFeed
{
	EngineVoice::FRecording Recording;
	std::atomic<uint64> Command{0};
	std::atomic<int32> Buffers{0};

	void Send(float Rpm, float Throttle, float Load, EVoicePhase Phase, float Volume, bool bCut = false, uint32 CutSerial = 0)
	{
		auto Pack = [](float Value, float Maximum)
		{
			return FMath::IsFinite(Value) ? uint64(FMath::RoundToInt(FMath::Clamp(Value, 0.f, Maximum))) : 0ull;
		};
		const uint64 Speed = Pack(Rpm, 20000.f);
		const uint64 Level = Pack(Volume * 1000.f, 1000.f);
		// The low five bits of the cut count preserve a short cut that begins and ends
		// between mixer buffers. Multiple missed cuts coalesce, never queue a burst.
		Command.store(Speed | (uint64(Phase) << 26) | (Pack(Throttle * 1000.f, 1000.f) << 16)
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
		FPlayback Playback;
		FMode Chest, Pipe, Header, Intake, SnarlMode, Bark, Tick;
		const float TurbulenceScale;
		FRandomStream Noise{4763};
		double Cycle = 0.;
		float Rpm = 0.f, Throttle = 0.f, Load = 0.f, Gain = 0.f;
		float Breath = 0.f, Air = 0.f, Wind = 0.f, DC = 0.f, Floor = 0.f;
		float SlowThrottle = 0.f, ReturnKick = 0.f, CutSeconds = 0.f;
		float Pressure = 0.f, StrokeStrength = 0.f;
		uint32 LastCut = 0;
		bool bCutting = false;
		bool bSilent = true;

	public:
		uint32 Pulses = 0;
		uint32 CutCount = 0, Skipped = 0;

		FGenerator(TSharedRef<FEngineVoiceFeed, ESPMode::ThreadSafe> InFeed, float InRate)
			: Feed(InFeed), Rate(FMath::Max(InRate, 8000.f)),
			Chest(Rate, 73.f, .016f), Pipe(Rate, 163.f, .008f), Header(Rate, 262.f, .0045f),
			Intake(Rate, 420.f, .0028f), SnarlMode(Rate, 710.f, .0017f),
			Bark(Rate, 1390.f, .00125f), Tick(Rate, 2610.f, .0011f),
			TurbulenceScale(FMath::Sqrt(48000.f / Rate)) {}

		virtual int32 GetNumChannels() const override { return 1; }

		virtual int32 OnGenerateAudio(float* Out, int32 Count) override
		{
			const uint64 Cmd = Feed->Command.load(std::memory_order_relaxed);
			const float NewRpm = float(Cmd & 65535);
			const float NewThrottle = .001f * float((Cmd >> 16) & 1023);
			const auto Phase = EVoicePhase((Cmd >> 26) & 7);
			Playback.Select(Phase);
			const float NewLoad = .001f * float((Cmd >> 32) & 65535) - 1.f;
			const float Volume = .001f * float((Cmd >> 48) & 1023);
			const bool bCut = ((Cmd >> 58) & 1) != 0;
			const uint32 Serial = uint32(Cmd >> 59);
			if (!bSilent && Volume > 0.f && Serial != LastCut && NewRpm > 8500.f)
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
				const float NewGain = Playback.HasSound() ? Volume : 0.f;
				Gain += (NewGain - Gain) * (200.f / Rate);
				if (NewGain == 0.f && Gain < .00001f)
				{
					Gain = 0.f;
					bSilent = true;
					Playback.Last = Playback.From = 0.f;
					// Muted events must not play late when the level is restored.
					if (Volume == 0.f) Playback.Select(EVoicePhase::Paused);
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
				// Torque changes sign in gear on a closed throttle. The wheel is now
				// driving the crank. Keep that sound until torque or shaft speed falls.
				const float Power = FMath::Clamp(.76f * Throttle + .31f * FMath::Max(0.f, Load), 0.f, 1.f);
				const float Speed = FMath::Clamp((Rpm - 1500.f) / 8000.f, 0.f, 1.f);
				const float BackDrive = FMath::Clamp(-4.f * Load, 0.f, 1.f) * (1.f - Throttle);
				const float Overrun = BackDrive * Speed;
				// Skip combustion during cuts, but the spinning engine still pumps air.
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
				if (bIgnition && !bSkip && Phase == EVoicePhase::Running)
				{
					++Pulses;
					// Hot gases still move through the exhaust when the rider snaps shut.
					// Let subsequent pulses vary in strength as that pressure falls.
					Pulse = (bSecond ? .89f : 1.f) + (.31f - .17f * Power + .39f * Lift) * White;
					Pressure = FMath::Max(Pressure, Attack);
					Pulse *= 1.f + .75f * ReturnKick;
					StrokeStrength = Breath = Pulse;
					ReturnKick = 0.f;
				}
				else if (bIgnition && Phase == EVoicePhase::Running)
				{
					++Skipped;
					// Motored strokes keep the crank-synchronous rumble and induction
					// noise, with much less excitation of the bright exhaust modes.
					const float Pump = (bSecond ? .89f : 1.f) * (.42f + .13f * Throttle + .04f * White);
					StrokeStrength = Pump;
					Breath = .74f * Pump;
					Pulse = .42f * Pump;
				}
				else if (bIgnition) StrokeStrength = 0.f;

				// One smooth compression/expansion wave per firing. Width is measured
				// in crank angle, so its fundamental and harmonics descend together.
				// More room for expansion after the second cylinder (450° gap).
				// Both lobes reach zero before the next event, including at a cut.
				const float Age = float(Cycle >= .375 ? Cycle - .375 : Cycle);
				const float Width = Cycle >= .375 ? .465f : .345f;
				const float X = FMath::Min(1.f, Age * (2.f / Width) - 1.f);
				const float Stroke = -3.5f * X * FMath::Square(1.f - X*X) * StrokeStrength;

				// Fade from the idle pipe modes to the pitched pressure wave as
				// firing rate increases. Drive both with the same cylinder amplitude.
				Breath -= Breath * (145.f / Rate);
				Pressure -= Pressure * (22.f / Rate);
				const float Flow = White * TurbulenceScale * Breath;
				const float Turbulence = Flow * (1.f - .52f * Speed);
				const float Low = Chest.Step(Pulse + .065f * Turbulence);
				const float Throat = Pipe.Step(Pulse + .073f * Turbulence);
				const float Upper = Header.Step(Pulse + .064f * Turbulence);
				const float Body = .41f * Low * (1.f - .35f * Speed) + .435f * Throat * (1.f - .56f * Speed)
					+ .19f * Upper + Stroke * Speed * (.425f + .125f * BackDrive);

				// A separate airbox growl and brief broadband edge open up under load.
				Air += (White - Air) * FMath::Min(1.f, 17500.f / Rate);
				Wind += (Air - Wind) * (4200.f / Rate);
				const float Rasp = (Air - Wind) * TurbulenceScale * Breath;
				const float Growl = Intake.Step(Pulse + .11f * Flow);
				const float Snarl = SnarlMode.Step(Pulse + .12f * Flow);
				const float Crack = Bark.Step(Pulse + .20f * Flow);
				const float Edge = Tick.Step(Pulse + .21f * Flow);
				const float Snap = .023f + .36f * Power * Rev + .96f * Pressure + .11f * Lift
					+ .073f * Speed + .13f * Overrun;
				const float Bite = .041f + .20f * Power + .32f * Pressure + .08f * Rev + .09f * Overrun;
				// Intake and valve train stay in motion when combustion is interrupted.
				const float Angle = float(Cycle) * (2.f * UE_PI);
				const float Mechanical = Rev * (.038f + .044f * Throttle) *
					(FMath::Sin(3.f * Angle) + .56f * FMath::Sin(8.f * Angle + .26f * Wind));
				const float Exhaust = Body * (.72f + .61f * Power + .82f * Attack + .115f * Overrun) +
					Growl * Bite + (.31f * Snarl + .61f * Crack + .56f * Edge + .76f * Rasp) * Snap + Mechanical;
				// Remove sub-bass and boost the leading pressure change. Saturate before rider gain.
				DC += (Exhaust - DC) * (220.f / Rate);
				Floor += (Exhaust - DC - Floor) * (215.f / Rate);
				const float Mix = (Exhaust - DC - Floor) * 1.12f;
				const float Dry = Mix / FMath::Sqrt(1.f + Mix * Mix);
				Out[I] = Gain * Playback.Mix(Feed->Recording, Dry, Rpm, Throttle, Rate);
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

void UEngineVoice::UpdateVoice(float Rpm, float Throttle, float Load, EVoicePhase Phase, float Volume,
	bool bCut, uint32 CutSerial)
{
	if (!Wave)
	{
		if (Volume <= 0.f || !FApp::CanEverRenderAudio() || !GetWorld() || !GetWorld()->AllowAudioPlayback()) return;
		Wave = NewObject<UEnginePulseWave>(this);
		Wave->Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		const bool bLoaded = Wave->Feed->Recording.Load();
		UE_LOG(LogTemp, Display, TEXT("EngineVoice local recording=%d"), bLoaded);
		Wave->NumChannels = 1;
		Wave->SetSampleRate(48000);
		Wave->Duration = INDEFINITELY_LOOPING_DURATION;
		Wave->bLooping = true;
		Wave->bCanProcessAsync = true;
		Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		Wave->Feed->Send(Rpm, Throttle, Load, Phase, Volume, bCut, CutSerial);
		Player = UGameplayStatics::SpawnSound2D(this, Wave);
		return;
	}
	Wave->Feed->Send(Rpm, Throttle, Load, Phase, Volume, bCut, CutSerial);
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
namespace EngineVoice
{
	// Drive the same phase mapping as the pawn. Check both the optional rider
	// recording and the portable synthesized path without requiring a sound card.
	static bool VerifyIgnition(const FString& Folder, bool bTryLocal)
	{
		constexpr int32 Rate = 48000, Block = Rate / 120;
		auto Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		const bool bRecorded = bTryLocal && Feed->Recording.Load();
		FGenerator Generator(Feed, Rate);
		FManualDrive Bike;
		FRiderCommands Input;
		Input.bValid = true;
		TArray<int16> PCM;
		PCM.Reserve(Rate * 11);
		const ERiderEvent Start[] = { ERiderEvent::Start }, Kill[] = { ERiderEvent::Kill };
		Bike.ResetOff();
		double Crank = 0., Catch = 0., Idle = 0., Stop = 0., Peak = 0.;
		int32 CrankSteps = 0;
		constexpr int32 StartAt = 60, StopAt = 1200;
		for (int32 Step = 0; Step < 1320; ++Step)
		{
			const bool bBlip = Step >= 960 && Step < 978;
			Input.Throttle = bBlip ? .62f : 0.f;
			if (Step == StartAt) Bike.Step(0.,Input,Start);
			else if (Step == StopAt) Bike.Step(0.,Input,Kill);
			else Bike.Step(0.,Input);
			const auto Phase = PhaseOf(Bike.State);
			if (Phase == EVoicePhase::Cranking) ++CrankSteps;
			Feed->Send(float(Bike.State.Rpm),Input.Throttle,0.f,Phase,.8f);
			float Out[Block];
			Generator.OnGenerateAudio(Out,Block);
			for (float Sample : Out)
			{
				if (!FMath::IsFinite(Sample) || FMath::Abs(Sample) >= .8f) return false;
				if ((Step < StartAt || Step >= StopAt + 75) && Sample != 0.f) return false;
				Peak = FMath::Max(Peak,FMath::Abs(double(Sample)));
				const double Power = Sample * Sample;
				if (Phase == EVoicePhase::Cranking) Crank += Power;
				if (Step >= 95 && Step < 131) Catch += Power;
				if (Step >= 240 && Step < 840) Idle += Power;
				if (Step >= StopAt && Step < StopAt+36) Stop += Power;
				PCM.Add(int16(FMath::RoundToInt(Sample * 32767.f)));
			}
		}
		Crank = FMath::Sqrt(Crank / (35 * Block));
		Catch = FMath::Sqrt(Catch / (36 * Block));
		Idle = FMath::Sqrt(Idle / (600 * Block));
		Stop = FMath::Sqrt(Stop / (36 * Block));
		UE_LOG(LogTemp, Display, TEXT("EngineVoice ignition recorded=%d peak=%.4f starter=%.4f catch=%.4f idle=%.4f shutdown=%.4f"),
			bRecorded, Peak, Crank, Catch, Idle, Stop);
		if (CrankSteps != 35 || Crank < .02 || Catch < Idle || Idle < .03 || Stop < .005) return false;
		FPlayback Probe;
		Probe.Select(EVoicePhase::Cranking);
		Probe.Select(EVoicePhase::Stopped);
		if (Probe.HasSound() || Probe.bCaught) return false;
		Probe.Select(EVoicePhase::Running);
		Probe.Select(EVoicePhase::Paused);
		Probe.Select(EVoicePhase::Running);
		if (Probe.bCaught || Probe.bStopping) return false;
		if (!bTryLocal) return true;
		TArray<uint8> Wav;
		SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num()*sizeof(int16), 1, Rate);
		return FFileHelper::SaveArrayToFile(Wav, *(Folder / TEXT("MT07Ignition.wav")));
	}

	// Third gear through the limiter, five seconds of engine braking, then pull
	// the lever. Engine and road speed remain coupled until the clutch opens.
	static bool VerifyCoast(const FString& Folder)
	{
		constexpr int32 Rate = 48000, Block = Rate / 60;
		constexpr int32 LiftFrame = 210, PullFrame = LiftFrame + 300;
		FManualDrive Bike;
		auto& S = Bike.State;
		S.Gear = 3;
		S.Rpm = 7500.;
		S.Omega = S.Rpm * UE_DOUBLE_PI / 30.;
		double V = S.Omega / MT07::RadPerMetre(S.Gear);
		FRiderCommands Rider;
		Rider.bValid = true;
		auto Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		FGenerator Voice(Feed, Rate);
		TArray<int16> PCM;
		PCM.Reserve((PullFrame + 210) * Block);
		bool bOk = true;
		double Energy = 0., EdgeEnergy = 0., Previous = 0.;
		double Phase = 0., Cosine = 0., Sine = 0., TrackedEnergy = 0.;
		double PullLevel = 0., PullEdge = 0., MinCoastEdge = 1.;
		double LiftMph = 0., LiftRpm = 0., LastRpm = 0., QuietestCut = 1.;
		int32 CutFrames = 0;
		for (int32 Frame = 0; Frame < PullFrame + 210; ++Frame)
		{
			Rider.Throttle = Frame < LiftFrame ? 1.f : 0.f;
			Rider.Clutch = FMath::Clamp((Frame - PullFrame + 1) / 4.5f, 0.f, 1.f);
			for (int32 Step = 0; Step < 2; ++Step) V = Bike.Step(V, Rider);
			if (Frame == LiftFrame)
			{
				LiftMph = V / .44704;
				LiftRpm = S.Rpm;
				bOk &= S.CutSerial > 0 && LiftMph > 80.;
			}
			if (Frame >= LiftFrame && Frame < PullFrame)
			{
				bOk &= S.bLocked && S.ClutchNm < 0. && S.DriveNm == 0. && S.Rpm < LastRpm;
			}
			LastRpm = S.Rpm;
			Feed->Send(float(FMath::RoundToInt(S.Rpm)), Rider.Throttle, float(S.ClutchNm/68.),
				S.bRunning ? EVoicePhase::Running : EVoicePhase::Stopped, .65f, S.bCut, S.CutSerial);
			float Out[Block];
			Voice.OnGenerateAudio(Out, Block);
			if (Frame < LiftFrame && S.bCut)
			{
				double Power = 0.;
				for (float Sample : Out) Power += Sample * Sample;
				QuietestCut = FMath::Min(QuietestCut, FMath::Sqrt(Power / Block));
				++CutFrames;
			}
			const bool bMeasure = Frame >= LiftFrame - 180; // Skip the initial half-second in the metrics.
			for (float Sample : Out)
			{
				if (!FMath::IsFinite(Sample) || FMath::Abs(Sample) >= 1.f) return false;
				PCM.Add(int16(FMath::RoundToInt(Sample * 32767.f)));
				if (!bMeasure) continue;
				Energy += Sample * Sample;
				EdgeEnergy += FMath::Square(double(Sample) - Previous);
				Previous = Sample;
				// Track a prominent harmonic at 3 cycles per 720 degrees against
				// the *shaft*, independently of the smoothed audio oscillator.
				Phase += S.Omega * 1.5 / Rate;
				Cosine += Sample * FMath::Cos(Phase);
				Sine += Sample * FMath::Sin(Phase);
			}
			if ((Frame + 1) % 10 == 0)
			{
				TrackedEnergy += 2. * (Cosine * Cosine + Sine * Sine) / (10 * Block);
				Cosine = Sine = 0.;
			}
			if (bMeasure && (Frame + 1 - LiftFrame) % 60 == 0)
			{
				const int32 Second = (Frame + 1 - LiftFrame) / 60;
				const double Level = FMath::Sqrt(Energy/Rate);
				const double Edge = FMath::Sqrt(EdgeEnergy/Rate); // First differences emphasize lost upper detail.
				const double Tracked = TrackedEnergy / FMath::Max(Energy, 1.e-9);
				UE_LOG(LogTemp, Display, TEXT("EngineVoice coast t=%d rpm=%.0f clutchNm=%.2f rms=%.4f diff=%.5f tracked=%.3f"),
					Second, S.Rpm, S.ClutchNm, Level, Edge, Tracked);
				if (Second == -1) { PullLevel = Level; PullEdge = Edge; }
				if (Second >= 1 && Second <= 5)
				{
					bOk &= Level > PullLevel * .4 && Level < PullLevel && Edge > PullEdge * .20 && Tracked > .08;
					MinCoastEdge = FMath::Min(MinCoastEdge, Edge);
				}
				if (Second == 8) bOk &= MinCoastEdge > 3. * Edge;
				Energy = EdgeEnergy = TrackedEnergy = 0.;
			}
		}
		bOk &= CutFrames > 0 && QuietestCut > .30 * PullLevel;
		UE_LOG(LogTemp, Display, TEXT("EngineVoice lift mph=%.1f rpm=%.0f cuts=%u finalRpm=%.0f cutFrames=%d minCut=%.4f"),
			LiftMph, LiftRpm, S.CutSerial, S.Rpm, CutFrames, QuietestCut);
		TArray<uint8> Wav;
		SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * sizeof(int16), 1, Rate);
		return FFileHelper::SaveArrayToFile(Wav, *(Folder / TEXT("MT07Coast.wav"))) &&
			bOk && S.Rpm < 1450. && S.Rpm > 1250. && S.ClutchNm == 0.;
	}
}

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
			Feed->Send(Rpm, Gas, Load, bPause ? EVoicePhase::Paused : bRun ? EVoicePhase::Running : EVoicePhase::Stopped, 1.f);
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
	const double Overrun = Segment(90, 6000, 6000, 0.f, -.25f, true, false);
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
	bOk &= EngineVoice::VerifyCoast(Folder);
	bOk &= EngineVoice::VerifyIgnition(Folder, false);
	bOk &= EngineVoice::VerifyIgnition(Folder, true);

	const int32 FixtureSamples = PCM.Num();
	// Drive a second, listenable fixture from the actual neutral manual shaft.
	// Publish at 30 Hz to exercise the same frame-to-mixer handoff as the game.
	FManualDrive Bike;
	FRiderCommands Rider;
	Rider.bValid = true;
	Feed->Recording.Load();
	EngineVoice::FGenerator Preview(Feed, Rate);
	PCM.Reset();
	double FireEnergy = 0., CutEnergy = 0., Quietest = 1.;
	int32 FireSamples = 0, CutSamples = 0;
	float PreviewPeak = 0.f;
	for (int32 Frame = 0; Frame < 330; ++Frame)
	{
		Rider.Throttle = (Frame >= 60 && Frame < 66) || (Frame >= 102 && Frame < 106)
			|| (Frame >= 135 && Frame < 231) ? 1.f : 0.f;
		for (int32 Sub = 0; Sub < 4; ++Sub) Bike.Step(0., Rider);
		const auto& Shaft = Bike.State;
		Feed->Send(float(Shaft.Rpm), Rider.Throttle, 0.f, EVoicePhase::Running, .65f, Shaft.bCut, Shaft.CutSerial);
		float Output[Block * 4];
		Preview.OnGenerateAudio(Output, UE_ARRAY_COUNT(Output));
		double WindowEnergy = 0.;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Output); ++I)
		{
			const float Value = Output[I];
			if (!FMath::IsFinite(Value) || FMath::Abs(Value) >= 1.f) return false;
			PreviewPeak = FMath::Max(PreviewPeak, FMath::Abs(Value));
			PCM.Add(int16(FMath::RoundToInt(Value * 32767.f)));
			if (Frame >= 174 && Frame < 231)
			{
				WindowEnergy += Value * Value;
				if ((I+1) % (2*Block) == 0)
				{
					Quietest = FMath::Min(Quietest, FMath::Sqrt(WindowEnergy / (2*Block)));
					WindowEnergy = 0.;
				}
				if (I < 2 * Block) continue;
				(Shaft.bCut ? CutEnergy : FireEnergy) += Value * Value;
				++(Shaft.bCut ? CutSamples : FireSamples);
			}
		}
	}
	const double FireRms = FMath::Sqrt(FireEnergy / FMath::Max(FireSamples, 1));
	const double CutRms = FMath::Sqrt(CutEnergy / FMath::Max(CutSamples, 1));
	bOk &= Preview.CutCount == Bike.State.CutSerial && Preview.CutCount >= 20 && Preview.Skipped > 0
		&& FireRms > .05 && CutSamples > 0 && Quietest > FireRms * .30
		&& CutRms > FireRms * .45 && CutRms < FireRms * .70;
	Wav.Reset();
	SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * sizeof(int16), 1, Rate);
	bOk &= FFileHelper::SaveArrayToFile(Wav, *(Folder / TEXT("MT07Preview.wav")));
	UE_LOG(LogTemp, Display, TEXT("EngineVoice preview peak=%.4f cuts=%u rendered=%u skipped=%u RMS firing=%.4f cut=%.4f min16ms=%.4f"),
		PreviewPeak, Bike.State.CutSerial, Preview.CutCount, Preview.Skipped, FireRms, CutRms, Quietest);
	UE_LOG(LogTemp, Display, TEXT("EngineVoice ok=%d samples=%d peak=%.4f pulses1350_2s=%d pulses6000_1s=%d RMS idle=%.4f pull=%.4f overrun=%.4f stop=%.4f restart=%.4f pause=%.4f"),
		bOk, FixtureSamples, Peak, IdlePulses, PullPulses, Idle, Pull, Overrun, Stopped, Restart, Paused);
	return bOk;
}
#endif

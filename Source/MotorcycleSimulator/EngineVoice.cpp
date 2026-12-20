#include "EngineVoice.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Sound/SoundGenerator.h"
#include <atomic>

#include "AudioV2Player.h"
#include "FlintWorldFade.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Audio.h"
#include "ManualDrive.h"
#include "MT07Reference.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

// Single game-thread writer. The renderer samples once per audio block.
struct FEngineVoiceFeed
{
	EngineVoice::FRecording Recording;
	EngineVoice::FPreviewBank Bank;
	bool bAudioV2 = false;
#if WITH_DEV_AUTOMATION_TESTS
	std::atomic<bool> MixedRecording{false};
	bool bReportedMix = false;
#endif
	std::atomic<uint64> VoiceMix{0};
	void SetAudioV2(const FAudioV2Settings& Settings)
	{
		VoiceMix.store(EngineVoice::FAudioV2Player::Encode(Settings), std::memory_order_relaxed);
	}
	std::atomic<uint64> Command{0};
	std::atomic<uint64> Context{0};
	std::atomic<uint32> Revision{0};
	std::atomic<int32> Buffers{0};

	struct FSnapshot
	{
		uint64 Command = 0;
		uint32 Reset = 0;
		bool bMenu = false;
		uint8 Distress = 0;
	};

	// Preserve all shaft bits and pair the menu flag and reset generation with
	// the right frame. Never wait on a producer. If interrupted, keep one
	// more block of the last complete snapshot. Atomics are seq_cst here.
	void Publish(uint64 Packed, uint32 Reset, bool bMenu, uint8 Distress = 0)
	{
		++Revision;
		Command.store(Packed);
		// Context holds menu, 32 reset bits and 8 bits of intake distress.
		Context.store((uint64(Distress) << 33) | (uint64(Reset) << 1) | uint64(bMenu));
		++Revision;
	}

	void Read(FSnapshot& Snapshot) const
	{
		const uint32 Before = Revision.load();
		const uint64 Packed = Command.load();
		const uint64 Flags = Context.load();
		if (!(Before & 1) && Before == Revision.load())
			Snapshot = {Packed, uint32(Flags >> 1), (Flags & 1) != 0, uint8(Flags >> 33)};
	}

	static uint64 LevelBits(float Volume)
	{
		return FMath::IsFinite(Volume) ? uint64(FMath::RoundToInt(FMath::Clamp(Volume * 1000.f, 0.f, 1000.f))) << 48 : 0;
	}

	void Hold(EVoicePhase Phase, float Volume, uint32 Reset)
	{
		const uint64 Last = Command.load();
		if (Phase != EVoicePhase((Last >> 26) & 7) || uint32(Context.load() >> 1) != Reset)
		{
			// Emergency kill, park or reset during a menu. Do not synthesize
			// a switch sound or queue the old running state for resume.
			Publish(uint64(EVoicePhase::Paused) << 26, Reset, true);
		}
		else Publish((Last & ~(1023ull << 48)) | LevelBits(Volume), Reset, true, uint8(Context.load() >> 33));
	}

	void Send(float Rpm, float Throttle, float Load, EVoicePhase Phase, float Volume, bool bCut = false,
		uint32 CutSerial = 0, int32 Gear = 0, float Clutch = 0.f, float RoadMps = 0.f, uint32 Reset = 0,
		float IntakeDistress = 0.f)
	{
		auto Pack = [](float Value, float Maximum)
		{
			return FMath::IsFinite(Value) ? uint64(FMath::RoundToInt(FMath::Clamp(Value, 0.f, Maximum))) : 0ull;
		};
		const uint64 Speed = Pack(Rpm, 20000.f);
		// The low five bits of the cut count preserve a short cut that begins and ends
		// between mixer buffers. Multiple missed cuts coalesce, never queue a burst.
		// RPM needs 15 bits. Carry motion with the same gear and lever snapshot
		// so a shift cannot observe a stale speed. Ignore sub-centimetre/s jitter.
		const bool bMoving = !(FMath::Abs(RoadMps) < .01f);
		Publish(Speed | (uint64(bMoving) << 15) | (uint64(Phase) << 26) | (Pack(Throttle * 1000.f, 1000.f) << 16)
			| (uint64(FMath::Clamp(Gear,0,6)) << 29) | (Pack(Clutch * 31.f,31.f) << 43)
			| (Pack(1000.f + Load * 1000.f, 2000.f) << 32) | LevelBits(Volume)
			| (uint64(bCut) << 58) | (uint64(CutSerial & 31) << 59), Reset, false, uint8(Pack(IntakeDistress*255.f,255.f)));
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
		FEngineVoiceFeed::FSnapshot State;
		FlintAudio::FWorldFade World;
		FPlayback Playback;
#if WITH_EDITOR
		FPreviewPlayer Player;
#endif
		FAudioV2Player V2;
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
		bool bInitialized = false;
		bool bStarterExpired = false;
		float LastSample = 0.f, ResetFrom = 0.f;
		float Distress = 0.f;
		int32 ResetTail = 0;

		void ResetSource()
		{
			// Clear previous-location filter tails, one-shots and resonator
			// energy without restarting the world envelope or touching PCM.
			World.ClearHistory();
			// A live recovery can interrupt a full-amplitude exhaust pulse.
			// Ease the final sample to zero over the new source's 4 ms attack.
			ResetFrom = LastSample;
			Distress = 0.f;
			ResetTail = FMath::RoundToInt(.004f * Rate);
			bStarterExpired = false;
			Playback = {};
			V2 = FAudioV2Player(Rate);
#if WITH_EDITOR
			Player = {};
#endif
			for (FMode* Mode : {&Chest,&Pipe,&Header,&Intake,&SnarlMode,&Bark,&Tick})
				Mode->X = Mode->Y = 0.f;
			Gain = Pressure = Breath = StrokeStrength = Air = Wind = DC = Floor = 0.f;
			bSilent = true;
		}

	public:
#if WITH_DEV_AUTOMATION_TESTS
		bool HasTransient() const
		{
			return V2.Shift >= 0. || V2.Lever >= 0. || Playback.bCaught || Playback.bStopping || CutSeconds > 0.f;
		}
#endif
#if WITH_EDITOR
		float PreviewBlend() const { return Feed->bAudioV2 ? V2.Blend : Player.Blend; }
#endif
		uint32 Pulses = 0;
		uint32 CutCount = 0, Skipped = 0;

		FGenerator(TSharedRef<FEngineVoiceFeed, ESPMode::ThreadSafe> InFeed, float InRate)
			: Feed(InFeed), Rate(FMath::Max(InRate, 8000.f)),
			World(int32(Rate),true), V2(Rate),
			Chest(Rate, 73.f, .016f), Pipe(Rate, 163.f, .008f), Header(Rate, 262.f, .0045f),
			Intake(Rate, 420.f, .0028f), SnarlMode(Rate, 710.f, .0017f),
			Bark(Rate, 1390.f, .00125f), Tick(Rate, 2610.f, .0011f),
			TurbulenceScale(FMath::Sqrt(48000.f / Rate)) {}

		virtual int32 GetNumChannels() const override { return 1; }

		virtual int32 OnGenerateAudio(float* Out, int32 Count) override
		{
			const auto Old = State;
			Feed->Read(State);
			const uint64 Cmd = State.Command;
			const float NewRpm = float(Cmd & 0x7fff);
			const float NewThrottle = .001f * float((Cmd >> 16) & 1023);
			const auto Phase = EVoicePhase((Cmd >> 26) & 7);
			const float WetTarget = Phase == EVoicePhase::Running ? float(State.Distress)/255.f : 0.f;
			const bool bResume = Old.bMenu && !State.bMenu;
			const bool bReset = bInitialized && Old.Reset != State.Reset;
			bInitialized = true;
			if (bReset) ResetSource();
			// Diagnostic hard pauses keep the original short gain ramp. A
			// title return from map/pause must never reopen a hidden world.
			if (State.bMenu || Phase != EVoicePhase::Paused) World.SetAudible(!State.bMenu);
			if (Phase != EVoicePhase::Cranking) bStarterExpired = false;
			if (bResume)
			{
				// Input gates can clear a held lever. Prime the event detector
				// with the new controls instead of emitting a false release.
				V2.PreviousGear = -1;
				LastCut = uint32(Cmd >> 59);
				bCutting = false;
				CutSeconds = ReturnKick = 0.f;
				if (Phase == EVoicePhase::Killed || Phase == EVoicePhase::Stopped)
					Playback.Select(EVoicePhase::Paused);
			}
			Playback.Select(Phase);
			// Bits 43–47 are lever position, outside the 11-bit signed-load encoding.
			const float NewLoad = .001f * float((Cmd >> 32) & 0x7ff) - 1.f;
			const float Volume = .001f * float((Cmd >> 48) & 1023);
			const bool bCut = ((Cmd >> 58) & 1) != 0;
			const uint32 Serial = uint32(Cmd >> 59);
			if (Feed->bAudioV2)
				V2.BeginBlock(Feed->VoiceMix.load(std::memory_order_relaxed), int32((Cmd >> 29)&7),
					float((Cmd >> 43)&31)/31.f, Phase == EVoicePhase::Running && Volume > 0.f, (Cmd & (1ull << 15)) != 0);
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
				// A frozen cranking command cannot extend the starter indefinitely.
				if (State.bMenu && Phase == EVoicePhase::Cranking && Playback.Time >= .30) bStarterExpired = true;
				const float NewGain = Playback.HasSound() && !bStarterExpired ? Volume : 0.f;
				Gain += (NewGain - Gain) * (200.f / Rate);
				if (NewGain == 0.f && Gain < .00001f)
				{
					Gain = 0.f;
					bSilent = true;
					Playback.Last = Playback.From = 0.f;
					// Muted events must not play late when the level is restored.
					if (Volume == 0.f)
					{
						if (Phase == EVoicePhase::Cranking) bStarterExpired = true;
						Playback.Select(EVoicePhase::Paused);
					}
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
				float Dry = Mix / FMath::Sqrt(1.f + Mix * Mix);
				if (Feed->bAudioV2)
					Dry = V2.Mix(Feed->Bank, Dry, Rpm, Throttle, Load, Rate, Phase == EVoicePhase::Running,
						bSkip, Body, Growl * Bite, Mechanical + .014f * Edge * Rev, Stroke);
#if WITH_EDITOR
				else if (!Feed->Bank.Loops.IsEmpty())
					Dry = Player.Mix(Feed->Bank, Dry, Rpm, Throttle, Load, Rate, Phase == EVoicePhase::Running && !bSkip);
#endif
				Out[I] = Gain * Playback.Mix(Feed->Recording, Dry, Rpm, Throttle, Rate);
				// Follow combustion misses on the actual voice, including recorded
				// idle. Release the attenuation smoothly into the shutdown tail.
				if (WetTarget > 0.f || Distress > 0.f)
				{
					Distress += (WetTarget - Distress) * (110.f / Rate);
					if (Distress < .00001f) Distress = 0.f;
					Out[I] *= 1.f - .76f * Distress;
				}
			}
			// Include recorded ignition, V2 events, fallback and silent blocks.
			// In a settled ride Process is exactly unity.
			for (int32 I = 0; I < Count; ++I)
				Out[I] = World.Process(Out[I]);
			for (int32 I = 0; I < Count && ResetTail > 0; ++I)
				Out[I] = FMath::Lerp(Out[I], ResetFrom, float(--ResetTail) / FMath::RoundToInt(.004f * Rate));
			if (Count) LastSample = Out[Count-1];
#if WITH_DEV_AUTOMATION_TESTS
			if (Feed->bAudioV2 && V2.Blend > .01f)
				Feed->MixedRecording.store(true, std::memory_order_relaxed);
#endif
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
	bool bCut, uint32 CutSerial, int32 Gear, float Clutch, float RoadMps, uint32 ResetCount, float IntakeDistress)
{
	if (!Wave)
	{
		if (Volume <= 0.f || !FApp::CanEverRenderAudio() || !GetWorld() || !GetWorld()->AllowAudioPlayback()) return;
		Wave = NewObject<UEnginePulseWave>(this);
		Wave->Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		const bool bLoaded = Wave->Feed->Recording.Load();
		UE_LOG(LogTemp, Display, TEXT("EngineVoice local recording=%d"), bLoaded);
		bool bUseBank = FAudioV2Settings::IsRequested();
#if WITH_EDITOR
		bUseBank |= FParse::Param(FCommandLine::Get(), TEXT("MT07Preview"));
#endif
		if (bUseBank)
		{
			FString Folder;
			const bool bReady = Wave->Feed->Bank.Load(Folder);
			Wave->Feed->bAudioV2 = bReady && FAudioV2Settings::IsRequested();
			if (Wave->Feed->bAudioV2)
			{
				const auto& Mix = FAudioV2Settings::Get();
				Wave->Feed->SetAudioV2(Mix);
				UE_LOG(LogTemp, Display, TEXT("EngineVoice V2 enabled=%d"), Mix.bEnabled);
			}
			UE_LOG(LogTemp, Display, TEXT("EngineVoice optional preview=%d loops=%d"), bReady, Wave->Feed->Bank.Loops.Num());
		}
		Wave->NumChannels = 1;
		Wave->SetSampleRate(48000);
		Wave->Duration = INDEFINITELY_LOOPING_DURATION;
		Wave->bLooping = true;
		Wave->bCanProcessAsync = true;
		Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		Wave->Feed->Send(Rpm, Throttle, Load, Phase, Volume, bCut, CutSerial, Gear, Clutch, RoadMps, ResetCount, IntakeDistress);
		Player = UGameplayStatics::SpawnSound2D(this, Wave);
		return;
	}
	if (Wave->Feed->bAudioV2)
	{
		Wave->Feed->SetAudioV2(FAudioV2Settings::Get());
#if WITH_DEV_AUTOMATION_TESTS
		if (!Wave->Feed->bReportedMix && Wave->Feed->MixedRecording.load(std::memory_order_relaxed))
		{
			Wave->Feed->bReportedMix = true;
			UE_LOG(LogTemp, Display, TEXT("EngineVoice V2 recorded layer active"));
		}
#endif
	}
	Wave->Feed->Send(Rpm, Throttle, Load, Phase, Volume, bCut, CutSerial, Gear, Clutch, RoadMps, ResetCount, IntakeDistress);
}

void UEngineVoice::HoldForMenu(EVoicePhase ShaftPhase, float Volume, uint32 ResetCount)
{
	if (!Wave) return;
	if (Wave->Feed->bAudioV2) Wave->Feed->SetAudioV2(FAudioV2Settings::Get());
	Wave->Feed->Hold(ShaftPhase, Volume, ResetCount);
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
#include "EngineMenuVerification.inl"
#if WITH_EDITOR
#include "AudioV2Verification.inl"

	// Original midrange comparison. Both renders use the same drivetrain trace.
	static bool ComparePreview()
	{
		constexpr int32 Rate = 48000, Block = Rate / 60;
		auto A = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		auto B = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
		FString Folder;
		if (!B->Bank.Load(Folder)) return false;
		const bool bRecorded = A->Recording.Load();
		B->Recording = A->Recording;
		float Left[Block], Right[Block];
		FRiderCommands Rider;
		Rider.bValid = true;
		{
			// A fresh pair, so no ignition lead-in is spliced into the road comparison.
			FGenerator Reference(A, Rate), Test(B, Rate);
			FManualDrive Ignition;
			Ignition.ResetOff();
			const ERiderEvent Start[] = { ERiderEvent::Start }, Kill[] = { ERiderEvent::Kill };
			for (int32 Step = 0; Step < 480; ++Step)
			{
				if (Step == 12) Ignition.Step(0., Rider, Start);
				else if (Step == 390) Ignition.Step(0., Rider, Kill);
				else Ignition.Step(0., Rider);
				A->Send(float(Ignition.State.Rpm), 0.f, 0.f, PhaseOf(Ignition.State), .65f);
				B->Command.store(A->Command.load());
				Reference.OnGenerateAudio(Left, Block/2);
				Test.OnGenerateAudio(Right, Block/2);
				if (FMemory::Memcmp(Left, Right, sizeof(float)*Block/2)) return false;
			}
		}

		double Low = 8500., High = 2400.;
		for (const auto& Loop : B->Bank.Loops)
		{
			Low = FMath::Min(Low, double(Loop.Rpm));
			High = FMath::Max(High, double(Loop.Rpm));
		}
		FManualDrive Bike;
		auto& S = Bike.State;
		S.Gear = High < 4800. ? 4 : 3;
		// Exercise the overlap at lift as well as steady throttle. A wider sweep
		// would put the transition outside the recorded pull and overrun band.
		S.Rpm = FMath::Min(Low * 1.02, .5 * (Low + High));
		const double LiftAt = FMath::Min(Low * 1.12, 8900.);
		S.Omega = S.Rpm * UE_DOUBLE_PI / 30.;
		const double K = MT07::RadPerMetre(S.Gear);
		double Speed = S.Omega / K;
		const double Resistance = (MT07::CurbKg + Bike.Settings.RiderKg) * 9.81 * MT07::Rolling
			+ .5 * 1.225 * MT07::CdAreaM2 * Speed * Speed;
		const double Drag = FEngineParameters::DragNm(S.Rpm);
		const float Steady = float((Drag + Resistance / (K * MT07::Efficiency)) /
			(Drag + FEngineParameters{}.FullThrottleNm(S.Rpm)));
		FGenerator Current(A, Rate), Candidate(B, Rate);
		TArray<int16> Original, Changed;
		FString Trace(TEXT("seconds,event,rpm,throttle,gear,load,clutch,blend\n"));
		int32 Lift = -1, Pull = -1;
		float MaxBlend = 0.f;
		for (int32 Frame = 0; Frame < 16*60; ++Frame)
		{
			if (Lift < 0 && Frame > 120 && (S.Rpm >= LiftAt || Frame >= 330)) Lift = Frame;
			if (Lift >= 0 && Pull < 0 && (S.Rpm <= Low * .85 || Frame >= Lift + 360)) Pull = Frame;
			if (Pull >= 0 && Frame >= Pull + 240) break;
			Rider.Throttle = Frame < 120 ? Steady : Lift < 0 ? .48f : 0.f;
			Rider.Clutch = Pull < 0 ? 0.f : FMath::Min(1.f, (Frame - Pull + 1) / 4.5f);
			for (int32 Step = 0; Step < 2; ++Step) Speed = Bike.Step(Speed, Rider);
			if (!S.bRunning || (Lift >= 0 && Pull < 0 && (!S.bLocked || S.ClutchNm >= 0.))) return false;
			const float Load = float(S.ClutchNm/68.);
			A->Send(float(S.Rpm), Rider.Throttle, Load, PhaseOf(S), .65f, S.bCut, S.CutSerial);
			B->Command.store(A->Command.load());
			Current.OnGenerateAudio(Left, Block);
			Candidate.OnGenerateAudio(Right, Block);
			MaxBlend = FMath::Max(MaxBlend, Candidate.PreviewBlend());
			const TCHAR* Event = Frame < 120 ? TEXT("steady") : Lift < 0 ? TEXT("pull") : Pull < 0 ? TEXT("lift") : TEXT("clutch");
			Trace += FString::Printf(TEXT("%.6f,%s,%.3f,%.5f,%d,%.5f,%.5f,%.5f\n"), Frame/60., Event,
				S.Rpm, Rider.Throttle, S.Gear, Load, Rider.Clutch, Candidate.PreviewBlend());
			for (int32 I = 0; I < Block; ++I)
			{
				if (!(FMath::Abs(Left[I]) < 1.f && FMath::Abs(Right[I]) < 1.f)) return false;
				Original.Add(int16(FMath::RoundToInt(Left[I] * 32767.f)));
				Changed.Add(int16(FMath::RoundToInt(Right[I] * 32767.f)));
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EngineVoice A/B recorded=%d ignitionIdentical=1 loops=%d peakBlend=%.3f lift=%.3fs clutch=%.3fs samples=%d"),
			bRecorded, B->Bank.Loops.Num(), MaxBlend, Lift/60., Pull/60., Original.Num());
		if (MaxBlend < .05f || Pull <= Lift || S.ClutchNm != 0. || Original == Changed) return false;
		auto Write = [&](const TCHAR* Name, const TArray<int16>& PCM)
		{
			TArray<uint8> Wav;
			SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num()*sizeof(int16), 1, Rate);
			return FFileHelper::SaveArrayToFile(Wav, *(Folder / Name), &IFileManager::Get(), FILEWRITE_NoReplaceExisting);
		};
		return Write(TEXT("Current.wav"), Original) && Write(TEXT("Candidate.wav"), Changed) &&
			FFileHelper::SaveStringToFile(Trace, *(Folder / TEXT("Trace.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), FILEWRITE_NoReplaceExisting);
	}
#endif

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

bool VerifyCrashEngineVoice()
{
	// Same shaft trajectory and source, with/without intake modulation.
	// Include the actual recorded idle and shutdown when locally available.
	constexpr int32 Rate=48000, Block=Rate/120;
	auto Feed=MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
	const bool Local=Feed->Recording.Load();
	Feed->Send(1350.f,0.f,0.f,EVoicePhase::Running,.5f,false,0,0,0.f,0.f,MAX_uint32,.5f);
	Feed->Hold(EVoicePhase::Running,.5f,MAX_uint32);
	FEngineVoiceFeed::FSnapshot Held;
	Feed->Read(Held);
	if (Held.Reset!=MAX_uint32 || !Held.bMenu || Held.Distress!=128) return false;
	EngineVoice::FGenerator Wet(Feed,Rate), Dry(Feed,Rate);
	FManualDrive Model;
	Model.CommitCrash();
	double Damped=0., Reference=0., Tail=0., Late=0.;
	for (int32 I=0; I<210; ++I)
	{
		Model.StepCrash(FQuat::Identity,I<60 ? 0. : .3);
		const auto& S=Model.State;
		auto Send=[&](float Loss)
		{
			Feed->Send(float(S.Rpm),0.f,0.f,EngineVoice::PhaseOf(S),.6f,false,0,0,0.f,0.f,0,Loss);
		};
		float A[Block], B[Block];
		Send(S.IntakeDistress);
		Wet.OnGenerateAudio(A,Block);
		Send(0.f);
		Dry.OnGenerateAudio(B,Block);
		for (int32 J=0; J<Block; ++J)
		{
			if (!FMath::IsFinite(A[J]) || FMath::Abs(A[J])>=1.f || (I<60 && A[J]!=B[J])) return false;
			if (S.bRunning && I>=65)
			{
				Damped+=A[J]*A[J];
				Reference+=B[J]*B[J];
			}
			if (S.bKilled) Tail+=A[J]*A[J];
			if (I>=180) Late+=A[J]*A[J];
		}
	}
	UE_LOG(LogTemp,Display,TEXT("CrashEngine voice local=%d wetEnergy=%.5f dryEnergy=%.5f tail=%.5f late=%.8f"),
		int(Local),Damped,Reference,Tail,Late);
	return Damped>0. && Damped<.9*Reference && Tail>.001 && Late<1.e-8;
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
	bOk &= EngineVoice::VerifyMenuTransition();
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(), TEXT("MT07Compare")))
		bOk &= FAudioV2Settings::IsRequested() ? EngineVoice::CompareAudioV2() : EngineVoice::ComparePreview();
#endif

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

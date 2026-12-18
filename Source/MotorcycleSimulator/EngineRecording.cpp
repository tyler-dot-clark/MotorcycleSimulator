#include "EngineRecording.h"
#include "ManualDrive.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace EngineVoice
{
	constexpr int32 SourceRate = 48000;
	constexpr int32 CatchStart = 14400, IdleStart = SourceRate, TailStart = 168000, EndFrame = 192000;

	EVoicePhase PhaseOf(const FManualState& Shaft)
	{
		if (Shaft.bRunning) return EVoicePhase::Running;
		if (Shaft.CrankSteps > 0) return EVoicePhase::Cranking;
		return Shaft.bKilled ? EVoicePhase::Killed : EVoicePhase::Stopped;
	}

	bool FRecording::Load()
	{
		// Exact canonical PCM header emitted by PrepareEngineAudio.py, never
		// attempt a general WAV decode in the callback.
		const FString Path = FPaths::ProjectSavedDir() / TEXT("EngineAudio/MT07-v1.wav");
		constexpr int32 Bytes = EndFrame * sizeof(int16);
		if (IFileManager::Get().FileSize(*Path) != Bytes + 44) return false;
		TArray<uint8> Wav;
		if (!FFileHelper::LoadFileToArray(Wav,*Path) || Wav.Num() != Bytes + 44) return false;
		const uint8* P = Wav.GetData();
		const auto Word = [P](int32 Offset)
		{
			uint32 Value;
			FMemory::Memcpy(&Value, P + Offset, 4);
			return Value;
		};
		if (FMemory::Memcmp(P,"RIFF",4) || Word(4) != Bytes+36 || FMemory::Memcmp(P+8,"WAVEfmt ",8)
			|| Word(16) != 16 || Word(20) != 0x00010001 || Word(24) != SourceRate
			|| Word(28) != SourceRate*2 || Word(32) != 0x00100002 || FMemory::Memcmp(P+36,"data",4)
			|| Word(40) != Bytes) return false;
		PCM.SetNumUninitialized(EndFrame);
		FMemory::Memcpy(PCM.GetData(), P + 44, Bytes);
		return true;
	}

	float FRecording::Read(double Index, int32 End, int32 Next) const
	{
		const int32 I = int32(Index);
		if (I >= End) return 0.f;
		return FMath::Lerp(float(PCM[I]),float(PCM[I+1 == End ? Next : I+1]),float(Index-I)) / 32768.f;
	}

	void FPlayback::Select(EVoicePhase NewPhase)
	{
		if (NewPhase == Phase) return;
		bCaught = NewPhase == EVoicePhase::Running && Phase == EVoicePhase::Cranking;
		bStopping = Phase == EVoicePhase::Running &&
			(NewPhase == EVoicePhase::Killed || NewPhase == EVoicePhase::Stopped);
		From = Last;
		Time = 0.;
		Phase = NewPhase;
	}

	bool FPlayback::HasSound() const
	{
		return Phase == EVoicePhase::Running || Phase == EVoicePhase::Cranking ||
			(bStopping && Time < (Phase == EVoicePhase::Killed ? .5 : .16));
	}

	float FPlayback::Mix(const FRecording& Recording, float Dry, float Rpm, float Throttle, float Rate)
	{
		const bool bLocal = !Recording.PCM.IsEmpty();
		const float T = float(Time);
		const double Frame = Time * SourceRate;
		float Result = 0.f;
		if (Phase == EVoicePhase::Cranking)
		{
			// One starter burst per accepted crank. Never fabricate a successful start.
			if (bLocal) Result = Recording.Read(Frame,CatchStart,0);
			else
			{
				const float Shaft = 2.f * UE_PI * (1530.f*T + 1020.f*T*T) + 6.f*FMath::Sin(42.f*T);
				Result = (.12f + .045f*FMath::Cos(42.f*T)) * FMath::Sin(Shaft)
					+ .13f*FMath::Sin(410.f*T)*FMath::Exp(-16.f*T);
			}
			Result *= 1.32f; // +2.4 dB for the starter only.
		}
		else if (Phase == EVoicePhase::Running)
		{
			Result = Dry;
			const float Window = FMath::Clamp((Rpm-750.f)/450.f,0.f,1.f)
				* FMath::Clamp((2200.f-Rpm)/700.f,0.f,1.f)
				* FMath::Clamp(1.f-4.f*Throttle,0.f,1.f);
			if (bLocal)
			{
				// One loop contains 36 two-turn cycles. Keep it phase-continuous
				// through idle wander, then let the synthesized exhaust take over.
				IdleWeight += (.89f * Window - IdleWeight) * (65.f/Rate);
				const float Idle = Recording.Read(IdleStart + IdleIndex,TailStart,IdleStart);
				IdleIndex += (SourceRate / double(Rate)) * FMath::Clamp(Rpm / 1728.f,.4f,1.4f);
				if (IdleIndex >= TailStart-IdleStart) IdleIndex -= TailStart-IdleStart;
				Result = Dry * FMath::Sqrt(1.f-IdleWeight*IdleWeight) + Idle * IdleWeight;
			}
			Result *= 1.f + .26f * Window; // +2 dB at settled idle on either voice.
			if (bCaught && T < .7f)
			{
				// A throttle blip or immediate launch should override the start tail.
				const float Weight = FMath::Clamp((.68f-T)/.40f,0.f,1.f)
					* FMath::Clamp((2600.f-Rpm)/900.f,0.f,1.f) * FMath::Clamp(1.f-2.f*Throttle,0.f,1.f);
				if (bLocal) Result = FMath::Lerp(Result, Recording.Read(CatchStart+Frame,IdleStart,CatchStart), Weight);
				else Result *= 1.f + .85f*Weight*FMath::Exp(-5.f*T);
			}
		}
		else if (bStopping)
		{
			// A stalled shaft gets a short compression tail. The recorded switch
			// and spin-down belong only to deliberate engine shutdown.
			if (bLocal && Phase == EVoicePhase::Killed) Result = Recording.Read(TailStart+Frame,EndFrame,TailStart);
			else Result = .26f * FMath::Exp(-34.f*T) * FMath::Sin(2.f*UE_PI*T*(94.f-90.f*T));
		}
		Time += 1./Rate;
		Last = FMath::Lerp(From, FMath::Clamp(Result,-.985f,.985f),FMath::Min(1.f,T*250.f));
		return Last;
	}
}

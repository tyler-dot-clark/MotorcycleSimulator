#pragma once

// Optional local bank for the Editor and personal standalone ride. Private samples are never assets or cook inputs.
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace EngineVoice
{
	struct FPreviewBank
	{
		static constexpr int32 MaxLoops = 24;
		struct FLoop
		{
			FRecording Samples;
			float Rpm, Load, Gain;

			bool ReadPCM(const FString& Path)
			{
				// Only canonical mono PCM16, 48 kHz, 100 ms to two seconds.
				const int64 Size = IFileManager::Get().FileSize(*Path);
				if (Size < 44 + 9600 || Size > 44 + 192000 || Size % 2) return false;
				TArray<uint8> Bytes;
				if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() != Size) return false;
				auto Word = [&](int32 Offset)
				{
					uint32 Value;
					FMemory::Memcpy(&Value, Bytes.GetData()+Offset, 4);
					return Value;
				};
				if (FMemory::Memcmp(Bytes.GetData(),"RIFF",4) || Word(4) != Size-8 ||
					FMemory::Memcmp(Bytes.GetData()+8,"WAVEfmt ",8) || Word(16) != 16 ||
					Word(20) != 0x00010001 || Word(24) != 48000 || Word(28) != 96000 ||
					Word(32) != 0x00100002 || FMemory::Memcmp(Bytes.GetData()+36,"data",4) ||
					Word(40) != Size-44) return false;
				Samples.PCM.SetNumUninitialized((Bytes.Num()-44)/2);
				FMemory::Memcpy(Samples.PCM.GetData(), Bytes.GetData()+44, Bytes.Num()-44);
				return true;
			}
		};
		TArray<FLoop> Loops;
		FLoop Shift{}, Lever{};

		// Called once on the game thread before publishing the feed. Never accept arbitrary paths.
		bool Load(FString& Folder)
		{
			FString Session;
			if (!FParse::Value(FCommandLine::Get(), TEXT("-MT07Session="), Session) ||
				Session.IsEmpty() || Session.Len() > 64) return false;
			for (TCHAR C : Session)
				if (!(C >= '0' && C <= '9') && !(C >= 'a' && C <= 'z') &&
					!(C >= 'A' && C <= 'Z') && C != '-' && C != '_') return false;
			Folder = FPaths::ProjectSavedDir() / TEXT("EngineAudio/Review") / Session;
			const FString Bank = Folder / TEXT("Bank");
			const bool bV2 = FParse::Param(FCommandLine::Get(), TEXT("MT07AudioV2"));
			const FString Manifest = Bank / (bV2 ? TEXT("v2.csv") : TEXT("manifest.csv"));
			TArray<FString> Rows;
			if (IFileManager::Get().FileSize(*Manifest) > 4096 ||
				!FFileHelper::LoadFileToStringArray(Rows, *Manifest) || Rows.IsEmpty() || Rows.Num() > (bV2 ? MaxLoops : 6)) return false;
			TArray<FLoop> Pending;
			uint32 Used = 0;
			for (const FString& Row : Rows)
			{
				// slot,rpm,signed load (-1..1),linear gain. Slot is the numeric WAV basename.
				TArray<FString> Columns;
				if (Row.ParseIntoArray(Columns, TEXT(","), false) != 4) return false;
				for (const FString& Field : Columns) if (!Field.IsNumeric()) return false;
				const int32 Slot = FCString::Atoi(*Columns[0]);
				if (Slot < 1 || Slot > (bV2 ? MaxLoops : 6) || Columns[0] != FString::FromInt(Slot) || (Used & (1u << Slot))) return false;
				Used |= 1u << Slot;
				FLoop& Loop = Pending.AddDefaulted_GetRef();
				Loop.Rpm = FCString::Atof(*Columns[1]);
				Loop.Load = FCString::Atof(*Columns[2]);
				Loop.Gain = FCString::Atof(*Columns[3]);
				if (!(Loop.Rpm >= (bV2 ? 1700.f : 2400.f) && Loop.Rpm <= (bV2 ? 10800.f : 8500.f) && FMath::Abs(Loop.Load) <= 1.f &&
					Loop.Gain > 0.f && Loop.Gain <= 4.f) ||
					!Loop.ReadPCM(Bank / (Columns[0] + TEXT(".wav")))) return false;
			}
			if (bV2 && (!Shift.ReadPCM(Bank / TEXT("Shift.wav")) || !Lever.ReadPCM(Bank / TEXT("Lever.wav")))) return false;
			Loops = MoveTemp(Pending);
			return true;
		}
	};

	struct FPreviewPlayer
	{
		double Frames[FPreviewBank::MaxLoops]{};
		float Weights[FPreviewBank::MaxLoops]{};
		float Blend = 0.f;

		float Mix(const FPreviewBank& Bank, float Dry, float Rpm, float Throttle, float Load, float Rate, bool bRunning)
		{
			// No free-rev substitution. Fade out through the clutch, idle and limiter.
			const float Coupled = FMath::SmoothStep(.003f, .02f, FMath::Abs(Load));
			const float Gate = bRunning ? Coupled * FMath::SmoothStep(2200.f, 2400.f, Rpm) *
				(1.f - FMath::SmoothStep(8500.f, 9300.f, Rpm)) : 0.f;
			float Sum = 0.f, Energy = 0.f;
			for (int32 I = 0; I < Bank.Loops.Num(); ++I)
			{
				const auto& Loop = Bank.Loops[I];
				const float Ratio = Rpm / Loop.Rpm;
				const float Band = 1.f - FMath::SmoothStep(.06f, .22f, FMath::Abs(1.f - Ratio));
				float Match;
				if (Loop.Load < 0.f)
					Match = FMath::SmoothStep(0.f, FMath::Max(.06f, -.75f*Loop.Load), -Load) * (1.f - Throttle);
				else if (Loop.Load > 0.f)
					Match = FMath::SmoothStep(0.f, FMath::Max(.12f, .8f*Loop.Load), Load) * FMath::SmoothStep(.05f, .4f, Throttle);
				else
					Match = FMath::SmoothStep(0.f, .025f, Load) * (1.f - FMath::SmoothStep(.2f, .5f, Load)) *
						(1.f - FMath::SmoothStep(.32f, .65f, Throttle));

				// Keep time even between fades. All cursor and envelope storage belongs to this generator.
				double& Index = Frames[I];
				const int32 End = Loop.Samples.PCM.Num();
				float& Weight = Weights[I];
				Weight += (Gate * Band * Match - Weight) * (60.f / Rate);
				if (Weight < .00001f) Weight = 0.f;
				if (Weight > 0.f)
				{
					Sum += Weight * Loop.Gain * Loop.Samples.Read(Index, End, 0);
					Energy += Weight * Weight;
				}
				Index += Ratio * (48000. / Rate);
				if (Index >= End) Index -= End;
			}
			const float Scale = .78f / FMath::Sqrt(FMath::Max(1.f, Energy));
			Blend = Scale * FMath::Sqrt(Energy);
			return Blend > 0.f ? Dry * FMath::Sqrt(1.f - Blend*Blend) + Scale * Sum : Dry;
		}
	};
}

#include "TuningStore.h"

#include "Algo/AllOf.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include <charconv>

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace TuningStore
{
const TCHAR* ModelId(ETuningSchema Schema)
{
	if (Schema == ETuningSchema::BalanceV5) return TEXT("mt07-us-2019-balance");
	if (Schema == ETuningSchema::WheelsV4) return TEXT("mt07-us-2019-wheels");
	return Schema == ETuningSchema::ManualV3 ? TEXT("mt07-us-2019-manual") : TEXT("mt07-us-2019");
}
constexpr int32 MaxNotes = 4096;
constexpr int64 MaxFileBytes = 256 * 1024;

bool IsValidName(const FString& Name, bool bSession = false)
{
	if (Name.IsEmpty() || Name.Equals(TEXT("Factory"), ESearchCase::IgnoreCase)
		|| Name.Equals(TEXT("Last session"), ESearchCase::IgnoreCase))
	{
		return bSession;
	}
	if (Name.Len() > 48 || Name != Name.TrimStartAndEnd())
	{
		return false;
	}
	for (TCHAR C : Name)
	{
		if (!((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9')
			|| C == ' ' || C == '-' || C == '_'))
		{
			return false;
		}
	}
	const FString Upper = Name.ToUpper();
	const bool bDevice = Upper.Len() == 4 && (Upper.StartsWith(TEXT("COM")) || Upper.StartsWith(TEXT("LPT")))
		&& FChar::IsDigit(Upper[3]);
	return !bDevice && Upper != TEXT("CON") && Upper != TEXT("PRN") && Upper != TEXT("AUX") && Upper != TEXT("NUL");
}

bool Publish(const FString& Path, const FString& Text, bool bOverwrite, FString& Error)
{
	IFileManager& Files = IFileManager::Get();
	if (!bOverwrite && Files.FileExists(*Path))
	{
		Error = TEXT("This preset already exists. Confirm overwrite or choose another name.");
		return false;
	}
	const FString Directory = FPaths::GetPath(Path);
	if (!Files.MakeDirectory(*Directory, true))
	{
		Error = TEXT("Could not create the tuning folder.");
		return false;
	}
	const FString Temp = FPaths::CreateTempFilename(*Directory, TEXT("Tuning-"));
	if (FFileHelper::SaveStringToFile(Text, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&Files, FILEWRITE_NoReplaceExisting) && Files.FileSize(*Temp) <= MaxFileBytes)
	{
#if PLATFORM_WINDOWS
		// IFileManager::Move with replacement deletes the destination first. Keep it intact on failure.
		const FString From = Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
		const FString To = Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
		if (::MoveFileExW(*From, *To, bOverwrite ? MOVEFILE_REPLACE_EXISTING : 0))
#else
		if (Files.Move(*Path, *Temp, bOverwrite))
#endif
		{
			return true;
		}
	}
	Files.Delete(*Temp);
	Error = TEXT("Could not save tuning. Check folder access and free space.");
	return false;
}

void WriteValues(TJsonWriter<>& Writer, FStringView Field, const TMap<FString, float>& Values)
{
	Writer.WriteObjectStart(Field);
	for (const auto& Pair : Values)
	{
		// Shortest round-tripping decimal for a finite float. UE's default %g truncates at six digits.
		char Number[32] = {};
		const auto Decimal = std::to_chars(Number, Number + sizeof(Number) - 1, Pair.Value);
		check(Decimal.ec == std::errc{});
		Writer.WriteRawJSONValue(Pair.Key, StringCast<TCHAR>(Number).Get());
	}
	Writer.WriteObjectEnd();
}

bool Write(ETuningSchema Schema, const FString& Path, const FTuningPreset& Preset, const TMap<FString, float>* Defaults,
	bool bOverwrite, FString& Error)
{
	Error.Reset();
	if (Preset.Notes.Len() > MaxNotes || Preset.Values.IsEmpty() || (Defaults && Defaults->Num() != Preset.Values.Num()))
	{
		Error = TEXT("Check tuning settings and notes length (maximum 4096 characters).");
		return false;
	}
	TMap<FString, float> Changed;
	for (const auto& Pair : Preset.Values)
	{
		const float* Default = Defaults ? Defaults->Find(Pair.Key) : nullptr;
		if (Pair.Key.IsEmpty() || !FMath::IsFinite(Pair.Value) || (Defaults && (!Default || !FMath::IsFinite(*Default))))
		{
			Error = TEXT("A tuning value or its default is invalid.");
			return false;
		}
		if (Default && !FMath::IsNearlyEqual(*Default, Pair.Value))
		{
			Changed.Add(Pair.Key, Pair.Value);
		}
	}

	FString Text;
	const auto Writer = TJsonWriterFactory<>::Create(&Text);
	Writer->WriteObjectStart();
	Writer->WriteValue(TEXT("Version"), static_cast<int32>(Schema));
	if (Schema != ETuningSchema::LegacyV1) Writer->WriteValue(TEXT("Model"), FString(ModelId(Schema)));
	Writer->WriteValue(TEXT("SavedUtc"), FDateTime::UtcNow().ToIso8601());
	Writer->WriteValue(TEXT("Name"), Preset.Name);
	Writer->WriteValue(TEXT("Notes"), Preset.Notes);
	WriteValues(*Writer, TEXT("Values"), Preset.Values);
	if (Defaults)
	{
		WriteValues(*Writer, TEXT("Defaults"), *Defaults);
		WriteValues(*Writer, TEXT("Changed"), Changed);
	}
	Writer->WriteObjectEnd();
	if (!Writer->Close())
	{
		Error = TEXT("Could not encode tuning data.");
		return false;
	}
	return Publish(Path, Text, bOverwrite, Error);
}

bool ReadValues(const FJsonObject& Root, FStringView Field, TMap<FString, float>& Out)
{
	const TSharedPtr<FJsonObject>* Object;
	if (!Root.TryGetObjectField(Field, Object))
	{
		return false;
	}
	for (const auto& Pair : (*Object)->Values)
	{
		float Number;
		if (Pair.Key.IsEmpty() || Pair.Value->Type != EJson::Number
			|| !Pair.Value->TryGetNumber(Number) || !FMath::IsFinite(Number))
		{
			return false;
		}
		Out.Add(FString(*Pair.Key), Number);
	}
	return true;
}

bool Read(ETuningSchema Schema, const FString& Path, const FString* ExpectedName, FTuningPreset& Out, FString& Error)
{
	const int64 Size = IFileManager::Get().FileSize(*Path);
	FString Text;
	if (Size <= 0 || Size > MaxFileBytes || !FFileHelper::LoadFileToString(Text, *Path))
	{
		Error = TEXT("Tuning file is missing, empty, too large or unreadable.");
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	FTuningPreset Candidate;
	double FileVersion;
	FString Timestamp, Model;
	FDateTime Saved;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root
		|| !Root->HasTypedField<EJson::Number>(TEXT("Version"))
		|| !Root->TryGetNumberField(TEXT("Version"), FileVersion) || FileVersion != static_cast<int32>(Schema)
		|| (Schema != ETuningSchema::LegacyV1 && (!Root->TryGetStringField(TEXT("Model"), Model) || Model != ModelId(Schema)))
		|| !Root->HasTypedField<EJson::String>(TEXT("SavedUtc"))
		|| !Root->TryGetStringField(TEXT("SavedUtc"), Timestamp) || !FDateTime::ParseIso8601(*Timestamp, Saved)
		|| !Root->HasTypedField<EJson::String>(TEXT("Name")) || !Root->TryGetStringField(TEXT("Name"), Candidate.Name)
		|| !IsValidName(Candidate.Name, !ExpectedName)
		|| (ExpectedName && !Candidate.Name.Equals(*ExpectedName, ESearchCase::IgnoreCase))
		|| !Root->HasTypedField<EJson::String>(TEXT("Notes")) || !Root->TryGetStringField(TEXT("Notes"), Candidate.Notes)
		|| Candidate.Notes.Len() > MaxNotes || !ReadValues(*Root, TEXT("Values"), Candidate.Values) || Candidate.Values.IsEmpty())
	{
		Error = TEXT("Invalid or unsupported tuning file.");
		return false;
	}
	if (!ExpectedName)
	{
		TMap<FString, float> Defaults, Changed;
		if (!ReadValues(*Root, TEXT("Defaults"), Defaults) || Defaults.Num() != Candidate.Values.Num()
			|| !ReadValues(*Root, TEXT("Changed"), Changed)
			|| !Algo::AllOf(Defaults, [&Candidate](const auto& Pair) { return Candidate.Values.Contains(Pair.Key); })
			|| !Algo::AllOf(Changed, [&Candidate](const auto& Pair) { return Candidate.Values.Contains(Pair.Key); }))
		{
			Error = TEXT("Invalid session summary.");
			return false;
		}
	}
	Out = MoveTemp(Candidate);
	Error.Reset();
	return true;
}
}

FTuningStore::FTuningStore(const FString& InDirectory, ETuningSchema InSchema)
	: Schema(InSchema), PresetDirectory(InDirectory / TEXT("Presets")), SessionFile(InDirectory / TEXT("LastSession.json"))
{
}

TArray<FString> FTuningStore::List() const
{
	TArray<FString> Names;
	IFileManager::Get().FindFiles(Names, *(PresetDirectory / TEXT("*.json")), true, false);
	for (FString& Name : Names)
	{
		Name = FPaths::GetBaseFilename(Name);
	}
	Names.RemoveAll([](const FString& Name) { return !TuningStore::IsValidName(Name); });
	Names.Sort();
	return Names;
}

bool FTuningStore::Save(const FTuningPreset& Preset, bool bOverwrite, FString& Error) const
{
	if (!TuningStore::IsValidName(Preset.Name))
	{
		Error = TEXT("Use 1-48 letters, digits, spaces, - or _. Avoid reserved names and outer spaces.");
		return false;
	}
	return TuningStore::Write(Schema, PresetDirectory / (Preset.Name + TEXT(".json")), Preset, nullptr, bOverwrite, Error);
}

bool FTuningStore::Load(const FString& Name, FTuningPreset& Out, FString& Error) const
{
	if (!TuningStore::IsValidName(Name))
	{
		Error = TEXT("Invalid preset name.");
		return false;
	}
	return TuningStore::Read(Schema, PresetDirectory / (Name + TEXT(".json")), &Name, Out, Error);
}

bool FTuningStore::SaveSession(const FTuningPreset& Preset, const TMap<FString, float>& Defaults, FString& Error) const
{
	if (!TuningStore::IsValidName(Preset.Name, true))
	{
		Error = TEXT("Invalid active preset name.");
		return false;
	}
	return TuningStore::Write(Schema, SessionFile, Preset, &Defaults, true, Error);
}

bool FTuningStore::LoadSession(FTuningPreset& Out, FString& Error) const
{
	return TuningStore::Read(Schema, SessionFile, nullptr, Out, Error);
}

bool FTuningStore::HasSession() const
{
	return IFileManager::Get().FileExists(*SessionFile);
}

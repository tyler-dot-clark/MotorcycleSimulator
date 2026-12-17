#include "RiderCalibration.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace RiderCalibration
{
constexpr int32 Version = 1;
constexpr int64 MaxBytes = 16 * 1024;
constexpr const TCHAR* AxisKeys[] = {TEXT("Steering"), TEXT("Throttle"), TEXT("Clutch"), TEXT("FrontBrake"), TEXT("RearBrake")};
constexpr const TCHAR* ButtonKeys[] = {TEXT("ShiftUp"), TEXT("ShiftDown"), TEXT("Starter"), TEXT("Kill")};

bool ValidName(const FString& Name)
{
	if (Name.IsEmpty() || Name.Len() > 48 || Name != Name.TrimStartAndEnd()) return false;
	for (const TCHAR C : Name)
	{
		if (!((C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z') || (C >= '0' && C <= '9')
			|| C == ' ' || C == '_' || C == '-')) return false;
	}
	const FString Upper = Name.ToUpper();
	const bool bPort = Upper.Len() == 4 && FChar::IsDigit(Upper[3])
		&& (Upper.StartsWith(TEXT("COM")) || Upper.StartsWith(TEXT("LPT")));
	return !bPort && Upper != TEXT("AUX") && Upper != TEXT("NUL") && Upper != TEXT("CON") && Upper != TEXT("PRN");
}

bool ReadInt(const FJsonObject& Object, const TCHAR* Key, int32& Out)
{
	double Value;
	if (!Object.HasTypedField<EJson::Number>(Key) || !Object.TryGetNumberField(Key, Value)
		|| !FMath::IsFinite(Value) || Value < MIN_int32 || Value > MAX_int32 || Value != int32(Value)) return false;
	Out = int32(Value);
	return true;
}

bool ReadFloat(const FJsonObject& Object, const TCHAR* Key, float& Out)
{
	return Object.HasTypedField<EJson::Number>(Key) && Object.TryGetNumberField(Key, Out) && FMath::IsFinite(Out);
}

bool Decode(const FString& Text, FRiderProfile& Profile)
{
	// The DOM alone silently replaces duplicate members. Bound nesting and count every key first.
	const auto Scan = TJsonReaderFactory<>::Create(Text);
	EJsonNotation Token;
	int32 Depth = 0;
	int32 Fields = 0;
	while (Scan->ReadNext(Token))
	{
		if (Token == EJsonNotation::ArrayStart || Token == EJsonNotation::Error) return false;
		if (Token == EJsonNotation::ObjectEnd) { --Depth; continue; }
		if (Depth > 0) ++Fields;
		if (Token == EJsonNotation::ObjectStart && ++Depth > 2) return false;
	}
	constexpr int32 RootFields = 3 + UE_ARRAY_COUNT(AxisKeys) + UE_ARRAY_COUNT(ButtonKeys);
	constexpr int32 AxisFields = 7;
	if (Depth != 0 || Fields != RootFields + AxisFields * UE_ARRAY_COUNT(AxisKeys)) return false;

	TSharedPtr<FJsonObject> Root;
	int32 FileVersion;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root
		|| Root->Values.Num() != RootFields || !ReadInt(*Root, TEXT("Version"), FileVersion) || FileVersion != Version
		|| !Root->HasTypedField<EJson::String>(TEXT("DeviceId")) || !Root->TryGetStringField(TEXT("DeviceId"), Profile.DeviceId)
		|| !ReadFloat(*Root, TEXT("SteeringDegrees"), Profile.SteeringDegrees)) return false;

	for (int32 I = 0; I < UE_ARRAY_COUNT(AxisKeys); ++I)
	{
		const TSharedPtr<FJsonObject>* Object;
		if (!Root->TryGetObjectField(AxisKeys[I], Object) || !Object->IsValid()) return false;
		const FJsonObject& Item = **Object;
		FRiderAxis& Axis = Profile.Axes[I];
		if (Item.Values.Num() != AxisFields || !ReadInt(Item, TEXT("Channel"), Axis.Channel)
			|| !ReadFloat(Item, TEXT("Low"), Axis.Low) || !ReadFloat(Item, TEXT("Center"), Axis.Center)
			|| !ReadFloat(Item, TEXT("High"), Axis.High) || !ReadFloat(Item, TEXT("DeadZone"), Axis.DeadZone)
			|| !ReadFloat(Item, TEXT("FilterMs"), Axis.FilterMs)
			|| !Item.HasTypedField<EJson::Boolean>(TEXT("Invert")) || !Item.TryGetBoolField(TEXT("Invert"), Axis.bInvert)) return false;
	}
	for (int32 I = 0; I < UE_ARRAY_COUNT(ButtonKeys); ++I)
	{
		if (!ReadInt(*Root, ButtonKeys[I], Profile.Buttons[I])) return false;
	}
	return true;
}

bool Publish(const FString& Directory, const FString& Path, const FString& Text, bool bReplace)
{
	IFileManager& Files = IFileManager::Get();
	if (!Files.MakeDirectory(*Directory, true)) return false;
	const FString Temp = FPaths::CreateTempFilename(*Directory, TEXT("Controller-"));
	if (!FFileHelper::SaveStringToFile(Text, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&Files, FILEWRITE_NoReplaceExisting)) return false;
#if PLATFORM_WINDOWS
	// Replace the known-good file in one same-volume operation.
	const FString From = Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
	const FString To = Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
	if (::MoveFileExW(*From, *To, bReplace ? MOVEFILE_REPLACE_EXISTING : 0)) return true;
#else
	if (Files.Move(*Path, *Temp, bReplace)) return true;
#endif
	Files.Delete(*Temp);
	return false;
}
}

bool FRiderAxis::Valid(bool bSteer) const
{
	constexpr float MinSpan = .001f;
	return Channel >= -1 && Channel <= 7
		&& Low >= 0.f && High <= 1.f && High - Low >= MinSpan
		&& Center >= 0.f && Center <= 1.f && DeadZone >= 0.f && DeadZone <= .3f
		&& FilterMs >= 0.f && FilterMs <= 100.f
		&& (!bSteer || (Center - Low >= MinSpan && High - Center >= MinSpan));
}

float FRiderAxis::Normalize(float Raw, bool bSteer) const
{
	if (Channel < 0 || !Valid(bSteer) || !FMath::IsFinite(Raw)) return 0.f;
	const float Sample = FMath::Clamp(Raw, Low, High);
	// Scale each half independently so an off-center steering sensor still reaches both locks.
	float Value = bSteer ? (Sample - Center) / (Sample < Center ? Center - Low : High - Center)
		: (Sample - Low) / (High - Low);
	if (bInvert) Value = bSteer ? -Value : 1.f - Value;
	const float Level = FMath::Max(0.f, FMath::Abs(Value) - DeadZone) / (1.f - DeadZone);
	return Value < 0.f ? -Level : Level;
}

bool FRiderProfile::Valid(FString& Error) const
{
	if (DeviceId.TrimStartAndEnd().IsEmpty() || DeviceId.Len() > 256
		|| !FMath::IsFinite(SteeringDegrees) || SteeringDegrees < 1.f || SteeringDegrees > 90.f)
	{
		Error = TEXT("Select a device and set steering travel to 1–90 degrees per side.");
		return false;
	}
	uint32 Used = 0;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Axes); ++I)
	{
		const int32 Channel = Axes[I].Channel;
		if (!Axes[I].Valid(I == 0))
		{
			Error = FString::Printf(TEXT("Check %s endpoints, center, dead zone and filter (0–100 ms)."), RiderCalibration::AxisKeys[I]);
			return false;
		}
		if (Channel < 0) continue;
		if (Used & (1u << Channel)) { Error = TEXT("An axis can only control one action."); return false; }
		Used |= 1u << Channel;
	}
	Used = 0;
	for (const int32 Button : Buttons)
	{
		if (Button == -1) continue;
		if (Button < 0 || Button > 31 || (Used & (1u << Button)))
		{
			Error = TEXT("Choose a different available button for each action.");
			return false;
		}
		Used |= 1u << Button;
	}
	Error.Reset();
	return true;
}

bool FRiderProfile::Load(const FString& Directory, const FString& Name, FString& Error)
{
	if (Directory.IsEmpty() || !RiderCalibration::ValidName(Name))
	{
		Error = TEXT("Invalid controller profile name.");
		return false;
	}
	const FString Path = Directory / (Name + TEXT(".json"));
	const int64 Size = IFileManager::Get().FileSize(*Path);
	FString Text;
	FRiderProfile Candidate;
	if (Size <= 0 || Size > RiderCalibration::MaxBytes || !FFileHelper::LoadFileToString(Text, *Path)
		|| !RiderCalibration::Decode(Text, Candidate))
	{
		Error = TEXT("Missing, invalid or unsupported controller profile.");
		return false;
	}
	if (!Candidate.Valid(Error)) return false;
	*this = MoveTemp(Candidate);
	return true;
}

bool FRiderProfile::Save(const FString& Directory, const FString& Name, FString& Error) const
{
	if (Directory.IsEmpty() || !RiderCalibration::ValidName(Name))
	{
		Error = TEXT("Use 1–48 letters, numbers, spaces, - or _. Avoid reserved names and outer spaces.");
		return false;
	}
	if (!Valid(Error)) return false;
	const FString Path = Directory / (Name + TEXT(".json"));
	const bool bReplace = IFileManager::Get().FileExists(*Path);
	FRiderProfile Previous;
	if (bReplace && (!Previous.Load(Directory, Name, Error) || !Previous.DeviceId.Equals(DeviceId, ESearchCase::CaseSensitive)))
	{
		Error = TEXT("Existing profile is unreadable or belongs to another device. Choose another name.");
		return false;
	}

	FString Text;
	const auto Writer = TJsonWriterFactory<>::Create(&Text);
	Writer->WriteObjectStart();
	Writer->WriteValue(TEXT("Version"), RiderCalibration::Version);
	Writer->WriteValue(TEXT("DeviceId"), DeviceId);
	// The double overload retains enough precision for a lossless float round trip.
	Writer->WriteValue(TEXT("SteeringDegrees"), double(SteeringDegrees));
	for (int32 I = 0; I < UE_ARRAY_COUNT(Axes); ++I)
	{
		const FRiderAxis& Axis = Axes[I];
		Writer->WriteObjectStart(RiderCalibration::AxisKeys[I]);
		Writer->WriteValue(TEXT("Channel"), Axis.Channel);
		Writer->WriteValue(TEXT("Low"), double(Axis.Low));
		Writer->WriteValue(TEXT("Center"), double(Axis.Center));
		Writer->WriteValue(TEXT("High"), double(Axis.High));
		Writer->WriteValue(TEXT("DeadZone"), double(Axis.DeadZone));
		Writer->WriteValue(TEXT("Invert"), Axis.bInvert);
		Writer->WriteValue(TEXT("FilterMs"), double(Axis.FilterMs));
		Writer->WriteObjectEnd();
	}
	for (int32 I = 0; I < UE_ARRAY_COUNT(Buttons); ++I)
	{
		Writer->WriteValue(RiderCalibration::ButtonKeys[I], Buttons[I]);
	}
	Writer->WriteObjectEnd();
	if (!Writer->Close() || !RiderCalibration::Publish(Directory, Path, Text, bReplace))
	{
		Error = TEXT("Could not save controller profile. Check folder permissions and free space.");
		return false;
	}
	return true;
}

TArray<FString> FRiderProfile::List(const FString& Directory)
{
	TArray<FString> Names;
	if (!Directory.IsEmpty()) IFileManager::Get().FindFiles(Names, *(Directory / TEXT("*.json")), true, false);
	for (FString& Name : Names) Name = FPaths::GetBaseFilename(Name);
	Names.RemoveAll([](const FString& Name) { return !RiderCalibration::ValidName(Name); });
	Names.Sort();
	return Names;
}

#if WITH_DEV_AUTOMATION_TESTS
bool VerifyRiderCalibration()
{
	int32 Cases = 0, Failures = 0;
	auto Check = [&](bool bPassed, const TCHAR* Description)
	{
		++Cases;
		if (!bPassed)
		{
			++Failures;
			UE_LOG(LogTemp, Error, TEXT("InputTest calibration failed: %s"), Description);
		}
	};
	FRiderProfile Profile;
	FString Error;
	Check(!Profile.Valid(Error), TEXT("empty device rejected"));
	Profile.DeviceId = TEXT("Test device");
	FRiderAxis& Bars = Profile.Axes[0];
	Bars = {7, .1f, .45f, .9f, .1f, false};
	Check(Bars.Normalize(0.f, true) == -1.f && Bars.Normalize(1.f, true) == 1.f, TEXT("clip to physical stops"));
	Check(Bars.Normalize(.42f, true) == 0.f && Bars.Normalize(.49f, true) == 0.f, TEXT("quiet asymmetric center"));
	Check(FMath::IsNearlyEqual(Bars.Normalize(.6975f, true), .5f, .00001f), TEXT("rescale above dead zone"));
	Bars.bInvert = true;
	Check(Bars.Normalize(0.f, true) == 1.f && Bars.Normalize(.45f, true) == 0.f, TEXT("inverted steering"));
	Bars.Center = Bars.Low;
	Check(!Profile.Valid(Error) && Bars.Normalize(.4f, true) == 0.f, TEXT("zero-width steering side rejected"));
	Bars.Center = .46371236f;
	FRiderAxis& Twist = Profile.Axes[1];
	Twist = {0, .1f, .5f, .9f, .1f, true};
	Check(Twist.Normalize(.84f, false) == 0.f && Twist.Normalize(.08f, false) == 1.f
		&& FMath::IsNearlyEqual(Twist.Normalize(.46f, false), .5f, .00001f), TEXT("inverted throttle from rest"));
	Profile.Axes[2].Channel = 0;
	Check(!Profile.Valid(Error), TEXT("duplicate axes rejected"));
	Profile.Axes[2].Channel = -1;
	Profile.Buttons[0] = Profile.Buttons[1] = 31;
	Check(!Profile.Valid(Error), TEXT("duplicate buttons rejected"));
	Profile.Buttons[1] = 0;
	Check(Profile.Valid(Error), TEXT("partial mapping valid"));
	Check(Bars.FilterMs == 0.f, TEXT("filter disabled by default"));
	Bars.FilterMs = -.1f;
	Check(!Profile.Valid(Error), TEXT("negative filter rejected"));
	Bars.FilterMs = 100.1f;
	Check(!Profile.Valid(Error), TEXT("excessive filter rejected"));
	Bars.FilterMs = 100.f;
	Twist.FilterMs = 17.375f;
	Check(Profile.Valid(Error), TEXT("maximum filter accepted"));

	const FString Directory = FPaths::ProjectSavedDir() / TEXT("Automation/Controller") / FGuid::NewGuid().ToString();
	const FString Name = TEXT("Bench 1");
	Check(!Profile.Save(Directory, TEXT("../Outside"), Error) && !Profile.Save(Directory, TEXT("NUL"), Error),
		TEXT("unsafe file names rejected"));
	FRiderProfile Loaded;
	Check(Profile.Save(Directory, Name, Error) && FRiderProfile::List(Directory).Contains(Name)
		&& Loaded.Load(Directory, Name, Error) && Loaded.Axes[0].Center == Bars.Center
		&& Loaded.Axes[1].bInvert && Loaded.Buttons[0] == 31, TEXT("named profile round trip"));
	Check(Loaded.Axes[0].FilterMs == 100.f && Loaded.Axes[1].FilterMs == 17.375f
		&& Loaded.Axes[2].FilterMs == 0.f, TEXT("independent filter round trip"));
	Profile.SteeringDegrees = 34.f;
	Check(Profile.Save(Directory, Name, Error) && Loaded.Load(Directory, Name, Error)
		&& Loaded.SteeringDegrees == 34.f, TEXT("same-device replacement"));
	Profile.DeviceId = TEXT("Another device");
	Check(!Profile.Save(Directory, Name, Error), TEXT("different device protected"));
	Profile.DeviceId = Loaded.DeviceId;
	FString Original;
	const bool bRead = FFileHelper::LoadFileToString(Original, *(Directory / (Name + TEXT(".json"))));
	auto Reject = [&](const FString& CaseName, const FString& BadText)
	{
		const FString Path = Directory / (CaseName + TEXT(".json"));
		FString After;
		Loaded.SteeringDegrees = 15.f;
		Check(bRead && FFileHelper::SaveStringToFile(BadText, *Path) && !Loaded.Load(Directory, CaseName, Error)
			&& Loaded.SteeringDegrees == 15.f && !Profile.Save(Directory, CaseName, Error)
			&& FFileHelper::LoadFileToString(After, *Path) && After == BadText, *CaseName);
	};
	Reject(TEXT("Truncated"), Original.Left(Original.Len() / 2));
	Reject(TEXT("Unknown"), Original.Replace(TEXT("\"High\""), TEXT("\"Extra\"")));
	Reject(TEXT("Duplicate"), FString(TEXT("{\"Version\":1,")) + Original.Mid(1));
	const int32 VersionStart = Original.Find(TEXT("1"));
	Check(VersionStart != INDEX_NONE, TEXT("version found"));
	if (VersionStart != INDEX_NONE)
	{
		Original[VersionStart] = '2';
		Reject(TEXT("Future"), Original);
	}
	UE_LOG(LogTemp, Display, TEXT("InputTest calibration cases=%d failures=%d"), Cases, Failures);
	return Failures == 0;
}
#endif

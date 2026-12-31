#include "PlayerPreferences.h"
#include "Dom/JsonObject.h"
#include "FlintMixMenu.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FString PreferencesFile()
	{
		return FPaths::ProjectSavedDir() / (FParse::Param(FCommandLine::Get(),TEXT("ExperienceTest"))
			? TEXT("Automation/Player.json") : TEXT("County/Player.json"));
	}
	struct FOption { const TCHAR* Key; float FPlayerPreferences::*Member; float Min, Max; };
	constexpr FOption PlayerOptions[]={
		{TEXT("steering"),&FPlayerPreferences::Steering,.3f,1.5f},
		{TEXT("curve"),&FPlayerPreferences::Curve,.5f,3.f},
		{TEXT("stickDead"),&FPlayerPreferences::StickDead,.05f,.4f},
		{TEXT("lookDead"),&FPlayerPreferences::LookDead,.05f,.4f},
		{TEXT("look"),&FPlayerPreferences::Look,.25f,2.f},
		{TEXT("releaseSeconds"),&FPlayerPreferences::Clutch,.08f,4.f},
		{TEXT("vibration"),&FPlayerPreferences::Vibration,0,1},
		{TEXT("master"),&FPlayerPreferences::Master,0,1},
		{TEXT("engine"),&FPlayerPreferences::Motor,0,1},
		{TEXT("ui"),&FPlayerPreferences::Interface,0,1},
		{TEXT("environment"),&FPlayerPreferences::Environment,0,1}
	};
}

void FPlayerPreferences::ResetControls()
{
	const auto Mix=*this;
	*this=FPlayerPreferences{};
	bIceFluo=Mix.bIceFluo;
	Master=Mix.Master;
	Motor=Mix.Motor;
	Interface=Mix.Interface;
	Environment=Mix.Environment;
	EnvironmentMix=Mix.EnvironmentMix;
	Music=Mix.Music;
}

bool FPlayerPreferences::Save() const
{
	auto Object=MakeShared<FJsonObject>();
	Object->SetNumberField(TEXT("version"),1);
	Object->SetStringField(TEXT("mt07Finish"),bIceFluo ? TEXT("ice_fluo") : TEXT("graphite"));
	for (const auto& O:PlayerOptions) Object->SetNumberField(O.Key,this->*O.Member);
	Object->SetNumberField(TEXT("music"),Music);
	for (int32 I=0; I<FlintMixMenu::ResetRow; ++I)
		Object->SetNumberField(FlintMixMenu::Channels[I].Key,EnvironmentMix[I]);
	Object->SetBoolField(TEXT("invert"),bInvert);
	TArray<TSharedPtr<FJsonValue>> Keys;
	for (const auto& Button:Buttons) Keys.Add(MakeShared<FJsonValueString>(Button.ToString()));
	Object->SetArrayField(TEXT("layout"),Keys);
	FString Json;
	const FString File=PreferencesFile(), Temp=File+TEXT(".tmp");
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
	return FJsonSerializer::Serialize(Object,TJsonWriterFactory<>::Create(&Json)) &&
		FFileHelper::SaveStringToFile(Json,*Temp) && IFileManager::Get().Move(*File,*Temp,true);
}

bool FPlayerPreferences::Load()
{
	const FString File=PreferencesFile();
	if (!FPaths::FileExists(File)) return true;
	FString Json;
	TSharedPtr<FJsonObject> Object;
	double Value;
	FPlayerPreferences Candidate;
	if (IFileManager::Get().FileSize(*File)>16384 || !FFileHelper::LoadFileToString(Json,*File) ||
		!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Object) || !Object ||
		!Object->TryGetNumberField(TEXT("version"),Value) || Value!=1 ||
		!Object->TryGetBoolField(TEXT("invert"),Candidate.bInvert)) return false;
	for (const auto& O:PlayerOptions)
	{
		if (!Object->TryGetNumberField(O.Key,Value) || !FMath::IsFinite(Value) || float(Value)<O.Min || float(Value)>O.Max) return false;
		Candidate.*O.Member=float(Value);
	}
	// Optional v1 cosmetic. Keep valid controls and audio even if the finish is unknown.
	FString Finish;
	Candidate.bIceFluo=Object->HasTypedField<EJson::String>(TEXT("mt07Finish")) &&
		Object->TryGetStringField(TEXT("mt07Finish"),Finish) && Finish.Equals(TEXT("ice_fluo"),ESearchCase::CaseSensitive);
	// Existing version 1 profiles have no music key. Keep their other options.
	if (Object->HasField(TEXT("music")))
	{
		if (!Object->TryGetNumberField(TEXT("music"),Value) || !FMath::IsFinite(Value) || Value<0. || Value>1.) return false;
		Candidate.Music=static_cast<float>(Value);
	}
	// Each layer is optional in v1. Missing layers retain unity, including
	// when a profile predates the entire environment mix.
	for (int32 I=0; I<FlintMixMenu::ResetRow; ++I)
	{
		const TCHAR* Key=FlintMixMenu::Channels[I].Key;
		if (!Object->HasField(Key)) continue;
		if (!Object->HasTypedField<EJson::Number>(Key) || !Object->TryGetNumberField(Key,Value) ||
			!FMath::IsFinite(Value) || Value<0. || Value>2.) return false;
		Candidate.EnvironmentMix[I]=static_cast<float>(Value);
	}
	TArray<FString> Names;
	if (!Object->TryGetStringArrayField(TEXT("layout"),Names) || Names.Num()!=Candidate.Buttons.Num()) return false;
	auto Allowed=Candidate.Buttons;
	for (int32 I=0; I<Names.Num(); ++I)
	{
		const FKey Key{FName(*Names[I])};
		if (!Allowed.RemoveSingle(Key)) return false;
		Candidate.Buttons[I]=Key;
	}
	*this=MoveTemp(Candidate);
	return true;
}

#include "AudioV2Settings.h"

#if WITH_EDITOR
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace AudioV2Menu
{
	static FString File()
	{
		return FPaths::ProjectSavedDir() / (FParse::Param(FCommandLine::Get(),TEXT("ExperienceTest"))
			? TEXT("Automation/AudioV2.json") : TEXT("EngineAudio/AudioV2.json"));
	}

	static FAudioV2Settings Read()
	{
		FAudioV2Settings Candidate;
		if (!FAudioV2Settings::IsPreview() || !FPaths::FileExists(File())) return Candidate;
		FString Json;
		TSharedPtr<FJsonObject> Object;
		double Value;
		if (IFileManager::Get().FileSize(*File())>4096 || !FFileHelper::LoadFileToString(Json,*File()) ||
			!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Object) || !Object ||
			!Object->TryGetNumberField(TEXT("version"),Value) || Value!=1 ||
			!Object->TryGetBoolField(TEXT("enabled"),Candidate.bEnabled)) return {};
		for (const auto& Channel:Channels)
		{
			if (!Object->TryGetNumberField(Channel.Key,Value) || !FMath::IsFinite(Value) || Value<0. || Value>2.) return {};
			Candidate.*Channel.Member=float(Value);
		}
		return Candidate;
	}

	static FAudioV2Settings& Current()
	{
		check(IsInGameThread());
		static FAudioV2Settings Mix=Read();
		return Mix;
	}
}

bool FAudioV2Settings::IsPreview()
{
	static const bool bPreview=FParse::Param(FCommandLine::Get(),TEXT("MT07AudioV2"));
	return bPreview;
}

const FAudioV2Settings& FAudioV2Settings::Get()
{
	return AudioV2Menu::Current();
}

bool FAudioV2Settings::Save() const
{
	check(IsInGameThread());
	if (!IsPreview()) return false;
	auto Object=MakeShared<FJsonObject>();
	Object->SetNumberField(TEXT("version"),1);
	Object->SetBoolField(TEXT("enabled"),bEnabled);
	for (const auto& Channel:AudioV2Menu::Channels)
	{
		const float Value=this->*Channel.Member;
		if (!FMath::IsFinite(Value) || Value<0.f || Value>2.f) return false;
		Object->SetNumberField(Channel.Key,Value);
	}
	FString Json;
	const FString File=AudioV2Menu::File(), Temp=File+TEXT(".tmp");
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
	if (!FJsonSerializer::Serialize(Object,TJsonWriterFactory<>::Create(&Json)) ||
		!FFileHelper::SaveStringToFile(Json,*Temp) || !IFileManager::Get().Move(*File,*Temp,true)) return false;
	AudioV2Menu::Current()=*this;
	return true;
}
#endif

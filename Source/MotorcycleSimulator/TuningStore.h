#pragma once

#include "CoreMinimal.h"

struct FTuningPreset
{
	FString Name;
	FString Notes;
	TMap<FString, float> Values;
};

// The tuning model owns setting names, units and bounds. This store only handles files.
class FTuningStore
{
public:
	explicit FTuningStore(const FString& InDirectory);
	TArray<FString> List() const;
	bool Save(const FTuningPreset& Preset, bool bOverwrite, FString& Error) const;
	bool Load(const FString& Name, FTuningPreset& Out, FString& Error) const;
	bool SaveSession(const FTuningPreset& Preset, const TMap<FString, float>& Defaults, FString& Error) const;
	bool LoadSession(FTuningPreset& Out, FString& Error) const;
	bool HasSession() const;

private:
	FString PresetDirectory;
	FString SessionFile;
};

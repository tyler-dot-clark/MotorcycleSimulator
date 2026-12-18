#pragma once

#include "CoreMinimal.h"

struct FTuningPreset
{
	FString Name;
	FString Notes;
	TMap<FString, float> Values;
};

enum class ETuningSchema : uint8 { LegacyV1 = 1, MT07V2 = 2, ManualV3 = 3, WheelsV4 = 4, BalanceV5 = 5 };

// The tuning model owns setting names, units and bounds. This store only handles files.
class FTuningStore
{
public:
	FTuningStore(const FString& InDirectory, ETuningSchema InSchema);
	ETuningSchema GetSchema() const { return Schema; }
	TArray<FString> List() const;
	bool Save(const FTuningPreset& Preset, bool bOverwrite, FString& Error) const;
	bool Load(const FString& Name, FTuningPreset& Out, FString& Error) const;
	bool SaveSession(const FTuningPreset& Preset, const TMap<FString, float>& Defaults, FString& Error) const;
	bool LoadSession(FTuningPreset& Out, FString& Error) const;
	bool HasSession() const;

private:
	ETuningSchema Schema;
	FString PresetDirectory;
	FString SessionFile;
};

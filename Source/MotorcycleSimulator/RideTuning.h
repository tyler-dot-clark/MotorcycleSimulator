#pragma once

#include "CoreMinimal.h"
#include "TuningStore.h"

class AMotorcyclePawn;
class ARiderController;

enum class ETuningPage : uint8 { Drive, Handling, Helmet, Clutch, Wheels, Road };

struct FTuningField
{
	ETuningPage Page;
	FString Key;
	FString Label;
	FString Unit;
	FString Help;
	float Min;
	float Max;
	float DisplayStep;
	float DisplayScale;

	float ToDisplay(float Stored) const { return Stored * DisplayScale; }
	float DisplayMin() const { return ToDisplay(Min); }
	float DisplayMax() const { return ToDisplay(Max); }
};

/** Game-thread settings for one possessed bike. Get, Set and bounds use preset units. */
class FRideTuning
{
public:
	FRideTuning(AMotorcyclePawn& Bike, ARiderController& Controller, const FString& Root);
	void BeginEdit();
	void Revert();
	void Factory();
	void Reset(const FString& Key);
	void Set(const FString& Key, float Value);
	void SetDisplay(const FTuningField& Field, float Value, bool bSnap = false);
	float Get(const FString& Key) const { return Active.Values.FindChecked(Key); }
	float Default(const FString& Key) const { return Baseline.Values.FindChecked(Key); }
	void SetNotes(const FString& Text);
	const FTuningPreset& Current() const { return Active; }
	const TArray<FTuningField>& Fields() const { return Options; }
	const FString& Directory() const { return Folder; }
	TArray<FString> List() const { return Store.List(); }
	bool Save(const FString& Name, bool bOverwrite = false);
	bool Load(const FString& Name);
	bool RestoreSession();
	bool SaveSession();
	TArray<FString> PreviousPresets() const;
	bool HasPreviousSession() const;
	bool ImportPrevious(const FString& Name = FString());
	const FString& Message() const { return Status; }
	bool HasError() const { return bError; }
	ETuningSchema GetSchema() const { return Store.GetSchema(); }
	bool UsesRoadModel() const;
	bool HasSession() const { return Store.HasSession(); }
	int32 Changes() const;
	ETuningPage LastPage = ETuningPage::Drive;

private:
	void Bind(ETuningPage Page, const TCHAR* Key, const TCHAR* Label, const TCHAR* Unit, const TCHAR* Help,
		float& Target, float FactoryValue, float Min, float Max, float DisplayStep, float Scale = 1.f, float DisplayScale = 1.f);
	bool Apply(const FTuningPreset& Preset);
	FTuningStore PreviousStore() const;
	bool Report(bool bOk, const FString& Text);
	bool IsBound() const;

	// Bound fields are owned by these two actors and the pawn's default subobject.
	TWeakObjectPtr<AMotorcyclePawn> Owner;
	TWeakObjectPtr<ARiderController> Rider;
	struct FBinding { float* Target; float Scale; };
	TMap<FString, FBinding> Bindings;
	TArray<FTuningField> Options;
	FTuningPreset Active;
	FTuningPreset Baseline;
	FTuningPreset AtOpen;
	FString Folder;
	FTuningStore Store;
	FString Status;
	bool bError = false;
	bool bProtectSession = false;
};

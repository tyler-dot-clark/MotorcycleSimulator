#pragma once
#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class USceneCaptureComponent2D;
class AMotorcyclePawn;
class ARiderController;

namespace CountyGraphics
{
	// Integer UI units. Exposure uses tenths of a stop.
	struct FSettings
	{
		// Saved start, never live time. Preserve the original v1 IDs for Day and Golden Hour.
		int32 Light=0, Cycle=0;
		int32 Preset=2, AA=0, Scale=100;
		int32 Grass=2, Trees=2, Shadows=2, Mirrors=3;
		int32 Sun=100, Haze=100, Exposure=0, Wind=100, Clouds=100;
		int32 Periphery=0;
		// Gain in percent, horizontal half-spread in degrees, cutoff and pitch
		// in tenths of a degree. The dipped cutoff is measured below horizontal.
		int32 LowGain=100, LowSpread=32, LowCutoff=12;
		int32 HighGain=100, HighSpread=9, HighPitch=-10;
		bool operator==(const FSettings&) const = default;
	};

	// Key is also the v1 profile key. Never use a row offset for identity.
	enum class EGroup : uint8 { LightAir, Rendering, LowBeam, HighBeam };
	struct FField
	{
		const TCHAR* Key;
		const TCHAR* Label;
		const TCHAR* Help;
		EGroup Group;
		int32 FSettings::* Member;
		int32 Low, High, Step;
		bool bOptional=false;
	};

	TConstArrayView<FField> Fields();
	const TCHAR* LightName(int32 Light);
	FString Readout(const FSettings& Draft,const FField& Field);
	FString DisabledReason(const FField& Field);
	bool Adjust(FSettings& Draft,const FField& Field,int32 Direction);
	bool ReapplyPreset(FSettings& Draft);

	FSettings Current();
	uint32 Revision();
	void PreviewLight(int32 Light);
	FSettings Defaults();
	void SetPreset(FSettings& S,int32 Index);
	FString Adapter();
	bool Apply(const FSettings& S);
	FString Benchmark(FSettings& S);
	bool SupportsTSR();
	bool RequestMirrors();
	void RegisterMirrors(USceneCaptureComponent2D* Capture);
	bool HasMirrors();
	double MirrorInterval();

	void Begin(AActor& Owner,UStaticMeshComponent* Dome,UPostProcessComponent* Grade);
	void AddPlants(UInstancedStaticMeshComponent* Group,bool bGrass,int32 StartCm,int32 EndCm);
#if WITH_EDITOR
	void CopyPlantBand(UInstancedStaticMeshComponent* Source,UInstancedStaticMeshComponent* Group);
	void RemovePlantBand(UInstancedStaticMeshComponent* Group);
#endif
	UMaterialInstanceDynamic* LeafMaterial(UMaterialInterface* Parent);
#if WITH_DEV_AUTOMATION_TESTS
	bool CheckState();
	bool VerifyTimeProfiles();
	bool VerifyFields(AMotorcyclePawn& Bike);
	bool VerifyF5(ARiderController& PC);
#endif
}

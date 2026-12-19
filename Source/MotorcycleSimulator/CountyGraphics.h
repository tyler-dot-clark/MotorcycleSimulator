#pragma once
#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;

namespace CountyGraphics
{
	// Integer UI units. Exposure uses tenths of a stop. Light and AA are binary.
	struct FSettings
	{
		int32 Light=0, Preset=2, AA=0, Scale=100;
		int32 Grass=2, Trees=2, Shadows=2, Mirrors=2;
		int32 Sun=100, Haze=100, Exposure=0, Wind=100, Clouds=100;
		// Gain in percent, horizontal half-spread in degrees, cutoff and pitch
		// in tenths of a degree. The dipped cutoff is measured below horizontal.
		int32 LowGain=100, LowSpread=32, LowCutoff=12;
		int32 HighGain=100, HighSpread=9, HighPitch=-10;
		bool operator==(const FSettings&) const = default;
	};

	FSettings Current();
	uint32 Revision();
	void PreviewLight(int32 Light);
	FSettings Defaults();
	void SetPreset(FSettings& S,int32 Index);
	FString Adapter();
	bool Apply(const FSettings& S);
	FString Benchmark(FSettings& S);
	bool SupportsTSR();
	bool HasMirrors();
	double MirrorInterval();

	void Begin(AActor& Owner,UStaticMeshComponent* Dome,UPostProcessComponent* Grade);
	void AddPlants(UInstancedStaticMeshComponent* Group,bool bGrass,int32 StartCm,int32 EndCm);
	UMaterialInstanceDynamic* LeafMaterial(UMaterialInterface* Parent);
#if WITH_DEV_AUTOMATION_TESTS
	bool CheckState();
#endif
}

#pragma once

class AActor;
class UStaticMeshComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;
class UWorld;
namespace CountyGraphics { struct FSettings; }

namespace CountySky
{
	// Only a confirmed look change or title transition may replace the panorama.
	bool Apply(AActor& Owner,UStaticMeshComponent& Dome,UPostProcessComponent& Grade,
		UMaterialInstanceDynamic* CloudShade,const CountyGraphics::FSettings& Settings,bool bTitle);
	float RearDaylight(const UWorld* World);
	void Tick(UWorld* World);
}

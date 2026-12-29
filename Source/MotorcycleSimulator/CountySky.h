#pragma once

class AActor;
class UStaticMeshComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UWorld;
namespace CountyGraphics { struct FSettings; }

namespace CountySky
{
	// Only a confirmed look change or title transition may replace the panorama.
	bool Apply(AActor& Owner,UStaticMeshComponent& Dome,UPostProcessComponent& Grade,
		UMaterialInstanceDynamic* CloudShade,const CountyGraphics::FSettings& Settings,bool bTitle);
	float RearDaylight(const UWorld* World);
	UMaterialInterface* RoadsideLeaves(AActor& Owner,UMaterialInterface* Original);
	void Tick(UWorld* World);
#if WITH_DEV_AUTOMATION_TESTS
	void RecordSurveyLight();
	double MeasuredSunYaw(const UWorld* World);
#endif
}

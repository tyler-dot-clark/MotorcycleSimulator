#pragma once
#include "CoreMinimal.h"
#include "CrashCues.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrashBrush.generated.h"

class UInstancedStaticMeshComponent;
enum class ECountyLayer : uint8;
namespace FireTowerBridge { struct FStreamPlants; }

// Metadata follows the actual Chaos instance, independently of render batch
// color. No extra physics shapes or changes to collision channel responses.
UCLASS()
class UCrashScenery final : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	using ESurface=FlintContact::ESurface;
	struct FCore { ESurface Material=ESurface::Barrier; uint32 Id=0; bool bTrunk=false; };
	static void Register(UInstancedStaticMeshComponent& Group,int32 Index,ECountyLayer Kind,bool bTrunk=false);
	static FCore Resolve(const FHitResult& Hit);
	void Plant(FName Model,const FTransform& Frame,const TArray<FVector>& Points);
	bool Test(FVector P,double Radius,FVector& Center) const;
#if WITH_DEV_AUTOMATION_TESTS
	TArray<FVector> Trunks;
#endif
private:
	// Editor streaming transfers M2's ordered core IDs to smaller components
	// and withdraws their brush bins when those components retire.
	friend struct FireTowerBridge::FStreamPlants;
	uint32 Next=0;
	TMap<TWeakObjectPtr<UPrimitiveComponent>,TArray<FCore>> Solids;
	TMap<FName,FBox> Canopies;
	TMap<FIntPoint,TArray<FBoxSphereBounds>> Cells;
};

namespace CrashBrush
{
	bool Overlap(UWorld& World,const FVector& PointM,double RadiusM,FVector& CenterM);
}

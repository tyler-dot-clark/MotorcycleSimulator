#include "CrashBrush.h"
#include "FlintScene.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"

void UCrashScenery::Register(UInstancedStaticMeshComponent& Group,int32 Index,ECountyLayer Kind,bool bTrunk)
{
	UWorld* World=Group.GetOwner()->GetWorld();
	if (!World || Index<0) return;
	auto* Map=World->GetSubsystem<UCrashScenery>();
	if (!Map) return;
	auto& Series=Map->Solids.FindOrAdd(&Group);
	Series.SetNum(Index+1);
	Series[Index]={Kind==ECountyLayer::Metal ? ESurface::Steel :
		Kind==ECountyLayer::Wood ? ESurface::Wood :
		Kind==ECountyLayer::Concrete || Kind==ECountyLayer::Brick || Kind==ECountyLayer::Rock ?
			ESurface::Stone : ESurface::Barrier,++Map->Next,bTrunk};
#if WITH_DEV_AUTOMATION_TESTS
	if (bTrunk && FParse::Param(FCommandLine::Get(),TEXT("CrashFrames")))
	{
		FTransform T;
		if (Group.GetInstanceTransform(Index,T) && T.GetScale3D().Z>2.5)
			Map->Trunks.Add(T.GetLocation()*.01-FVector::UpVector*(T.GetScale3D().Z*1.8/4.2));
	}
#endif
}

UCrashScenery::FCore UCrashScenery::Resolve(const FHitResult& Hit)
{
	auto* C=Hit.GetComponent();
	if (!C || !C->GetWorld()) return {};
	const auto* Map=C->GetWorld()->GetSubsystem<UCrashScenery>();
	const auto* Rows=Map ? Map->Solids.Find(C) : nullptr;
	return Rows && Rows->IsValidIndex(Hit.Item) ? (*Rows)[Hit.Item] : FCore{};
}

namespace
{
	FIntPoint BrushCell(FVector P) { return {FMath::FloorToInt32(P.X/8.),FMath::FloorToInt32(P.Y/8.)}; }
}

void UCrashScenery::Plant(FName Model,const FTransform& Frame,const TArray<FVector>& Points)
{
	// Cache the local envelope once per rendered species. Exclude ground
	// cover and the lower, woody part of the tree. Work in metres.
	auto* Local=Canopies.Find(Model);
	if (!Local)
	{
		const FString Name=Model.ToString();
		FBox Bounds(ForceInit);
		const bool Tree=Name.StartsWith(TEXT("ValleyTree"));
		if (Tree || Name.StartsWith(TEXT("ValleyShrub")))
		{
			for (const auto& V:Points) if (!Tree || V.Z>2.2) Bounds+=V;
		}
		Local=&Canopies.Add(Model,Bounds);
	}
	if (!Local->IsValid) return;
	const FBoxSphereBounds B(*Local);
	FBoxSphereBounds World=B.TransformBy(Frame);
	World.BoxExtent=(B.BoxExtent*Frame.GetScale3D().GetAbs()*.83).ComponentMax(FVector(.1));
	Cells.FindOrAdd(BrushCell(World.Origin)).Add(World);
}

bool UCrashScenery::Test(FVector P,double Radius,FVector& Center) const
{
	const FIntPoint Key=BrushCell(P);
	for (int32 I=-1;I<=1;++I)
	for (int32 J=-1;J<=1;++J)
	{
		const auto* Plants=Cells.Find(Key+FIntPoint(I,J));
		if (!Plants) continue;
		for (const auto& B:*Plants)
		{
			if (((P-B.Origin)/(B.BoxExtent+FVector(Radius))).SizeSquared()>1.) continue;
			Center=B.Origin;
			return true;
		}
	}
	return false;
}

bool CrashBrush::Overlap(UWorld& World,const FVector& PointM,double RadiusM,FVector& CenterM)
{
	const auto* Map=World.GetSubsystem<UCrashScenery>();
	return Map && Map->Test(PointM,RadiusM,CenterM);
}

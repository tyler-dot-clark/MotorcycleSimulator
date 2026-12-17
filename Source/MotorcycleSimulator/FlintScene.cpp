#include "FlintScene.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Group irregular geometry into cullable landscape tiles. Repeated details share an instanced batch.
struct FFlintImpl
{
	AActor& Owner;
	UStaticMesh* Cube;
	UStaticMesh* Round;
	UMaterialInterface* Surface;
	TMap<FIntVector,FProcMeshSection> Tiles;
	TMap<uint64,UInstancedStaticMeshComponent*> Batches;
	TArray<TPair<FVector,double>> Plots;
	int32 Instances=0;
	int32 Faces=0;

	FFlintImpl(AActor& In,UStaticMesh* Box,UStaticMesh* Cylinder,UMaterialInterface* Material)
		: Owner(In),Cube(Box),Round(Cylinder),Surface(Material) {}

	template<typename T> T* Part(bool bBlock=false)
	{
		auto* Group=NewObject<T>(&Owner);
		Group->SetupAttachment(Owner.GetRootComponent());
		Group->SetMobility(EComponentMobility::Static);
		Group->SetGenerateOverlapEvents(false);
		Group->SetCanEverAffectNavigation(false);
		Group->SetCollisionProfileName(bBlock ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		return Group;
	}

	void Add(const FTransform& Transform,FLinearColor Color,bool bRound,bool bBlock)
	{
		const uint64 Key=uint64(Color.ToFColor(true).ToPackedRGBA()) | (uint64(bRound)<<32) | (uint64(bBlock)<<33);
		auto*& Group=Batches.FindOrAdd(Key);
		if (!Group)
		{
			Group=Part<UInstancedStaticMeshComponent>(bBlock);
			Group->SetStaticMesh(bRound ? Round : Cube);
			UMaterialInstanceDynamic* Mat=UMaterialInstanceDynamic::Create(Surface,Group);
			Mat->SetVectorParameterValue(TEXT("Color"),Color);
			Mat->SetScalarParameterValue(TEXT("Roughness"),.81f);
			Group->SetMaterial(0,Mat);
		}
		Group->AddInstance(Transform);
		++Instances;
	}

	void Polygon(FVector A,FVector B,FVector C,const FVector* D,FLinearColor Color,bool bCast)
	{
		const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
		if (N.IsNearlyZero()) return;
		// Separate the large receiving surfaces and skyline from nearby shadow casters.
		const FIntVector Key(FMath::FloorToInt(A.X/160.),FMath::FloorToInt(A.Y/160.),bCast ? 1 : 0);
		FProcMeshSection& Section=Tiles.FindOrAdd(Key);
		const int32 I=Section.ProcVertexBuffer.Num();
		const FColor Tint=Color.ToFColor(true);
		const FProcMeshTangent Tangent((B-A).GetSafeNormal(),false);
		auto AddVertex=[&](FVector V)
		{
			auto& Item=Section.ProcVertexBuffer.AddDefaulted_GetRef();
			Item.Position=V*100.;
			Item.Normal=N;
			Item.Tangent=Tangent;
			Item.Color=Tint;
			Item.UV0=FVector2D(V.X-160.*Key.X,V.Y-160.*Key.Y);
			Section.SectionLocalBox+=Item.Position;
		};
		AddVertex(A); AddVertex(B); AddVertex(C);
		Section.ProcIndexBuffer.Append({uint32(I),uint32(I+2),uint32(I+1)});
		++Faces;
		if (D)
		{
			AddVertex(*D);
			Section.ProcIndexBuffer.Append({uint32(I),uint32(I+3),uint32(I+2)});
			++Faces;
		}
	}

	void Register(UMaterialInterface* Landscape)
	{
		for (auto& Pair : Batches) Pair.Value->RegisterComponent();
		for (auto& Pair : Tiles)
		{
			auto* Mesh=Part<UProceduralMeshComponent>();
			Mesh->SetCastShadow(Pair.Key.Z!=0);
			Mesh->SetMaterial(0,Landscape);
			Mesh->SetProcMeshSection(0,Pair.Value);
			Mesh->RegisterComponent();
			Pair.Value=FProcMeshSection{};
		}
	}
};

void FFlintScene::Box(FVector P,FVector Size,FLinearColor Color,double Yaw,bool bBlock)
{
	Impl.Add(FTransform(FRotator(0,Yaw,0),100.*P,Size),Color,false,bBlock);
}

void FFlintScene::Beam(FVector A,FVector B,double Width,double Height,FLinearColor Color,bool bBlock)
{
	Impl.Add(FTransform((B-A).Rotation(),50.*(A+B),FVector((B-A).Size(),Width,Height)),Color,false,bBlock);
}

void FFlintScene::Cylinder(FVector P,double Radius,double Height,FLinearColor Color,bool bBlock)
{
	Impl.Add(FTransform(FQuat::Identity,100.*P,FVector(2.*Radius,2.*Radius,Height)),Color,true,bBlock);
}

void FFlintScene::Rod(FVector A,FVector B,double Radius,FLinearColor Color)
{
	const FQuat Rotation=FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal());
	Impl.Add(FTransform(Rotation,50.*(A+B),FVector(2.*Radius,2.*Radius,(B-A).Size())),Color,true,false);
}

void FFlintScene::Tri(FVector A,FVector B,FVector C,FLinearColor Color)
{
	Impl.Polygon(A,B,C,nullptr,Color,bCastLandscapeShadows);
}

void FFlintScene::Quad(FVector A,FVector B,FVector C,FVector D,FLinearColor Color)
{
	Impl.Polygon(A,B,C,&D,Color,bCastLandscapeShadows);
}

void FFlintScene::Text(FVector P,double FacingYaw,double Height,const FString& Value,FLinearColor Color)
{
	auto* Sign=Impl.Part<UTextRenderComponent>();
	Sign->SetRelativeLocationAndRotation(100.*P,FRotator(0,FacingYaw,0));
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
	Sign->SetText(FText::FromString(Value));
	Sign->SetWorldSize(float(100.*Height));
	Sign->SetTextRenderColor(Color.ToFColor(true));
	Sign->SetCastShadow(false);
	Sign->SetCullDistance(23000.);
	Sign->RegisterComponent();
}

void FFlintScene::Reserve(FVector P,double Radius) { Impl.Plots.Emplace(P,Radius*Radius); }

bool FFlintScene::Settlement(FVector P) const
{
	for (const auto& Lot : Impl.Plots)
		if (FVector::DistSquared2D(P,Lot.Key)<Lot.Value) return true;
	return false;
}

static void FlintFields(FFlintScene& S)
{
	// Share the five-metre bank samples with the river mesh. Long strips of cut hay between farms.
	const FLinearColor Grass(.141f,.221f,.049f);
	for (double Side : {-1.,1.})
	{
		for (int32 Y=-1800;Y<2300;Y+=5)
		{
			const double A=S.RiverX(Y)+Side*32.;
			const double B=S.RiverX(Y+5)+Side*32.;
			const double End=Side*3500.;
			const double Row=double(Y);
			const float Luma=(Y/5)%2==0 ? 1.f : .984f;
			S.Quad({A,Row,-.08},{End,Row,-.08},{End,Row+5.,-.08},{B,Row+5.,-.08},Grass*Luma);
		}
	}
}

void CreateFlintScene(AActor& Owner,UStaticMesh* Cube,UStaticMesh* Cylinder,UMaterialInterface* Base)
{
	const double Start=FPlatformTime::Seconds();
	if (auto* Sun=Owner.FindComponentByClass<UDirectionalLightComponent>())
	{
		Sun->SetRelativeRotation(FRotator(-26,58,0));
		Sun->SetLightColor(FLinearColor(1.f,.84f,.64f));
		Sun->SetLightSourceAngle(1.2f);
		Sun->SetSpecularScale(.18f);
		Sun->SetIntensity(6.5f);
	}
	if (auto* Sky=Owner.FindComponentByClass<USkyLightComponent>()) Sky->SetIntensity(1.5f);
	auto* Fog=NewObject<UExponentialHeightFogComponent>(&Owner);
	Fog->SetupAttachment(Owner.GetRootComponent());
	Fog->SetFogDensity(.008f);
	Fog->SetStartDistance(8000.f);
	Fog->SetFogHeightFalloff(.15f);
	Fog->SetFogInscatteringColor(FLinearColor(.43f,.61f,.77f));
	Fog->RegisterComponent();

	// The flat, seamless support plane is separate from pavement and markings. Guardrails
	// use Chaos collision. A distance limit stops the bike before it can explore off-road.
	FFlintImpl Impl(Owner,Cube,Cylinder,Base);
	auto* Ground=Impl.Part<UStaticMeshComponent>(true);
	Ground->SetStaticMesh(Cube);
	Ground->SetRelativeLocation(FVector(30000,30000,-50));
	Ground->SetRelativeScale3D(FVector(2650,1500,1));
	Ground->SetHiddenInGame(true);
	Ground->SetCastShadow(false);
	Ground->RegisterComponent();

	const FFlintRoute& Route=FFlintRoute::Get();
	FFlintScene S{Impl,Route.Road,Route.Length};
	UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_Flint.M_Flint"));
	if (!Material)
	{
		UE_LOG(LogTemp,Error,TEXT("Flint Bend surface material missing"));
		return;
	}
	FlintFields(S);
	BuildFlintWater(S);
	S.bCastLandscapeShadows=true;
	BuildFlintHomes(S);
	S.bCastLandscapeShadows=false;
	BuildFlintRoad(S);
	BuildFlintGroves(S);
	Impl.Register(Material);
	UE_LOG(LogTemp,Display,TEXT("Flint Bend length=%.2fm segments=%d triangles=%d chunks=%d instances=%d batches=%d setup=%.3fs"),
		Route.Length,Route.Road.Num(),Impl.Faces,Impl.Tiles.Num(),Impl.Instances,Impl.Batches.Num(),FPlatformTime::Seconds()-Start);
}

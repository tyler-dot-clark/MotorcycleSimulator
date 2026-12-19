#include "PracticeLot.h"
#include "CourseEvaluation.h"
#include "FlintScene.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

APracticeLot::APracticeLot()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("GroundOrigin")));
	RootComponent->SetMobility(EComponentMobility::Static);

	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-38, 48, 0));
	Sun->SetAtmosphereSunLight(true);
	Sun->SetIntensity(5.0f);
	Sun->SetLightColor(FLinearColor(1.0f, 0.93f, 0.81f));
	Sun->SetLightSourceAngle(1.5f);

	USkyAtmosphereComponent* Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);
	USkyLightComponent* Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->SetIntensity(1.2f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxAsset(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	Cube = BoxAsset.Object;
	Cone = ConeAsset.Object;
	Cylinder = CylinderAsset.Object;
	Surface = MaterialAsset.Object;
}

namespace PracticeLot
{
	using FBatch = UInstancedStaticMeshComponent;

	// The engine primitives are one metre across with their pivots at the centre.
	void Place(FBatch* Batch, FVector Center, FVector Size, double Yaw = 0)
	{
		Batch->AddInstance(FTransform(FRotator(0, Yaw, 0), Center, Size / 100.0));
	}

	void Stripe(FBatch* Paint, FVector Start, FVector End, double Width)
	{
		const FVector Line = End - Start;
		Place(Paint, (Start + End) * 0.5, FVector(Line.Size(), Width, 1), Line.Rotation().Yaw);
	}

	void Chevron(FBatch* Paint, FVector Tip, double Yaw)
	{
		const FRotator Heading(0, Yaw, 0);
		for (double Side : {-1.0, 1.0})
		{
			Stripe(Paint, Tip, Tip + Heading.RotateVector(FVector(-70, Side * 68, 0)), 20);
		}
	}

	void MarkCourse(FBatch* White, FBatch* Amber, FBatch* Mint)
	{
		using namespace PracticeCourse;
		// The 60 m approach leads into two tangent 12 m quarter circles.
		for (double Side : {-1.0, 1.0})
		{
			const double Offset = Side * HalfWidth;
			Stripe(White, FVector(StartX, -Radius + Offset, 0), FVector(RightEntryX, -Radius + Offset, 0), 12);
			Stripe(White, LeftGate + FVector(0, Offset, 0), Box + FVector(-BoxHalfLength, Offset, 0), 12);
			Place(Amber, Box + FVector(0, Offset, 0), FVector(2 * BoxHalfLength, 20, 1));
			Place(Amber, Box + FVector(Side * BoxHalfLength, 0, 0), FVector(20, 2 * HalfWidth, 1));

			constexpr int32 Segments = 24;
			for (int32 Index = 0; Index < Segments; ++Index)
			{
				const double A = 90.0 * Index / Segments;
				const double B = 90.0 * (Index + 1) / Segments;
				for (double Turn : {-1.0, 1.0})
				{
					const FVector Center(Turn > 0 ? RightEntryX : LeftGate.X, 0, 0);
					const FVector Edge(0, Turn * (-Radius + Offset), 0);
					const FVector Start = Center + FRotator(0, A, 0).RotateVector(Edge);
					const FVector End = Center + FRotator(0, B, 0).RotateVector(Edge);
					Stripe(White, Start, End, 12);
					if (Side > 0 && Index % 8 == 4)
					{
						const FVector Tip = Center + FRotator(0, A, 0).RotateVector(FVector(0, -Radius * Turn, 0));
						Chevron(Mint, Tip, A);
					}
				}
			}
		}
		Place(Mint, FVector(StartX, -Radius, 0.2), FVector(22, 2 * HalfWidth, 1));
		for (double X = StartX + 500.; X < RightEntryX; X += 1000.)
		{
			Chevron(Mint, FVector(X, -Radius, 0), 0);
			Place(Amber, FVector(X + 500, -Radius - HalfWidth - 100., 0), FVector(16, 130, 1));
		}
		Place(Mint, RightGate, FVector(2 * HalfWidth - 14., 20, 1));
		Place(Mint, LeftGate, FVector(20, 2 * HalfWidth - 14., 1));
	}
}

void APracticeLot::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (ActorHasTag(TEXT("FlintBend")))
	{
		CreateFlintScene(*this,Cube,Cylinder,Surface);
		return;
	}
	using namespace PracticeLot;

	// Populate each mesh/material group once, before registering its physics and render state.
	TArray<FBatch*> Batches;
	auto Batch = [&](UStaticMesh* Mesh, FLinearColor Color, bool bBlocks = false, bool bShadows = true)
	{
		FBatch* Group = NewObject<FBatch>(this);
		Group->SetupAttachment(RootComponent);
		Group->SetMobility(EComponentMobility::Static);
		Group->SetStaticMesh(Mesh);
		Group->SetCanEverAffectNavigation(false);
		Group->SetGenerateOverlapEvents(false);
		Group->SetCollisionProfileName(bBlocks ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Group->SetCastShadow(bShadows);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Surface, Group);
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Material->SetScalarParameterValue(TEXT("Roughness"), 0.87f);
		Group->SetMaterial(0, Material);
		Batches.Add(Group);
		return Group;
	};

	FBatch* Asphalt = Batch(Cube, {0.036f, 0.044f, 0.06f}, true);
	FBatch* Barrier = Batch(Cube, {0.4f, 0.43f, 0.45f}, true);
	Place(Asphalt, {0, 0, -20}, {12000, 8000, 40});
	FBatch* White = Batch(Cube, {0.84f, 0.86f, 0.82f}, false, false);
	FBatch* Amber = Batch(Cube, {1.0f, 0.37f, 0.025f}, false, false);
	FBatch* Mint = Batch(Cube, {0.04f, 0.8f, 0.63f}, false, false);
	MarkCourse(White, Amber, Mint);

	// Static gate cones leave four metres clear between their rubber feet.
	using namespace PracticeCourse;
	FBatch* Rubber = Batch(Cube, {0.024f, 0.03f, 0.038f}, true);
	FBatch* Orange = Batch(Cone, {1.0f, 0.13f, 0.01f}, true);
	FBatch* Reflector = Batch(Cylinder, {0.89f, 0.9f, 0.93f});
	for (double Side : {-1.0, 1.0})
	{
		const double FootOffset = Side * (HalfWidth + 20.);
		for (FVector Base : {RightGate + FVector(FootOffset, 0, 0), LeftGate + FVector(0, FootOffset, 0)})
		{
			Place(Rubber, Base + FVector(0, 0, 2), {40, 40, 4});
			Place(Orange, Base + FVector(0, 0, 44), {38, 38, 80});
			Place(Reflector, Base + FVector(0, 0, 41), {23, 23, 8});
			Place(Reflector, Base + FVector(0, 0, 60), {14, 14, 7});
		}
	}

	UTextRenderComponent* Stop = NewObject<UTextRenderComponent>(this);
	Stop->SetupAttachment(RootComponent);
	Stop->SetMobility(EComponentMobility::Static);
	Stop->SetRelativeLocationAndRotation(Box + FVector(0, 0, 1), FRotator(90, 180, 0));
	Stop->SetHorizontalAlignment(EHTA_Center);
	Stop->SetVerticalAlignment(EVRTA_TextCenter);
	Stop->SetText(FText::FromString(TEXT("STOP")));
	Stop->SetWorldSize(120);
	Stop->SetCastShadow(false);
	Stop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stop->RegisterComponent();

	// Parking bays, barrier caps and lighting poles give peripheral speed cues.
	FBatch* Steel = Batch(Cube, {0.065f, 0.1f, 0.13f});
	for (double Side : {-1.0, 1.0})
	{
		Place(Barrier, {Side * 6025, 0, 50}, {50, 8000, 100});
		Place(Barrier, {0, Side * 4025, 50}, {12100, 50, 100});
		Place(Steel, {Side * 6025, 0, 90}, {54, 8000, 20});
		Place(Steel, {0, Side * 4025, 90}, {12100, 54, 20});

		for (int32 Bay = -18; Bay <= 18; ++Bay)
		{
			Place(White, FVector(Bay * 300, Side * 3625, 0), {9, 500, 1});
		}
		for (int32 Post = -2; Post <= 2; ++Post)
		{
			const double X = Post * 2500;
			Place(Steel, {X, Side * 4110, 380}, {18, 18, 760});
			Place(Steel, {X, Side * 4000, 760}, {38, 240, 15});
			Place(White, {X, Side * 3920, 748}, {36, 72, 10});
			Place(Amber, {X, Side * 3996, 90}, {210, 5, 20});
		}
	}

	// A low garage, tree line and distant ridges give each heading a landmark.
	FBatch* Concrete = Batch(Cube, {0.52f, 0.54f, 0.54f});
	FBatch* Window = Batch(Cube, {0.045f, 0.14f, 0.21f});
	Place(Concrete, {7220, -2060, 320}, {1600, 2820, 640});
	Place(Steel, {7220, -2060, 650}, {1900, 3000, 40});
	Place(Amber, {6400, -2060, 418}, {65, 2830, 40});
	for (int32 Bay = 0; Bay < 5; ++Bay)
	{
		const double Y = -3180 + Bay * 560;
		Place(Steel, {6410, Y, 190}, {30, 490, 380});
		Place(Window, {6400, Y, 515}, {50, 525, 125});
		Place(Window, {6390, Y, 222}, {20, 430, 65});
	}

	FBatch* Grass = Batch(Cube, {0.15f, 0.24f, 0.115f}, false, false);
	Place(Grass, {0, 0, -90}, {65000, 65000, 60});
	FBatch* Pine = Batch(Cone, {0.035f, 0.125f, 0.091f});
	FBatch* Crown = Batch(Cone, {0.067f, 0.22f, 0.14f});
	FBatch* Ridge = Batch(Cone, {0.075f, 0.14f, 0.21f}, false, false);
	FRandomStream Random(8451);
	for (int32 Index = 0; Index < 160; ++Index)
	{
		const double Angle = 2 * UE_DOUBLE_PI * Index / 160;
		const double Scale = Random.FRandRange(1.0f, 1.6f);
		const double X = 9500 * Scale * FMath::Cos(Angle);
		const double Y = 6600 * Scale * FMath::Sin(Angle);
		const double H = Random.FRandRange(550.0f, 1500.0f);
		Place(Pine, {X, Y, H * 0.35 - 60}, {H * 0.5, H * 0.5, H * 0.7});
		Place(Crown, {X, Y, H * 0.65 - 60}, {H * 0.38, H * 0.38, H * 0.7});
		if (Index % 5 == 0)
		{
			const double Peak = Random.FRandRange(2300.0f, 5300.0f);
			Place(Ridge, {24000 * FMath::Cos(Angle), 24000 * FMath::Sin(Angle), Peak * 0.5 - 500},
				{18500, 17000, Peak});
		}
	}
	for (FBatch* Group : Batches)
	{
		Group->RegisterComponent();
	}
}

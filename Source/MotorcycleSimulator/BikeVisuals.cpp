#include "BikeVisuals.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace BikeArt
{
	constexpr float RadiusCm = 32.f;
	const FVector Headstock(42, 0, 100);
	const FVector FrontHub(70, 0, RadiusCm);
	const FVector RearHub(-70, 0, RadiusCm);
	const FColor Rubber(23, 25, 29);
	const FColor Graphite(50, 56, 65);
	const FColor Alloy(168, 182, 194);
	const FColor Copper(225, 146, 52);
	const FColor Red(204, 39, 24);
	const FColor Ice(115, 235, 238);

	USceneComponent* Pivot(USceneComponent* Parent, const FVector& Offset)
	{
		USceneComponent* Joint = NewObject<USceneComponent>(Parent->GetOwner());
		Joint->SetupAttachment(Parent);
		Joint->SetRelativeLocation(Offset);
		Joint->RegisterComponent();
		return Joint;
	}

	// Batch repeated detail by shape and finish within each moving assembly.
	struct FParts
	{
		USceneComponent* Parent;
		UStaticMesh* Block;
		UStaticMesh* Round;
		UStaticMesh* Ball;
		UMaterialInterface* Surface;
		TMap<FColor, UMaterialInstanceDynamic*> Finishes;
		TArray<UInstancedStaticMeshComponent*> Batches;

		void Add(UStaticMesh* Shape, FColor Tint, FVector Center, FVector Size, FRotator Angle = FRotator::ZeroRotator)
		{
			UMaterialInstanceDynamic*& Finish = Finishes.FindOrAdd(Tint);
			if (!Finish)
			{
				Finish = UMaterialInstanceDynamic::Create(Surface, Parent->GetOwner());
				Finish->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Tint));
				Finish->SetScalarParameterValue(TEXT("Roughness"), Tint == Rubber ? 0.92f : 0.38f);
			}

			UInstancedStaticMeshComponent** Found = Batches.FindByPredicate([&](UInstancedStaticMeshComponent* Batch)
			{
				return Batch->GetAttachParent() == Parent && Batch->GetStaticMesh() == Shape && Batch->GetMaterial(0) == Finish;
			});
			UInstancedStaticMeshComponent* Batch = Found ? *Found : nullptr;
			if (!Batch)
			{
				Batch = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
				Batch->SetupAttachment(Parent);
				Batch->SetStaticMesh(Shape);
				Batch->SetMaterial(0, Finish);
				Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Batch->SetGenerateOverlapEvents(false);
				Batch->SetCanEverAffectNavigation(false);
				Batches.Add(Batch);
			}
			Batch->AddInstance(FTransform(Angle, Center, Size / 100.0));
		}

		void Tube(FColor Tint, FVector A, FVector B, double Diameter)
		{
			const FVector Axis = B - A;
			Add(Round, Tint, (A + B) * 0.5, {Diameter, Diameter, Axis.Size()}, FRotationMatrix::MakeFromZ(Axis).Rotator());
		}

		void Wheel(USceneComponent* Hub, double Width)
		{
			Parent = Hub;
			// Rounded tire section and rim built along a circular centerline.
			for (int32 I = 0; I < 32; ++I)
			{
				const FRotator Angle(I * 11.25, 0, 0);
				const FVector Radial = Angle.RotateVector(FVector::UpVector);
				Add(Ball, Rubber, Radial * (RadiusCm - 5), {15, Width, 10}, Angle);
				Add(Block, Alloy, Radial * 22, {4.6, Width - 3, 2}, Angle);
			}
			for (int32 I = 0; I < 6; ++I)
			{
				const FRotator Angle(I * 60.0, 0, 0);
				Add(Block, Graphite, Angle.RotateVector({0, 0, 12}), {3, 4, 21}, Angle);
				Add(Round, Graphite, Angle.RotateVector({0, 7, 11}), {2, 2, 1.4}, FRotator(0, 0, 90));
			}
			Tube(Alloy, {0, -10, 0}, {0, 10, 0}, 10);
			Tube(Alloy, {0, 6.5, 0}, {0, 7.5, 0}, 27);
			Tube(Graphite, {0, 6, 0}, {0, 8, 0}, 16);
		}

		void Chassis()
		{
			// Sculpted fuel tank, cap, saddle and tail.
			Add(Ball, Red, {11, 0, 83}, {63, 42, 38}, FRotator(9, 0, 0));
			Tube(Alloy, {16, 0, 100}, {16, 0, 103}, 11);
			Tube(Graphite, {16, 0, 103}, {16, 0, 103.3}, 8);
			Add(Ball, Rubber, {-41, 0, 79}, {75, 34, 13}, FRotator(-6, 0, 0));
			Add(Ball, Red, {-56, 0, 75}, {69, 29, 12}, FRotator(-9, 0, 0));
			Add(Block, Red, {-87, 0, 79}, {6, 19, 5});

			// Parallel cylinder block, cooling fins, crankcase and exhaust.
			Add(Block, Graphite, {6, 0, 53}, {28, 29, 34}, FRotator(-15, 0, 0));
			for (double Z = 50; Z < 66; Z += 3)
			{
				Add(Block, Alloy, {8, 0, Z}, {34, 32, 1.3});
			}
			Tube(Graphite, {-5, -19, 35}, {-5, 19, 35}, 32);
			Tube(Alloy, {-5, -20, 35}, {-5, 20, 35}, 22);
			Tube(Alloy, {20, 6, 52}, {31, 6, 21}, 6);
			Tube(Alloy, {31, 6, 21}, {-38, 19, 22}, 6);
			Tube(Graphite, {-38, 19, 22}, {-82, 19, 39}, 13);
			Tube(Alloy, {-76, 19, 37}, {-83, 19, 39.6}, 13.5);

			for (double S : {-1., 1.})
			{
				Tube(Red, {-19, S * 13, 40}, {40, S * 6, 90}, 4);
				Tube(Red, {-19, S * 13, 40}, {-67, S * 11, 76}, 4);
				Tube(Red, {-19, S * 13, 40}, {-7, S * 16, 75}, 4);
				Tube(Graphite, {-19, S * 13, 40}, {-70, S * 11, 32}, 7);
				Tube(Alloy, {-57, S * 11, 34}, {-44, S * 11, 73}, 4);
				Tube(Copper, {-50, S * 11, 54}, {-44, S * 11, 73}, 7);
				Tube(Rubber, {-20, S * 12, 34}, {-20, S * 28, 34}, 4);
			}
		}

		// Coordinates below are relative to the steering head.
		void FrontEnd()
		{
			Add(Block, Graphite, {0, 0, 1}, {10, 26, 5});
			Add(Block, Graphite, {8, 0, -18}, {10, 26, 5});
			Add(Ball, Red, {24, 0, -33}, {44, 16, 6}, FRotator(7, 0, 0));
			Tube(Graphite, {9, 0, -11}, {22, 0, -11}, 21);
			Tube(Alloy, {21, 0, -11}, {24, 0, -11}, 21.5);
			Tube(FColor::White, {24, 0, -11}, {25, 0, -11}, 19);

			Tube(Alloy, {-9, -12, 8}, {-9, 12, 8}, 2.8);
			for (double S : {-1., 1.})
			{
				Tube(Alloy, {28, S * 10, -68}, {0, S * 10, 0}, 4.8);
				Tube(Copper, {15, S * 10, -36}, {-2, S * 10, 5}, 6.4);
				Tube(Alloy, {-2, S * 10, 5}, {-2.3, S * 10, 5.7}, 4.6);
				Tube(Graphite, {0, S * 6, 0}, {-9, S * 6, 8}, 4);
				Add(Block, Graphite, {-9, S * 6, 9}, {7, 4, 2.6});
				for (double X : {-11., -7.})
				{
					Tube(Alloy, {X, S * 6, 10}, {X, S * 6, 10.7}, 1.4);
				}

				// Swept bars, ribbed rubber grips, switch housings and lever ends.
				const FVector Bend(-12, S * 21, 13);
				const FVector End(-20, S * 41, 11);
				const FVector Direction = (End - Bend).GetSafeNormal();
				Tube(Alloy, {-9, S * 11, 8}, Bend, 2.7);
				Tube(Alloy, Bend, End, 2.7);
				Tube(Rubber, End - Direction * 14, End, 3.9);
				for (double D = 1; D < 14; D += 1.3)
				{
					Tube(Graphite, End - Direction * D, End - Direction * (D + 0.24), 4.1);
				}
				Tube(Alloy, End, End + Direction * 1.2, 4.1);
				Tube(Graphite, End + Direction, End + Direction * 3, 3.6);
				Tube(Graphite, End - Direction * 20, End - Direction * 14, 6.7);
				const FRotator SwitchAngle(0, S * 22, 0);
				Add(Block, S > 0 ? Red : Alloy, {-16, S * 24, 14}, {2, 3.6, 2}, SwitchAngle);
				Add(Block, Rubber, {-16.8, S * 24, 11.7}, {2, 2.8, 1.4}, SwitchAngle);
				Tube(Graphite, Bend, {-6, S * 23, 13}, 3.6);
				Tube(Alloy, {-6, S * 23, 13}, {-11, S * 40, 11}, 1.3);
				Add(Ball, Alloy, {-11, S * 40, 11}, {2.3, 2.3, 2.3});
			}
			Add(Block, Graphite, {-6, 21, 16}, {6, 9, 5});
			Add(Block, Rubber, {-6, 21, 18.6}, {6.4, 9.4, 1});
		}

		UTextRenderComponent* Dashboard(UMaterialInterface* TextMaterial)
		{
			Tube(Graphite, {0, 0, 2}, {6, 0, 15}, 5);
			const FVector Center(3, 0, 18);
			const FRotator Facing(20, 180, 0);
			const auto At = [&](double Depth, double Right, double Up)
			{
				return Center + Facing.RotateVector({Depth, -Right, Up});
			};
			Add(Block, Graphite, Center, {5, 24, 13}, Facing);
			Add(Block, Rubber, At(2.5, 0, 0), {0.4, 22.8, 11.8}, Facing);
			Add(Block, Ice, At(2.75, 0, 4.9), {0.2, 21, 0.3}, Facing);

			const auto Label = [&](double X, double Y, float Size, FColor Tint, const TCHAR* Value)
			{
				UTextRenderComponent* Text = NewObject<UTextRenderComponent>(Parent->GetOwner());
				Text->SetupAttachment(Parent);
				Text->SetRelativeLocationAndRotation(At(2.9, X, Y), Facing);
				Text->SetTextMaterial(TextMaterial);
				Text->SetTextRenderColor(Tint);
				Text->SetWorldSize(Size);
				Text->SetHorizontalAlignment(EHTA_Center);
				Text->SetVerticalAlignment(EVRTA_TextCenter);
				Text->SetText(FText::AsCultureInvariant(Value));
				Text->RegisterComponent();
				return Text;
			};
			Label(5.7, -2.3, 2.5f, FColor::White, TEXT("km/h"));
			Label(5.7, 1.6, 2.4f, Ice, TEXT("ASST"));
			return Label(-4, 0, 8.6f, FColor::White, TEXT("0"));
		}
	};
}

UBikeVisuals::UBikeVisuals()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rod(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Text(TEXT("/Engine/EngineMaterials/UnlitText"));
	Cube = Block.Object;
	Cylinder = Rod.Object;
	Sphere = Ball.Object;
	Paint = Surface.Object;
	DisplayMaterial = Text.Object;
}

void UBikeVisuals::BeginPlay()
{
	Super::BeginPlay();

	using namespace BikeArt;
	Steering = Pivot(this, Headstock);
	FrontWheel = Pivot(Steering, FrontHub - Headstock);
	RearWheel = Pivot(this, RearHub);

	FParts Parts{this, Cube, Cylinder, Sphere, Paint, {}, {}};
	Parts.Chassis();
	Parts.Parent = Steering;
	Parts.FrontEnd();
	SpeedReadout = Parts.Dashboard(DisplayMaterial);
	Parts.Wheel(FrontWheel, 12);
	Parts.Wheel(RearWheel, 16);
	for (UInstancedStaticMeshComponent* Batch : Parts.Batches)
	{
		Batch->RegisterComponent();
	}
}

void UBikeVisuals::UpdatePose(float LeanDegrees, float Steer, float DistanceCm, float SpeedKmh)
{
	if (!Steering)
	{
		return;
	}
	SetRelativeRotation(FRotator(0, 0, LeanDegrees));
	const FVector Axis = (BikeArt::Headstock - BikeArt::FrontHub).GetSafeNormal();
	Steering->SetRelativeRotation(FQuat(Axis, FMath::DegreesToRadians(12.f * Steer)));

	WheelDegrees = FMath::UnwindDegrees(WheelDegrees - FMath::RadiansToDegrees(DistanceCm / BikeArt::RadiusCm));
	const FRotator Spin(WheelDegrees, 0, 0);
	FrontWheel->SetRelativeRotation(Spin);
	RearWheel->SetRelativeRotation(Spin);

	const int32 Kmh = FMath::RoundToInt(SpeedKmh);
	if (DisplayedKmh != Kmh)
	{
		DisplayedKmh = Kmh;
		SpeedReadout->SetText(FText::AsNumber(Kmh));
	}
}

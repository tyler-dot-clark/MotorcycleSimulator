#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BikeVisuals.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UTextRenderComponent;

/** Cosmetic rig with the origin on the ground, halfway between the contact patches. */
UCLASS()
class MOTORCYCLESIMULATOR_API UBikeVisuals : public USceneComponent
{
	GENERATED_BODY()

public:
	UBikeVisuals();

	/** Travel since last frame in cm. Positive roll and steering move the rider right. */
	void UpdatePose(float LeanDegrees, float Steer, float DistanceCm, float SpeedKmh);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cylinder;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Sphere;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Paint;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DisplayMaterial;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Steering;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> FrontWheel;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> RearWheel;

	UPROPERTY(Transient)
	TObjectPtr<UTextRenderComponent> SpeedReadout;

	float WheelDegrees = 0.f;
	int32 DisplayedKmh = INDEX_NONE;
};

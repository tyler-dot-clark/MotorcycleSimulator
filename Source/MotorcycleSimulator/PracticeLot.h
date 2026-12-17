#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PracticeLot.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** Fixed parking course and daylight for the empty practice map. All dimensions in cm. */
UCLASS()
class MOTORCYCLESIMULATOR_API APracticeLot : public AActor
{
	GENERATED_BODY()

public:
	APracticeLot();

protected:
	virtual void PostInitializeComponents() override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cone;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cylinder;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Surface;
};

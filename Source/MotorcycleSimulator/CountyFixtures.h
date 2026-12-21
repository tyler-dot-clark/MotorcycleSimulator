#pragma once

#include "County.h"
#include "CountyClock.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace CountyFixtures
{
	inline bool Enabled()
	{
		return County::Enabled() && County::Enhanced() && FApp::CanEverRender();
	}

	// Registration is done once with the world. The clock scales peak intensity,
	// and the renderer fades each pool over the last third of its range.
	// Positions and distances are county metres, half-angles are degrees.
	inline void Pool(FFlintScene& S,FVector Lens,FVector Aim,FLinearColor Tint,float Peak,
		float RadiusM,float Inner,float Outer,float Threshold,float DrawM)
	{
		auto& Owner=S.Owner();
		auto* Light=NewObject<USpotLightComponent>(&Owner);
		Light->SetupAttachment(Owner.GetRootComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetRelativeLocationAndRotation(Lens*100.,(Aim-Lens).Rotation());
		Light->SetCastShadows(false);
		Light->SetSpecularScale(.24f);
		Light->SetVolumetricScatteringIntensity(0.f);
		Light->SetIntensityUnits(ELightUnits::Unitless);
		Light->SetUseInverseSquaredFalloff(false);
		Light->SetLightFalloffExponent(1.45f);
		Light->SetLightColor(Tint);
		Light->SetIntensity(Peak);
		Light->SetAttenuationRadius(RadiusM*100.f);
		Light->SetOuterConeAngle(Outer);
		Light->SetInnerConeAngle(Inner);
		Light->SetMaxDrawDistance(DrawM*100.f);
		Light->SetMaxDistanceFadeRange(DrawM*35.f);
		Light->RegisterComponent();
		CountyClock::Fixture(*Light,Threshold);
	}

	// Existing frames and blinds remain in front. Share one animated finish
	// per circuit. A distant luminous pane costs no local light or shadow.
	struct FCircuit
	{
		AActor& Owner;
		UStaticMesh* Cube;
		UMaterialInstanceDynamic* Finish=nullptr;

		FCircuit(FFlintScene& S,FLinearColor Warm,float Threshold,FLinearColor Unlit={.035f,.055f,.068f})
			: Owner(S.Owner()), Cube(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
			auto* White=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
			if (!Cube || !Material || !White) return;
			Finish=UMaterialInstanceDynamic::Create(Material,&Owner);
			Finish->SetTextureParameterValue(TEXT("Texture"),White);
			CountyClock::Window(*Finish,TEXT("Color"),Unlit,Warm,Threshold);
		}

		void Panel(FVector Center,FVector Size,double Yaw=0.) const
		{
			if (!Finish) return;
			auto* Part=NewObject<UStaticMeshComponent>(&Owner);
			Part->SetupAttachment(Owner.GetRootComponent());
			Part->SetMobility(EComponentMobility::Static);
			Part->SetGenerateOverlapEvents(false);
			Part->SetCanEverAffectNavigation(false);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCastShadow(false);
			Part->SetStaticMesh(Cube);
			Part->SetRelativeTransform(FTransform(FRotator(0.,Yaw,0.),Center*100.,Size));
			Part->SetMaterial(0,Finish);
			Part->RegisterComponent();
		}
	};
}

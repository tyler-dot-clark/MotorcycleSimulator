// Shared ArtLab accent bindings. The county and each live district own separate groups.
	struct FAccent
	{
		UInstancedStaticMeshComponent* Group=nullptr;
		TArray<FTransform> Poses;
		double Span=0.;
	};
	static void AccentMeshes(FFlintScene& S,FAccent (&Forms)[7])
	{
		const TCHAR* Names[]={TEXT("58_B"),TEXT("58_C"),TEXT("58_F"),TEXT("59_B"),TEXT("59_C"),TEXT("71_C"),TEXT("71_F")};
		for (int32 I=0;I<7;++I)
		{
			auto& F=Forms[I];
			const FString Key=FString(TEXT("SM_"))+Names[I];
			const FString Path=TEXT("/Game/Study/Meshes/")+Key;
			auto* Mesh=FPackageName::DoesPackageExist(Path) ? LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+Key)):nullptr;
			auto* Mat=Mesh ? Mesh->GetMaterial(0):nullptr;
			if (Mesh && I<5)
			{
				const FString Name=I<3 ? TEXT("M_Soft58"):TEXT("M_Soft59");
				const FString Soft=TEXT("/Game/Study/Materials/")+Name;
				Mat=FPackageName::DoesPackageExist(Soft) ? LoadObject<UMaterialInterface>(nullptr,*(Soft+TEXT(".")+Name)):nullptr;
			}
			if (!Mesh || !Mat || !Mesh->GetMaterial(1))
			{
				UE_LOG(LogTemp,Warning,TEXT("Veg04 missing accent=%s, keeping original floor"),*Key);
				continue;
			}
			const FBox Box=Mesh->GetBoundingBox();
			const FVector Max=Box.Min.GetAbs().ComponentMax(Box.Max.GetAbs())*.01;
			F.Span=Max.Size2D()+Max.Z*.35;
			auto* Group=NewObject<UInstancedStaticMeshComponent>(&S.Owner(),NAME_None,RF_Transient);
			Group->SetupAttachment(S.Owner().GetRootComponent());
			Group->SetMobility(EComponentMobility::Movable);
			Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Group->SetGenerateOverlapEvents(false);
			Group->SetCanEverAffectNavigation(false);
			Group->SetCastShadow(false);
			Group->SetVisibleInRayTracing(false);
			Group->SetStaticMesh(Mesh);
			Group->SetMaterial(0,Mat);
			CountyGraphics::AddPlants(Group,true,6900,11600);
			Group->RegisterComponent();
			F.Group=Group;
		}
	}

// Included by BoathousePlaces. Only populated for the opted-in editor ride.
// Decorative batches are independent of the original scenery contact proxies.
namespace FarmCraft
{
	enum EFinish { Oxide, Timber, Iron, Door, Tube, Tin, Roll, Num };
	struct FSet
	{
		bool Ready=false,Inventory=false;
		UMaterialInterface* Materials[Num]{};
		UStaticMesh* Straw=nullptr;
		void Load()
		{
			Inventory=FParse::Param(FCommandLine::Get(),TEXT("FarmInventory"));
			const TCHAR* Sources[]={TEXT("Farm_1226/M_Oxide"),TEXT("Farm_1226/M_Wood"),TEXT("Farm_1226/M_Forged"),
				TEXT("Farm_1226/M_Recess"),TEXT("Pasture3E/MI_Zinc"),TEXT("Batch01/Materials/M_Metal"),TEXT("Batch01/Meshes/SM_Bale")};
			for (int32 I=0;I<Num;++I)
			{
				const FString Path=I==Roll && FParse::Param(FCommandLine::Get(),TEXT("Valley02")) ? FString(TEXT("/Game/ValleyLife/FC_CR_019_r01/SM_Main")) : FString(TEXT("/Game/ArtLab/"))+Sources[I];
				const FString Asset=Path+TEXT(".")+FPackageName::GetShortName(Path);
				if (FPackageName::DoesPackageExist(Path))
				{
					if (I==Roll) Straw=LoadObject<UStaticMesh>(nullptr,*Asset);
					else Materials[I]=LoadObject<UMaterialInterface>(nullptr,*Asset);
				}
				if (I==Roll ? !Straw : !Materials[I])
				{
					UE_LOG(LogTemp,Warning,TEXT("Farm3E craft fallback=%s"),*Path);
					return;
				}
			}
			Ready=true;
			UE_LOG(LogTemp,Display,TEXT("Farm3E craft ready=1 materials=6 mesh=1"));
		}
	};

	struct FBatch
	{
		const FSite& Site;
		const FSet& Set;
		const TCHAR* Role;
		UInstancedStaticMeshComponent* Groups[Num*2]{};
		int32 Count=0;

		void Part(EFinish Finish,const FTransform& Pose,bool Round=false)
		{
			auto*& Group=Groups[Finish*2+int32(Round)];
			if (!Group)
			{
				auto& Impl=Site.S.Impl;
				Group=Impl.Part<UInstancedStaticMeshComponent>();
				Group->SetStaticMesh(Finish==Roll ? Set.Straw : Round ? Impl.Round : Impl.Cube);
				if (Finish!=Roll)
				{
					UMaterialInstanceDynamic* Mat=UMaterialInstanceDynamic::Create(Set.Materials[Finish],Group);
					const FVector Origin=Impl.Owner.GetActorTransform().TransformPosition(Site.P*100.);
					Mat->SetVectorParameterValue(TEXT("FarmOrigin"),FLinearColor(Origin));
					Mat->SetScalarParameterValue(TEXT("FarmYaw"),float(FMath::Atan2(Site.T.Y,Site.T.X)));
					Group->SetMaterial(0,Mat);
				}
			}
			Group->AddInstance(Pose);
			++Site.S.Impl.Instances;
			++Count;
		}

		void Box(EFinish Finish,double X,double Y,double Z,FVector Size,bool Solid=false)
		{
			const FVector At=Site.At(X,Y,Z);
			const double Yaw=Site.T.Rotation().Yaw;
			Part(Finish,FTransform(FRotator(0.,Yaw,0.),100.*At,Size));
			if (Solid) Site.S.Obstacle(At,Size,Yaw,ECountyLayer::Wood);
		}

		void Bar(EFinish Finish,FVector A,FVector B,double Width,double Height)
		{
			const FVector P=Site.At(A.X,A.Y,A.Z),Q=Site.At(B.X,B.Y,B.Z);
			Part(Finish,FTransform((Q-P).Rotation(),(P+Q)*50.,FVector((Q-P).Size(),Width,Height)));
		}

		void Rod(EFinish Finish,FVector A,FVector B,double Radius)
		{
			const FVector P=Site.At(A.X,A.Y,A.Z),Q=Site.At(B.X,B.Y,B.Z);
			Part(Finish,FTransform(FQuat::FindBetweenNormals(FVector::UpVector,(Q-P).GetSafeNormal()),
				(P+Q)*50.,FVector(2.*Radius,2.*Radius,(Q-P).Size())),true);
		}

		void FinishBatch()
		{
			for (int32 I=0;I<Num;++I)
			{
				int32 N=0;
				for (int32 J=0;J<2;++J)
					if (auto* Group=Groups[2*I+J])
					{
						N+=Group->GetInstanceCount();
						Group->RegisterComponent();
					}
				if (Set.Inventory && N)
					UE_LOG(LogTemp,Display,TEXT("FarmInventory craft x=%.4f y=%.4f z=%.4f role=%s asset=%s count=%d"),
						Site.P.X,Site.P.Y,Site.P.Z,Role,I==Roll ? *Set.Straw->GetPathName() : *Set.Materials[I]->GetPathName(),N);
			}
		}
	};
}

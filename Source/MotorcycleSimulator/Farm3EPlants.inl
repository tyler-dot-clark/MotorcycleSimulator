// Private cleared ArtLab mesh slots. One movable group per botanical
// template uses the same stable instance IDs and 125 m pages as the floor.
struct FStudyPlants
{
	struct FForm
	{
		UInstancedStaticMeshComponent* Group=nullptr;
		FName Name;
		FString Asset;
		FVector Extent;
		int32 Prepared=0;
		TSet<FIntPoint> Pages;
	};
	TArray<FForm> Forms;
	bool Audit=FParse::Param(FCommandLine::Get(),TEXT("FarmInventory"));
	FString Rows;
	int32 Submitted=0;
	int32 Rejected=0;
	uint32 Signature=0;
	enum {Herbs=0,Grass=11,Straw=16,Rake=21,Chip=22};

	bool Start(FFlintScene& S)
	{
		TArray<UStaticMesh*> Meshes;
		auto Add=[&](FString Path)
		{
			const FString Ref=Path+TEXT(".")+FPaths::GetCleanFilename(Path);
			auto* Mesh=FPackageName::DoesPackageExist(Path) ? LoadObject<UStaticMesh>(nullptr,*Ref) : nullptr;
			if (!Mesh) return false;
			for (int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
				if (!Mesh->GetMaterial(I)) return false;
			Meshes.Add(Mesh);
			return true;
		};
		// Complete selection first. No half-populated register on failure.
		for (int32 I=0;I<11;++I)
			if (!Add(FString::Printf(TEXT("/Game/ArtLab/Batch01/Meshes/SM_Weed%c"),'A'+I))) return false;
		for (const TCHAR* Slot:{TEXT("41_A"),TEXT("41_D"),TEXT("41_E"),TEXT("41_G"),TEXT("41_H"),
			TEXT("42_B"),TEXT("42_D"),TEXT("42_E"),TEXT("42_F"),TEXT("42_G")})
			if (!Add(FString(TEXT("/Game/ArtLab/Batch02/Meshes/SM_"))+Slot)) return false;
		if (!Add(TEXT("/Engine/BasicShapes/Plane")) || !Add(TEXT("/Engine/BasicShapes/Sphere"))) return false;
		auto Material=[](const TCHAR* Path)->UMaterialInterface*
		{
			if (!FPackageName::DoesPackageExist(Path)) return nullptr;
			const FString Asset=FString(Path)+TEXT(".")+FPaths::GetCleanFilename(Path);
			return LoadObject<UMaterialInterface>(nullptr,*Asset);
		};
		auto* Mask=Material(TEXT("/Game/ArtLab/Pasture3E/MI_Rake"));
		auto* Stone=Material(TEXT("/Game/ArtLab/Pasture3E/MI_Chip"));
		auto* Green=Material(TEXT("/Game/ArtLab/Farm_1226/M_Hedgerow"));
		auto* Far=Material(TEXT("/Game/ArtLab/Farm_1226/M_HedgerowFar"));
		if (!Mask || !Stone || !Green || !Far) return false;
		for (int32 I=0;I<Meshes.Num();++I)
		{
			auto& Form=Forms.AddDefaulted_GetRef();
			Form.Asset=I==Rake ? Mask->GetPathName():I==Chip ? Stone->GetPathName():Meshes[I]->GetPathName();
			Form.Name=FName(*(FString(TEXT("Farm3E_"))+Meshes[I]->GetName()));
			const FBox Box=Meshes[I]->GetBoundingBox();
			Form.Extent=Box.Min.GetAbs().ComponentMax(Box.Max.GetAbs())*.01;
			auto* Group=NewObject<UInstancedStaticMeshComponent>(&S.Owner(),NAME_None,RF_Transient);
			Group->SetupAttachment(S.Owner().GetRootComponent());
			Group->SetMobility(EComponentMobility::Movable);
			Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Group->SetGenerateOverlapEvents(false);
			Group->SetCanEverAffectNavigation(false);
			Group->SetCastShadow(false);
			Group->SetVisibleInRayTracing(false);
			Group->SetRemoveSwap();
			Group->SetStaticMesh(Meshes[I]);
			if (I==Rake) Group->SetMaterial(0,Mask);
			if (I==Chip) Group->SetMaterial(0,Stone);
			// auditFinal.json assigns both overrides to the green swaths.
			if (I>=Grass && I<Straw)
			{
				Group->SetMaterial(0,Green);
				Group->SetMaterial(1,Far);
			}
			CountyGraphics::AddPlants(Group,true,I>=Rake ? 0:I<Grass ? 4000:3300,I>=Rake ? 1800:I<Grass ? 9000:7200);
			Group->RegisterComponent();
			Form.Group=Group;
		}
		if (Audit) Rows=TEXT("asset,role,x_m,y_m,z_m,radius_m,height_m,yaw_deg,page_x,page_y\n");
		return true;
	}

	// Like Farm3E, sparse flattened stones sit on the margin. Never add
	// simulated geometry, affect tyre support or put grit on the sealed cue.
	void Grit(const Saddle::FRoad& Road)
	{
		const auto& Land=FireTower::Data();
		auto& Form=Forms[Chip];
		for (uint32 I=0;I<Road.Count;++I)
		{
			const auto& A=Land.Samples[Road.First+I];
			if (A.S<Road.Begin+8. || A.S>Road.End-8.) continue;
			for (double Side:{-1.,1.})
			{
				const uint32 Seed=SeedAt(Road.SourceId*40750u+(Side>0. ? 1u:2u),A.X,A.Y);
				FRandomStream Dice{int32(Seed)};
				const double Margin=Road.HalfWidth+Dice.FRandRange(-.36f,.54f);
				const int32 N=Dice.RandRange(1,5);
				for (int32 J=0;J<N;++J)
				{
					const double U=Dice.FRandRange(-.3f,.3f),V=Margin+Dice.FRandRange(-.11f,.11f);
					const double X=A.X+A.TX*U-A.TY*V*Side,Y=A.Y+A.TY*U+A.TX*V*Side;
					FireTowerData::Hit H;
					if (!Land.Query(X,Y,H)) continue;
					const auto& Info=Saddle::FaceInfo(H.FaceIndex);
					if (Info.Road!=Road.Road || Info.Junction || Info.Role>2 ||
						(Info.Material!=2 && Info.Material!=3)) continue;
					const double D=Dice.FRandRange(.012f,.046f);
					if (V-D*.5<Road.HalfWidth*(Info.Role==1 ? .815:1.)) continue;
					const double Yaw=Dice.FRandRange(-180.f,180.f);
					const auto Rot=FRotationMatrix::MakeFromZX(FVector(H.NX,H.NY,H.NZ),
						Horizontal(FMath::DegreesToRadians(Yaw))).ToQuat();
					const FVector At(X,Y,H.Z-.0009);
					const FIntPoint Page(FMath::FloorToInt32(X/DetailM),FMath::FloorToInt32(Y/DetailM));
					auto& Batch=Floor.Patches.FindOrAdd(FIntVector(Page.X,Page.Y,DetailM)).Plants.FindOrAdd(Form.Name);
					Batch.Mesh=Form.Group;
					Batch.Poses.Emplace(Rot,At*100.,FVector(D,.71*D,.32*D));
					Form.Pages.Add(Page);
					++Form.Prepared;
					++Submitted;
					Signature^=SeedAt(Seed,X,Y);
					if (Audit)
						Rows+=FString::Printf(TEXT("%s,aggregate,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%d,%d\n"),
							*Form.Asset,X,Y,At.Z,D*.5,D*.32,Yaw,Page.X,Page.Y);
				}
			}
		}
	}

	bool Place(FVector At,FVector Normal,uint32 Seed,bool Hay,bool Verge,bool Ripe,bool Shade,
		bool Fringe,double Phase,bool Border)
	{
		// Lab distribution weights. Keep model/scale choices independent
		// of the stream traversal and the proposal sequence.
		FRandomStream Pick{int32(Seed^32861422u)};
		const bool Weed=!Hay && !Ripe && Pick.FRand()<(Border ? .16f:Fringe ? .11f:.32f);
		const int32 GreenMix[]={0,0,0,1,1,2,2,3,4,4};
		const int32 DryMix[]={0,1,2,2,3,4,4};
		const int32 HerbMix[]={0,1,1,1,2,2,3,4,5,6,7,7,8,9,9,10};
		const int32 ClippedMix[]={4,2,3,3,4};
		const int32 Slot=Hay ? Rake : Weed ? Herbs+HerbMix[Pick.RandHelper(UE_ARRAY_COUNT(HerbMix))] :
			Ripe ? Straw+(Fringe ? (Pick.FRand()<.33f ? 3:4) : DryMix[Pick.RandHelper(UE_ARRAY_COUNT(DryMix))]) :
			Grass+(Fringe && !Border ? ClippedMix[Pick.RandHelper(UE_ARRAY_COUNT(ClippedMix))] : GreenMix[Pick.RandHelper(UE_ARRAY_COUNT(GreenMix))]);
		auto& Form=Forms[Slot];
		const double Width=Weed ? Pick.FRandRange(.78f,1.72f) : Ripe ? Pick.FRandRange(.58f,1.09f) :
			Pick.FRandRange(.74f,1.50f);
		const double Height=Width*(Verge ? .66+.52*Phase:1.)*(Shade ? .86:1.13);
		const double Yaw=Hay ? (Pick.FRand()<.5f ? -34.:146.)+Pick.FRandRange(-42.f,42.f) : Pick.FRand()*360.;
		FVector Scale(Width,Width,Height);
		FQuat Turn=FRotationMatrix::MakeFromZX(Normal,Horizontal(FMath::DegreesToRadians(Yaw))).ToQuat();
		if (Hay)
		{
			Scale=FVector(.125,Pick.FRandRange(.20f,.36f),1.);
			Turn=Turn*FRotator(Pick.FRandRange(68.f,101.f),0.,0.).Quaternion();
			At.Z+=.0487;
		}
		else
		{
			if (Border)
			{
				// Windrows on the unmown side of the working yard. Keep the
				// botanical variation, but avoid a uniform hedge of tall tips.
				const double Lip=Pick.FRandRange(.13f,.27f)*(.78+.52*Phase);
				Scale.Z=FMath::Clamp(Lip/FMath::Max(.04,Form.Extent.Z),.44,1.68);
			}
			else if (Fringe) Scale=FVector(Width,Width,Pick.FRandRange(.29f,.78f)*(Shade ? .86:1.23))*(Ripe ? .58:1.);
			At.Z-=Weed ? .0018:.005;
		}
		// 0.8 m is also the halo tested by FGuard. Include lean on slopes.
		const FVector Span=Form.Extent*Scale;
		const double Radius=Hay ? Span.Size() : Span.Size2D()+Span.Z*Normal.Size2D();
		if (Radius>.8) {++Rejected; return false;}
		const FIntPoint Page(FMath::FloorToInt32(At.X/DetailM),FMath::FloorToInt32(At.Y/DetailM));
		const FIntVector Key(Page.X,Page.Y,DetailM);
		auto& Batch=Floor.Patches.FindOrAdd(Key).Plants.FindOrAdd(Form.Name);
		Batch.Mesh=Form.Group;
		Batch.Poses.Emplace(Turn,At*100.,Scale);
		Form.Pages.Add(Page);
		++Form.Prepared;
		++Submitted;
		Signature^=SeedAt(Seed^uint32(Slot),Scale.X,Scale.Z);
		if (Audit)
			Rows+=FString::Printf(TEXT("%s,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%d,%d\n"),*Form.Asset,
				Hay ? TEXT("stubble"):Border ? TEXT("border"):Fringe ? TEXT("regrowth"):Verge ? TEXT("verge"):TEXT("fence"),
				At.X,At.Y,At.Z,Radius,Span.Z,Yaw,Page.X,Page.Y);
		return true;
	}

	void Report() const
	{
		if (Forms.IsEmpty()) return;
		for (const auto& Form:Forms)
			UE_LOG(LogTemp,Display,TEXT("Farm3E plant asset=%s group=%s prepared=%d pages=%d"),
				*Form.Asset,*Form.Name.ToString(),Form.Prepared,Form.Pages.Num());
		UE_LOG(LogTemp,Display,TEXT("Farm3E planting templates=%d prepared=%d rejected=%d signature=%08x"),
			Forms.Num(),Submitted,Rejected,Signature);
		if (Audit && !FFileHelper::SaveStringToFile(Rows,*(FPaths::ProjectSavedDir()/TEXT("FarmPlants.csv")),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
			UE_LOG(LogTemp,Error,TEXT("Farm3E plant inventory write failed"));
	}
};

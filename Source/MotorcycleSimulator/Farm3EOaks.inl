// Included inside SaddleWoods. Swap only the detailed render layer, keeping
// the source trunk obstacle, crash envelope, root, yaw and distant core.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
struct FOakStudy
{
	UInstancedStaticMeshComponent* Shade=nullptr;
	UInstancedStaticMeshComponent* Stand=nullptr;
	TMap<uint32,double> Selected;
	TSet<FIntVector> Pages;
	int32 OpenCount=0,StandCount=0;
	uint32 Digest=0;
	bool bInventory=false;

	static UInstancedStaticMeshComponent* Group(FFlintScene& S,UStaticMesh* Asset,bool bOpen,bool bSkyline=false,bool bResident=false)
	{
		auto* ISM=NewObject<UInstancedStaticMeshComponent>(&S.Owner(),NAME_None,RF_Transient);
		ISM->SetupAttachment(S.Owner().GetRootComponent());
		ISM->SetMobility(EComponentMobility::Movable);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCanEverAffectNavigation(false);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetStaticMesh(Asset);
		ISM->SetVisibleInRayTracing(false);
		ISM->SetRemoveSwap();
		// Only the few authored open-grown specimens need the full source.
		ISM->bOverrideMinLOD=true;
		ISM->MinLOD=bOpen ? 0 : 1;
		ISM->SetCastShadow(Saddle::Layer()>=3 && !Saddle::OmitCaster(TEXT("Trees")));
		ISM->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Rigid;
		// Roadside has a permanent porous heart and a separate distant
		// fork. Retire the high-cost scanned tips before they alias.
		if (!bResident)
		{
			if (bSkyline) CountyGraphics::AddPlants(ISM,false,13700,22800);
			else CountyGraphics::AddPlants(ISM,false,19100,28700);
		}
		ISM->RegisterComponent();
		return ISM;
	}

	void Prepare(FFlintScene& S,const TArray<uint8>& Bytes,uint32 Count)
	{
		const TCHAR* Package=TEXT("/Game/ArtLab/Batch01/Meshes/SM_Oak");
		UStaticMesh* Asset=FPackageName::DoesPackageExist(Package) ?
			LoadObject<UStaticMesh>(nullptr,*(FString(Package)+TEXT(".SM_Oak"))) : nullptr;
		if (Asset)
			UE_LOG(LogTemp,Display,TEXT("FarmOak loaded size=%s lods=%d slots=%d"),*Asset->GetBoundingBox().GetSize().ToString(),Asset->GetNumLODs(),Asset->GetStaticMaterials().Num());
		if (!Asset || Asset->GetNumLODs()<4 || Asset->GetStaticMaterials().Num()<2 ||
			!Asset->GetMaterial(0) || !Asset->GetMaterial(1) ||
			!FMath::IsWithinInclusive(Asset->GetBoundingBox().GetSize().Z,970.,980.))
		{
			UE_LOG(LogTemp,Display,TEXT("FarmOak active=0 fallback=missing_mesh_materials_or_LODs"));
			return;
		}
		for (int32 L=0;L<Asset->GetNumLODs();++L)
			UE_LOG(LogTemp,Display,TEXT("FarmOak lod=%d triangles=%d"),L,Asset->GetNumTriangles(L));

		struct FCandidate
		{
			uint32 Index,Seed;
			FVector2D XY;
			double Radius,Clearance,Priority;
		};
		TArray<FCandidate> Candidates;
		TMap<FIntPoint,TArray<int32>> Buckets;
		auto Cell=[](double V){return FMath::FloorToInt32(V/20.);};
		for (uint32 I=0;I<Count;++I)
		{
			FSite Row;
			FMemory::Memcpy(&Row,Bytes.GetData()+12+I*sizeof(FSite),sizeof(Row));
			if (Row.Code>=32 || Row.Code==7 || Row.Code==8) continue;
			const bool bOpen=Saddle::IsShadeTree(Row.X,Row.Y);
			if (!bOpen && Row.Distance>45.) continue;
			const uint32 Seed=Farm3ECover::SeedAt(0x73656164u+Row.Code,Row.X,Row.Y);
			const double Rank=bOpen ? -100. : .025*Row.Distance+(Seed%97)/97.-.06*Row.Height;
			const double R=Row.Radius;
			const int32 Index=Candidates.Add(FCandidate{I,Seed,{Row.X,Row.Y},R,R,Rank});
			for (int32 X=Cell(Row.X-R-1.);X<=Cell(Row.X+R+1.);++X)
				for (int32 Y=Cell(Row.Y-R-1.);Y<=Cell(Row.Y+R+1.);++Y)
					Buckets.FindOrAdd(FIntPoint(X,Y)).Add(Index);
		}
		// The source oak carries low branches. Cap their complete radial
		// footprint against the actual surface boxes including working drives,
		// aprons and gates, rather than assuming road distance is clear space.
		const auto& Land=FireTower::Data();
		for (const auto& Face:Land.Faces)
		{
			if (!Face.Kind) continue;
			const auto& A=Land.Vertices[Face.A];
			const auto& B=Land.Vertices[Face.B];
			const auto& C=Land.Vertices[Face.C];
			const double X0=FMath::Min3(A.X,B.X,C.X),X1=FMath::Max3(A.X,B.X,C.X);
			const double Y0=FMath::Min3(A.Y,B.Y,C.Y),Y1=FMath::Max3(A.Y,B.Y,C.Y);
			for (int32 X=Cell(X0);X<=Cell(X1);++X)
				for (int32 Y=Cell(Y0);Y<=Cell(Y1);++Y)
					if (const auto* Bucket=Buckets.Find(FIntPoint(X,Y)))
						for (int32 Index:*Bucket)
						{
							auto& T=Candidates[Index];
							const FVector2D Closest(FMath::Clamp(T.XY.X,X0,X1),FMath::Clamp(T.XY.Y,Y0,Y1));
							T.Clearance=FMath::Min(T.Clearance,(T.XY-Closest).Size()-.7);
						}
		}
		// Reproducible thinning prevents an expensive wall of identical trees
		// at the river. Unselected trees retain all original detail and shade.
		Candidates.Sort([](const FCandidate& A,const FCandidate& B)
		{
			if (A.Priority!=B.Priority) return A.Priority<B.Priority;
			if (A.Seed!=B.Seed) return A.Seed<B.Seed;
			return A.XY.X==B.XY.X ? A.XY.Y<B.XY.Y : A.XY.X<B.XY.X;
		});
		TArray<FVector2D> Chosen;
		for (const auto& T:Candidates)
		{
			if (T.Clearance<.66*T.Radius) continue;
			if (T.Priority>-100. && Chosen.ContainsByPredicate([&](const FVector2D& P)
				{ return (T.XY-P).SizeSquared()<8.6*8.6; })) continue;
			Selected.Add(T.Index,T.Clearance);
			Chosen.Add(T.XY);
		}
		Shade=Group(S,Asset,true);
		Stand=Group(S,Asset,false);
		bInventory=FParse::Param(FCommandLine::Get(),TEXT("FarmInventory"));
	}

	void Place(uint32 Index,const FSite& Row,const FVector& Root,bool bOpen,FVector& Core)
	{
		// Source FBX root is at (0,0,0). Furthest vertex lies 629.51 cm
		// from the trunk axis. Keep original heading and embed the base.
		const double R=Selected.FindChecked(Index);
		const double H=FMath::Min(double(Row.Height),(bOpen ? 1.78:2.12)*R);
		const double Width=R/6.30;
		const FTransform Oak(FRotator(0.,Row.Yaw,0.),Root*100.-Up*9.,FVector(Width,Width,H/9.7481));
		Core*=FVector(R/Row.Radius,R/Row.Radius,H/Row.Height);
		const FIntVector Page(FMath::FloorToInt32(Root.X/CrownM),FMath::FloorToInt32(Root.Y/CrownM),CrownM);
		auto& Batch=Floor.Patches.FindOrAdd(Page).Plants.FindOrAdd(bOpen ? ShadeOak : StandOak);
		Batch.Mesh=bOpen ? Shade : Stand;
		Batch.Poses.Add(Oak);
		Pages.Add(Page);
		if (bOpen) ++OpenCount;
		else ++StandCount;
		Digest^=Farm3ECover::SeedAt(Farm3ECover::SeedAt(bOpen ? 17u:23u,Row.X,Row.Y),R,H);
		if (bInventory)
			UE_LOG(LogTemp,Display,TEXT("FarmOak site x=%.3f y=%.3f role=%s mesh=SM_Oak page=%d,%d radius=%.3f height=%.3f"),
				Row.X,Row.Y,bOpen ? TEXT("shade"):TEXT("stand"),Page.X,Page.Y,R,H);
	}

	void Report() const
	{
		if (Shade)
			UE_LOG(LogTemp,Display,TEXT("FarmOak active=1 shade=%d stand=%d pages=%d digest=%08x lods=%d"),
				OpenCount,StandCount,Pages.Num(),Digest,Shade->GetStaticMesh()->GetNumLODs());
	}
};
#include "VegetationTrees.inl"
#include "RoadsideTrees.inl"
#endif
